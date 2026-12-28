//! Multi-field GRIB2 messages: splitting them into one message per field, from
//! a reader as from a file, and asking a message how many fields it holds.

use std::io::Read;
use std::path::{Path, PathBuf};

use eccodes::{AnyFile, Code, GribFile, GribMessage, GribMultiField, Message};

/// Path to an in-repo sample message.
///
/// `None` when not building from the repo checkout (e.g. a packaged
/// crate) — the test skips then, as the other integration tests do.
fn sample(name: &str) -> Option<PathBuf> {
    let path = Path::new(env!("CARGO_MANIFEST_DIR"))
        .join("../../../samples")
        .join(name);
    path.exists().then_some(path)
}

/// How many points the grid of `message` has.
fn point_count(message: &GribMessage) -> eccodes::Result<u32> {
    let count = message.key("values").len()?;
    Ok(u32::try_from(count).expect("a small grid"))
}

/// A GRIB 2 message with a local section, and values that differ with `step`.
fn field(step: u32) -> eccodes::Result<GribMessage> {
    let path = sample("GRIB2.tmpl").expect("checked by the caller");
    let mut message = GribMessage::from_bytes(&std::fs::read(path)?)?;
    message.set("centre", "ecmf")?;
    message.set("setLocalDefinition", 1_i64)?;
    message.set("localDefinitionNumber", 1_i64)?;
    message.set("shortName", "2t")?;
    message.set("step", i64::from(step))?;
    message.set("bitsPerValue", 16_i64)?;
    let values: Vec<f64> = (0..point_count(&message)?)
        .map(|i| f64::from(step + i % 100))
        .collect();
    message.set_values(&values)?;
    // Decoded anew: ecCodes can push a message from section 2 only if it had
    // the local section when it was decoded.
    GribMessage::from_bytes(&message.to_vec()?)
}

/// `field(step)` with a bitmap, which leaves out every third point.
fn bitmap_field(step: u32) -> eccodes::Result<GribMessage> {
    let mut message = field(step)?;
    message.set("missingValue", 9999.0)?;
    message.set("bitmapPresent", 1_i64)?;
    let values: Vec<f64> = (0..point_count(&message)?)
        .map(|i| {
            if i % 3 == 0 {
                9999.0
            } else {
                f64::from(step + i % 100)
            }
        })
        .collect();
    message.set_values(&values)?;
    Ok(message)
}

/// One multi-field message: the first field whole, every later one from its
/// section on.
fn combine(fields: &[(&GribMessage, u8)]) -> eccodes::Result<Vec<u8>> {
    let mut multi = GribMultiField::new()?;
    for &(message, section) in fields {
        multi.push_from_section(message, section)?;
    }
    multi.to_vec()
}

/// Where the sections of a GRIB 2 message are: number, start and length.
fn sections(message: &[u8]) -> Vec<(u8, usize, usize)> {
    let mut found = Vec::new();
    let mut at = 16;
    while at + 4 < message.len() {
        let length: [u8; 4] = message[at..at + 4].try_into().expect("four octets");
        let length = u32::from_be_bytes(length) as usize;
        found.push((message[at + 4], at, length));
        at += length;
    }
    found
}

/// `message` with the bitmap of field `field` (from 0) replaced by "the one
/// defined before" (indicator 254), which `GribMultiField` cannot write.
fn reuse_bitmap(message: &[u8], field: usize) -> Vec<u8> {
    let (_, start, length) = sections(message)
        .into_iter()
        .filter(|section| section.0 == 6)
        .nth(field)
        .expect("a section 6 for the field");
    let mut patched = [
        &message[..start],
        &[0, 0, 0, 6, 6, 254],
        &message[start + length..],
    ]
    .concat();
    let total = patched.len() as u64;
    patched[8..16].copy_from_slice(&total.to_be_bytes());
    patched
}

/// The messages a file of `bytes` yields, with the switch set to `fields`.
fn from_file(bytes: &[u8], name: &str, fields: bool) -> eccodes::Result<Vec<GribMessage>> {
    let path = Path::new(env!("CARGO_TARGET_TMPDIR")).join(name);
    std::fs::write(&path, bytes)?;
    GribFile::open(&path)?
        .multi_field(fields)
        .messages()?
        .collect()
}

/// The messages a reader of `bytes` yields, with the switch set to `fields`.
fn from_reader(bytes: &[u8], fields: bool) -> eccodes::Result<Vec<GribMessage>> {
    GribFile::messages_from(bytes).multi_field(fields).collect()
}

fn bytes_of(messages: &[GribMessage]) -> Vec<Vec<u8>> {
    messages
        .iter()
        .map(|message| message.to_vec().expect("the message has bytes"))
        .collect()
}

/// What a message says: the keys a user reads first, and the values.
fn keys_of(message: &GribMessage) -> eccodes::Result<(String, i64, i64, Vec<u64>)> {
    Ok((
        message.get("shortName")?,
        message.get("step")?,
        message.get("level")?,
        message.values()?.iter().map(|v| v.to_bits()).collect(),
    ))
}

/// Read `bytes` as a file and as a reader, both splitting, and compare.
fn assert_as_a_file(bytes: &[u8], name: &str, count: usize) -> eccodes::Result<Vec<GribMessage>> {
    let file = from_file(bytes, name, true)?;
    let reader = from_reader(bytes, true)?;
    assert_eq!(file.len(), count, "{name}: the file");
    assert_eq!(reader.len(), count, "{name}: the reader");
    for (i, (reader, file)) in reader.iter().zip(&file).enumerate() {
        assert!(reader.to_vec()? == file.to_vec()?, "{name}: bytes of {i}");
        assert!(keys_of(reader)? == keys_of(file)?, "{name}: keys of {i}");
    }
    Ok(reader)
}

/// Every kind of repetition, with single messages and other products between.
struct Mixed {
    bytes: Vec<u8>,
    /// How many fields each GRIB message of the stream holds.
    counts: Vec<usize>,
    /// The fields as they were before they were combined.
    fields: Vec<Vec<u8>>,
}

fn mixed() -> eccodes::Result<Option<Mixed>> {
    let (Some(_), Some(grib1), Some(bufr)) = (
        sample("GRIB2.tmpl"),
        sample("GRIB1.tmpl"),
        sample("BUFR4.tmpl"),
    ) else {
        return Ok(None);
    };
    let grib1 = std::fs::read(grib1)?;
    let bufr = std::fs::read(bufr)?;

    // 4-7: only the step differs.
    let steps = [field(12)?, field(24)?, field(36)?];
    let by_product = combine(&[(&steps[0], 4), (&steps[1], 4), (&steps[2], 4)])?;

    // 3-7: the grid differs as well.
    let mut grids = [field(48)?, field(60)?];
    grids[1].set("longitudeOfFirstGridPointInDegrees", 10.0)?;
    let by_grid = combine(&[(&grids[0], 3), (&grids[1], 3)])?;

    // 2-7: the local section differs too, and stays for a later 4-7.
    let mut locals = [field(72)?, field(84)?, field(96)?];
    for (message, mars_type) in locals.iter_mut().zip([2_i64, 9, 9]) {
        message.set("marsType", mars_type)?;
    }
    let by_local = combine(&[(&locals[0], 2), (&locals[1], 2), (&locals[2], 4)])?;

    let single = field(108)?;
    let single_bytes = single.to_vec()?;

    let bytes = [
        &by_product[..],
        &single_bytes,
        &grib1,
        &by_grid,
        &bufr,
        &by_local,
        &single_bytes,
    ]
    .concat();
    let mut fields = bytes_of(&steps);
    fields.push(single_bytes.clone());
    fields.push(grib1);
    fields.extend(bytes_of(&grids));
    fields.extend(bytes_of(&locals));
    fields.push(single_bytes);
    Ok(Some(Mixed {
        bytes,
        counts: vec![3, 1, 1, 2, 3, 1],
        fields,
    }))
}

#[test]
fn a_reader_splits_as_a_file_does() -> eccodes::Result<()> {
    let Some(mixed) = mixed()? else {
        return Ok(());
    };
    let split = assert_as_a_file(&mixed.bytes, "fields_mixed.grib2", mixed.fields.len())?;
    // The fields are the messages that were combined.
    for (i, (split, field)) in split.iter().zip(&mixed.fields).enumerate() {
        assert!(&split.to_vec()? == field, "field {i}");
    }
    // The local section did change.
    let types = split[7..10]
        .iter()
        .map(|message| message.get::<i64>("marsType"))
        .collect::<eccodes::Result<Vec<_>>>()?;
    assert_eq!(types, [2, 9, 9]);
    Ok(())
}

/// A reader that hands over a few bytes at a time splits the same.
#[test]
fn a_reader_in_pieces_splits_the_same() -> eccodes::Result<()> {
    struct Pieces<'a>(&'a [u8]);

    impl Read for Pieces<'_> {
        fn read(&mut self, buf: &mut [u8]) -> std::io::Result<usize> {
            let count = buf.len().min(7);
            self.0.read(&mut buf[..count])
        }
    }

    let Some(mixed) = mixed()? else {
        return Ok(());
    };
    let split = GribFile::messages_from(Pieces(&mixed.bytes))
        .multi_field(true)
        .collect::<eccodes::Result<Vec<_>>>()?;
    assert!(bytes_of(&split) == mixed.fields);
    Ok(())
}

/// Without the switch, and with it off, a reader gives each message as it is.
#[test]
fn without_the_switch_nothing_is_split() -> eccodes::Result<()> {
    let Some(mixed) = mixed()? else {
        return Ok(());
    };
    let file = from_file(&mixed.bytes, "fields_whole.grib2", false)?;
    let default = GribFile::messages_from(&mixed.bytes[..]).collect::<eccodes::Result<Vec<_>>>()?;
    let off = from_reader(&mixed.bytes, false)?;
    assert_eq!(default.len(), mixed.counts.len());
    assert!(bytes_of(&default) == bytes_of(&file));
    assert!(bytes_of(&off) == bytes_of(&file));
    assert_eq!(AnyFile::messages_from(&mixed.bytes[..]).count(), 7);
    // The first field's keys.
    assert_eq!(default[0].get::<i64>("step")?, 12);
    Ok(())
}

/// The switch of the messages of a file is the one of the file.
#[test]
fn the_messages_of_a_file_take_the_switch_too() -> eccodes::Result<()> {
    let Some(mixed) = mixed()? else {
        return Ok(());
    };
    let path = Path::new(env!("CARGO_TARGET_TMPDIR")).join("fields_late.grib2");
    std::fs::write(&path, &mixed.bytes)?;
    let split = GribFile::open(&path)?
        .messages()?
        .multi_field(true)
        .collect::<eccodes::Result<Vec<_>>>()?;
    assert!(bytes_of(&split) == mixed.fields);
    Ok(())
}

/// The switch is set before the first message is read: a later call changes
/// nothing, for a file as for a reader, so no field is left out.
#[test]
fn the_switch_is_set_before_the_first_message() -> eccodes::Result<()> {
    if sample("GRIB2.tmpl").is_none() {
        return Ok(());
    }
    let first = combine(&[(&field(12)?, 4), (&field(24)?, 4), (&field(36)?, 4)])?;
    let second = combine(&[(&field(48)?, 4), (&field(60)?, 4)])?;
    let bytes = [&first[..], &second].concat();
    let path = Path::new(env!("CARGO_TARGET_TMPDIR")).join("fields_off.grib2");
    std::fs::write(&path, &bytes)?;
    let file = GribFile::open(&path)?;

    // On: turned off after the first field, the other four still come.
    for mut messages in [
        file.clone().multi_field(true).messages()?,
        file.messages()?.multi_field(true),
        GribFile::messages_from(&bytes[..]).multi_field(true),
    ] {
        let message = messages.next().expect("a first field")?;
        assert_eq!(message.get::<i64>("step")?, 12);
        let rest = messages
            .multi_field(false)
            .map(|message| message.and_then(|message| message.get::<i64>("step")))
            .collect::<eccodes::Result<Vec<_>>>()?;
        assert_eq!(rest, [24, 36, 48, 60]);
    }

    // Off: turned on after the first message, the second comes whole.
    for mut messages in [
        file.messages()?,
        file.clone()
            .multi_field(true)
            .messages()?
            .multi_field(false),
        GribFile::messages_from(&bytes[..]),
        GribFile::messages_from(&bytes[..])
            .multi_field(true)
            .multi_field(false),
    ] {
        let message = messages.next().expect("a first message")?;
        assert!(message.to_vec()? == first);
        let mut messages = messages.multi_field(true);
        let message = messages.next().expect("the second message")?;
        assert!(message.to_vec()? == second);
        assert!(messages.next().is_none());
    }
    Ok(())
}

/// Two readers in turn, a file and a reader in turn, and a reader and a file
/// dropped between two fields: each reads its own message.
#[test]
fn readers_keep_to_their_own_message() -> eccodes::Result<()> {
    if sample("GRIB2.tmpl").is_none() {
        return Ok(());
    }
    let steps = |messages: &mut dyn Iterator<Item = eccodes::Result<GribMessage>>| {
        messages
            .next()
            .map(|message| message.and_then(|message| message.get::<i64>("step")))
            .transpose()
    };
    let one = combine(&[(&field(12)?, 4), (&field(24)?, 4), (&field(36)?, 4)])?;
    let two = combine(&[(&field(112)?, 4), (&field(124)?, 4), (&field(136)?, 4)])?;
    let path = Path::new(env!("CARGO_TARGET_TMPDIR")).join("fields_turns.grib2");
    std::fs::write(&path, &one)?;

    for other_is_a_file in [false, true] {
        let mut first = if other_is_a_file {
            GribFile::open(&path)?.multi_field(true).messages()?
        } else {
            GribFile::messages_from(&one[..]).multi_field(true)
        };
        let mut second = GribFile::messages_from(&two[..]).multi_field(true);
        for (a, b) in [(12, 112), (24, 124), (36, 136)] {
            assert_eq!(steps(&mut first)?, Some(a));
            assert_eq!(steps(&mut second)?, Some(b));
        }
        assert_eq!(steps(&mut first)?, None);
        assert_eq!(steps(&mut second)?, None);
    }

    // The same bytes, at the same place in memory, after a reader gave up,
    // and the same place for the stream of a file.
    let other_path = Path::new(env!("CARGO_TARGET_TMPDIR")).join("fields_given_up.grib2");
    std::fs::write(&other_path, &two)?;
    for _ in 0..8 {
        for mut giving_up in [
            GribFile::messages_from(&two[..]).multi_field(true),
            GribFile::open(&other_path)?.multi_field(true).messages()?,
        ] {
            assert_eq!(steps(&mut giving_up)?, Some(112));
        }
        for (mut next, expected) in [
            (
                GribFile::messages_from(&two[..]).multi_field(true),
                [112, 124, 136],
            ),
            (
                GribFile::open(&path)?.multi_field(true).messages()?,
                [12, 24, 36],
            ),
        ] {
            let mut read = Vec::new();
            while let Some(step) = steps(&mut next)? {
                read.push(step);
            }
            assert_eq!(read, expected);
        }
    }
    Ok(())
}

#[test]
fn threads_read_fields_side_by_side() -> eccodes::Result<()> {
    if sample("GRIB2.tmpl").is_none() {
        return Ok(());
    }
    let inputs = [
        combine(&[(&field(12)?, 4), (&field(24)?, 4)])?,
        combine(&[(&field(36)?, 3), (&field(48)?, 3)])?,
        combine(&[(&field(60)?, 2), (&field(72)?, 2)])?,
    ];
    let path = Path::new(env!("CARGO_TARGET_TMPDIR")).join("fields_threads.grib2");
    std::fs::write(&path, &inputs[0])?;
    let expected: Vec<Vec<Vec<u8>>> = inputs
        .iter()
        .map(|input| bytes_of(&from_reader(input, true).expect("the fields read")))
        .collect();

    std::thread::scope(|threads| {
        for (input, expected) in inputs.iter().zip(&expected) {
            threads.spawn(move || {
                for _ in 0..40 {
                    let read = from_reader(input, true).expect("the fields read");
                    assert!(&bytes_of(&read) == expected);
                }
            });
        }
        threads.spawn(|| {
            for _ in 0..40 {
                let file = GribFile::open(&path).expect("the file opens");
                assert_eq!(file.count().expect("a plain count"), 1);
                let fields = file.multi_field(true);
                assert_eq!(fields.count().expect("a count of fields"), 2);
            }
        });
    });
    Ok(())
}

/// A field can take the bitmap of the field before (section 6, indicator 254).
#[test]
fn a_bitmap_is_used_again() -> eccodes::Result<()> {
    if sample("GRIB2.tmpl").is_none() {
        return Ok(());
    }
    let (a, b, c) = (bitmap_field(12)?, bitmap_field(24)?, bitmap_field(36)?);
    let whole = combine(&[(&a, 4), (&b, 4), (&c, 4)])?;
    let reused = reuse_bitmap(&reuse_bitmap(&whole, 1), 2);
    assert!(reused.len() < whole.len());

    let split = assert_as_a_file(&reused, "fields_bitmap.grib2", 3)?;
    for (split, field) in split.iter().zip([&a, &b, &c]) {
        assert!(split.to_vec()? == field.to_vec()?);
    }

    // ecCodes keeps the bitmap for the following messages of a file, too.
    let later = reuse_bitmap(&combine(&[(&b, 4), (&c, 4)])?, 0);
    let stream = [&whole[..], &later].concat();
    assert_as_a_file(&stream, "fields_bitmap_later.grib2", 5)?;
    Ok(())
}

/// A field without a bitmap (255) in between does not take the kept one away:
/// 254 means a bitmap defined before in the same message (Code Table 6.0).
#[test]
fn a_field_without_a_bitmap_leaves_the_kept_one() -> eccodes::Result<()> {
    if sample("GRIB2.tmpl").is_none() {
        return Ok(());
    }
    let (a, b, c) = (bitmap_field(12)?, field(24)?, bitmap_field(36)?);
    let written_out = combine(&[(&a, 4), (&b, 4), (&c, 4)])?;
    let reused = reuse_bitmap(&written_out, 2);

    // Not compared with a file: the C library in this tree still lets the section without a bitmap replace the kept one.
    let split = from_reader(&reused, true)?;
    assert_eq!(split.len(), 3);
    assert_eq!(split[1].get::<i64>("bitmapPresent")?, 0);
    assert_eq!(split[2].get::<i64>("bitmapPresent")?, 1);
    let expected = from_reader(&written_out, true)?;
    assert!(bytes_of(&split) == bytes_of(&expected));

    // With no bitmap kept, the section without one is kept, as ecCodes does.
    let none_before = reuse_bitmap(&combine(&[(&b, 4), (&b, 4)])?, 1);
    assert_as_a_file(&none_before, "fields_no_bitmap_before.grib2", 2)?;
    Ok(())
}

/// With no bitmap to take, the file stops without a word. The reader says so.
#[test]
fn a_bitmap_that_was_never_given_is_an_error() -> eccodes::Result<()> {
    if sample("GRIB2.tmpl").is_none() {
        return Ok(());
    }
    let bytes = reuse_bitmap(&combine(&[(&bitmap_field(12)?, 4)])?, 0);
    assert!(from_file(&bytes, "fields_no_bitmap.grib2", true)?.is_empty());

    let mut messages = GribFile::messages_from(&bytes[..]).multi_field(true);
    let err = messages
        .next()
        .expect("the field is not dropped silently")
        .expect_err("there is no bitmap");
    assert_eq!(err.code(), Some(Code::InvalidMessage), "{err}");
    assert!(messages.next().is_none());
    Ok(())
}

/// Damaged sections are an error, after the fields before them.
#[test]
fn damaged_sections_are_an_error() -> eccodes::Result<()> {
    if sample("GRIB2.tmpl").is_none() {
        return Ok(());
    }
    let good = combine(&[(&field(12)?, 4), (&field(24)?, 4)])?;
    // The second section 4.
    let (_, start, _) = sections(&good)
        .into_iter()
        .filter(|section| section.0 == 4)
        .nth(1)
        .expect("two fields");

    for (at, octets, code) in [
        (start, [0, 0, 0, 0], Code::WrongLength),
        (start, [0, 0, 0, 4], Code::WrongLength),
        (start, [0x7F, 0, 0, 0], Code::WrongLength),
        (start + 1, [0xFF, 0xFF, 0xFF, 0xFF], Code::WrongLength),
    ] {
        let mut bytes = good.clone();
        bytes[at..at + 4].copy_from_slice(&octets);
        let mut messages = GribFile::messages_from(&bytes[..]).multi_field(true);
        let first = messages.next().expect("the field before the damage")?;
        assert_eq!(first.get::<i64>("step")?, 12);
        let err = messages
            .next()
            .expect("the damage is reported")
            .expect_err("there is no second field");
        assert_eq!(err.code(), Some(code), "{octets:?}: {err}");
        assert!(messages.next().is_none());
    }

    // A section out of order: the number of the second section 4.
    for number in [0, 1, 5, 8] {
        let mut bytes = good.clone();
        bytes[start + 4] = number;
        let mut messages = GribFile::messages_from(&bytes[..]).multi_field(true);
        messages.next().expect("the field before the damage")?;
        let err = messages
            .next()
            .expect("the damage is reported")
            .expect_err("there is no second field");
        assert_eq!(err.code(), Some(Code::InvalidSectionNumber), "{err}");
        assert!(messages.next().is_none());
    }
    Ok(())
}

#[test]
fn a_message_counts_its_fields() -> eccodes::Result<()> {
    let Some(mixed) = mixed()? else {
        return Ok(());
    };
    // As they are read, by a reader and from a file.
    for whole in [
        from_reader(&mixed.bytes, false)?,
        from_file(&mixed.bytes, "fields_count.grib2", false)?,
    ] {
        let counts = whole
            .iter()
            .map(GribMessage::field_count)
            .collect::<eccodes::Result<Vec<_>>>()?;
        assert_eq!(counts, mixed.counts);
        assert_eq!(
            counts.iter().sum::<usize>(),
            from_reader(&mixed.bytes, true)?.len()
        );
    }
    // A field, once split off, is one, and so are its headers alone.
    for field in from_reader(&mixed.bytes, true)? {
        assert_eq!(field.field_count()?, 1);
    }
    assert_eq!(field(12)?.try_clone_headers_only()?.field_count()?, 1);
    for name in ["GRIB1.tmpl", "GRIB2.tmpl"] {
        let path = sample(name).expect("there, as the others are");
        let bytes = std::fs::read(path)?;
        assert_eq!(GribMessage::from_bytes(&bytes)?.field_count()?, 1, "{name}");
        assert_eq!(GribMessage::from_sample("GRIB2")?.field_count()?, 1);
    }
    let multi = combine(&[(&field(12)?, 4), (&field(24)?, 4)])?;
    let message = <Message>::from_bytes(&multi)?
        .try_into_grib()
        .expect("a GRIB message");
    assert_eq!(message.field_count()?, 2);
    assert_eq!(message.try_clone()?.field_count()?, 2);
    Ok(())
}

/// A message which claims more bytes than it has gives no count, and a reader
/// does not split it as if it had them.
#[test]
fn a_message_which_claims_too_much_gives_no_count() -> eccodes::Result<()> {
    let Some(path) = sample("GRIB2.tmpl") else {
        return Ok(());
    };
    let good = std::fs::read(path)?;

    // Octets 9 to 16 hold the length: 4096 bytes more than there are.
    let mut bytes = good.clone();
    bytes[14] |= 0x10;
    let message = GribMessage::from_bytes(&bytes)?;
    let err = message.field_count().expect_err("bytes are missing");
    assert_eq!(err.code(), Some(Code::WrongLength), "{err}");

    // A reader looks for the end where the length says.
    let mut messages = GribFile::messages_from(&bytes[..]).multi_field(true);
    messages
        .next()
        .expect("the failure is reported")
        .expect_err("there is no whole message");
    assert!(messages.next().is_none());

    // With another message behind it, the claim can end on that one's end.
    // The reader gives the first field, then the error.
    let mut bytes = [&good[..], &good].concat();
    let claimed = bytes.len() as u64;
    bytes[8..16].copy_from_slice(&claimed.to_be_bytes());
    let mut messages = GribFile::messages_from(&bytes[..]).multi_field(true);
    let first = messages.next().expect("the first field")?;
    assert!(first.to_vec()? == good);
    let err = messages
        .next()
        .expect("the damage is reported")
        .expect_err("there is no second field");
    assert_eq!(err.code(), Some(Code::WrongLength), "{err}");
    assert!(messages.next().is_none());
    Ok(())
}

/// A bitmap section of 5 bytes has no room to say where the bitmap is: the
/// count and the reader refuse it alike.
#[test]
fn a_bitmap_section_without_its_indicator_is_refused() -> eccodes::Result<()> {
    if sample("GRIB2.tmpl").is_none() {
        return Ok(());
    }
    let good = combine(&[(&field(12)?, 4), (&field(24)?, 4)])?;
    // The second section 6, without its last octet.
    let (_, start, length) = sections(&good)
        .into_iter()
        .filter(|section| section.0 == 6)
        .nth(1)
        .expect("two fields");
    assert_eq!(length, 6);
    let mut bytes = [&good[..start], &[0, 0, 0, 5, 6], &good[start + length..]].concat();
    let total = bytes.len() as u64;
    bytes[8..16].copy_from_slice(&total.to_be_bytes());

    let mut messages = GribFile::messages_from(&bytes[..]).multi_field(true);
    messages.next().expect("the field before the damage")?;
    let err = messages
        .next()
        .expect("the damage is reported")
        .expect_err("there is no second field");
    assert_eq!(err.code(), Some(Code::WrongLength), "{err}");

    let message = GribMessage::from_bytes(&bytes)?;
    let err = message.field_count().expect_err("the message is damaged");
    assert_eq!(err.code(), Some(Code::WrongLength), "{err}");
    Ok(())
}

/// A message with damaged sections gives no count. Where ecCodes does not even
/// make a message of the bytes, there is nothing to count.
#[test]
fn a_damaged_message_gives_no_count() -> eccodes::Result<()> {
    if sample("GRIB2.tmpl").is_none() {
        return Ok(());
    }
    let good = combine(&[(&field(12)?, 4), (&field(24)?, 4)])?;
    let (_, start, length) = *sections(&good).last().expect("sections");
    assert_eq!(sections(&good).last().expect("sections").0, 7);
    let mut counted = 0;
    let last_length = u32::try_from(length + 1).expect("short").to_be_bytes();
    for octets in [[0, 0, 0, 4], last_length, [0, 0, 0, 5]] {
        let mut bytes = good.clone();
        bytes[start..start + 4].copy_from_slice(&octets);
        if let Ok(message) = GribMessage::from_bytes(&bytes) {
            let err = message.field_count().expect_err("the message is damaged");
            assert!(err.code().is_some(), "{err}");
            counted += 1;
        }
    }
    assert!(counted > 0, "no damaged message was made");
    Ok(())
}
