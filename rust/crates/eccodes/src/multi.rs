//! Multi-field GRIB messages — several fields written as one message.
//!
//! ```no_run
//! use eccodes::{GribFile, GribMultiField};
//!
//! # fn main() -> eccodes::Result<()> {
//! let mut multi = GribMultiField::new()?;
//! for message in &GribFile::open("fields.grib2")? {
//!     multi.push(&message?)?;
//! }
//! multi.write_to(std::fs::File::create("combined.grib2")?)?;
//! # Ok(())
//! # }
//! ```
//!
//! Reading one back field by field is asked of the reader — see
//! [`MessageFile::multi_field`](crate::MessageFile::multi_field) for a file
//! and [`Messages::multi_field`](crate::Messages::multi_field) for bytes from
//! anywhere else — and affects nothing else in the process:
//!
//! ```no_run
//! # fn main() -> eccodes::Result<()> {
//! let fields = eccodes::GribFile::open("combined.grib2")?.multi_field(true);
//! println!("{} fields", fields.count()?);
//! # Ok(())
//! # }
//! ```

use std::ffi::c_int;
use std::fmt;
use std::io::Write;
use std::ops::Range;
use std::ptr::{self, NonNull};
use std::sync::{PoisonError, RwLock};

use eccodes_sys as sys;

use crate::error::{Code, Error, Result, check};
use crate::ffi::{self, CBytes};
use crate::kind::Kind;
use crate::library;
use crate::message::GribMessage;

/// Serializes the C library's multi-field switch against the calls that read
/// it.
///
/// The switch is a flag on the library's global context, and it is read only
/// while a handle is being created: `grib_new_from_file`,
/// `grib_handle_new_from_multi_message` and the two counters consult it, and
/// nothing consults it afterwards. So it need not be process-wide state. A
/// read that wants fields turns it on for the length of one C call while
/// holding this lock exclusively; every other call that would consult it
/// holds the lock shared, and so is guaranteed the switch is off.
///
/// Without that, one file asked for fields would decide how every other
/// thread in the process reads and counts — which is what the C API's global
/// switch does, and what [`reading`] exists to contain.
static SWITCH: RwLock<()> = RwLock::new(());

/// Turns the switch back off when it goes out of scope — including when the
/// call it wraps panics.
struct SwitchedOn;

impl Drop for SwitchedOn {
    fn drop(&mut self) {
        // SAFETY: a NULL context selects the default one.
        unsafe { sys::codes_grib_multi_support_off(ptr::null_mut()) };
    }
}

/// Make a C call that reads the multi-field switch, with the switch set to
/// `fields`.
///
/// Every call in the crate that consults the switch goes through here, so it
/// is never on outside one of them.
pub fn reading<T>(fields: bool, call: impl FnOnce() -> T) -> T {
    if !fields {
        let _shared = SWITCH.read().unwrap_or_else(PoisonError::into_inner);
        return call();
    }
    let _exclusive = SWITCH.write().unwrap_or_else(PoisonError::into_inner);
    // SAFETY: a NULL context selects the default one.
    unsafe { sys::codes_grib_multi_support_on(ptr::null_mut()) };
    let _off = SwitchedOn;
    call()
}

/// Drop the C library's half-decoded state for `stream`.
///
/// A fields read stopped between two fields leaves the message it was
/// splitting on the context, keyed by the `FILE*` it came from — the library
/// only clears that entry when it hands out the last field. Once the stream
/// is closed, the C runtime is free to give that same address to the next
/// `fopen`, and the reader that gets it would resume this message instead of
/// reading its own (GRIB-249). So a reader that asked for fields forgets its
/// stream before closing it.
pub fn forget(stream: *mut sys::FILE) {
    let _exclusive = SWITCH.write().unwrap_or_else(PoisonError::into_inner);
    // SAFETY: a NULL context selects the default one; the stream is compared
    // against the context's entries, never dereferenced or closed.
    unsafe { sys::codes_grib_multi_support_reset_file(ptr::null_mut(), stream) };
}

/// Make a C call that turns the switch on for itself, and turn it back off.
fn restoring<T>(call: impl FnOnce() -> T) -> T {
    let _exclusive = SWITCH.write().unwrap_or_else(PoisonError::into_inner);
    let _off = SwitchedOn;
    call()
}

/// The number and the length of the GRIB 2 section which starts at `at` in
/// `message`, after the one numbered `previous` (0 at the start), or `None` at
/// the end of the message.
///
/// A message holds the sections 1 to 7, of which 2 may be left out, and for
/// each further field again 2 to 7, 3 to 7 or 4 to 7. Anything else is an
/// error, so a walk over the sections always ends and stays in the message.
fn section(message: &[u8], at: usize, previous: u8) -> Result<Option<(u8, usize)>> {
    let rest = message.get(at..).unwrap_or_default();
    if rest == b"7777" {
        // The end comes after a data section, never before.
        return if previous == 7 {
            Ok(None)
        } else {
            Err(Error::from(Code::InvalidMessage))
        };
    }
    let Some(&[a, b, c, d, number]) = rest.first_chunk() else {
        return Err(Error::from(Code::Marker7777NotFound));
    };
    // A section has at least its header, and the bitmap section also the
    // octet which says where the bitmap is.
    let least = if number == 6 { 6 } else { 5 };
    let length = usize::try_from(u32::from_be_bytes([a, b, c, d]))
        .ok()
        // Room for the end section after it.
        .filter(|&length| length >= least && length <= rest.len().saturating_sub(4))
        .ok_or_else(|| Error::from(Code::WrongLength))?;
    let in_order = matches!(
        (previous, number),
        (0, 1) | (1, 2 | 3) | (2, 3) | (3, 4) | (4, 5) | (5, 6) | (6, 7) | (7, 2..=4)
    );
    if !in_order {
        return Err(Error::from(Code::InvalidSectionNumber));
    }
    Ok(Some((number, length)))
}

/// Where the first section of a GRIB 2 message starts.
const FIRST_SECTION: usize = 16;

/// Whether this GRIB message has the sections of edition 2, which can repeat.
fn has_sections(message: &[u8]) -> bool {
    message.get(7) == Some(&2)
}

/// How many fields the GRIB message in `message` holds.
///
/// A GRIB 2 message ends where its octets 9 to 16 say, as for the C reader,
/// which gives the splitter just these bytes: fewer bytes than that are an
/// error, and bytes beyond it are not part of the message.
pub fn field_count(message: &[u8]) -> Result<usize> {
    if message.len() < 8 || Kind::from_bytes(message) != Kind::Grib {
        return Err(Error::from(Code::InvalidMessage));
    }
    if !has_sections(message) {
        return Ok(1);
    }
    let message = message
        .get(8..)
        .and_then(<[u8]>::first_chunk)
        .and_then(|&octets| usize::try_from(u64::from_be_bytes(octets)).ok())
        .and_then(|length| message.get(..length))
        .ok_or_else(|| Error::from(Code::WrongLength))?;
    let (mut at, mut previous, mut fields) = (FIRST_SECTION, 0, 0);
    while let Some((number, length)) = section(message, at, previous)? {
        fields += usize::from(number == 7);
        previous = number;
        at += length;
    }
    Ok(fields)
}

/// Splits the GRIB messages of a reader into one message per field, with the
/// bytes the C library gives for a file, but for the bitmap kept below.
///
/// Not through the C library, which keeps its state for a split message in one
/// list for the whole process, under the address of the `FILE*` or the buffer.
#[derive(Default)]
pub struct Splitter {
    /// The message whose fields are being handed out.
    split: Option<Split>,
    /// The bitmap section which a later field can use again: the last one
    /// read, except that one without a bitmap does not replace it. The C
    /// library keeps it from one message of a file to the next, too.
    bitmap: Option<Vec<u8>>,
}

/// A GRIB 2 message and how far its fields have been handed out.
struct Split {
    message: CBytes,
    /// Where the next section starts, and the number of the one before.
    at: usize,
    previous: u8,
    /// The latest section of each number: empty if there was none.
    sections: [Range<usize>; 8],
    /// Whether the latest bitmap section says to use the one before.
    bitmap_again: bool,
}

impl Splitter {
    /// The next field of the messages `stream` yields, as a message of its
    /// own. Other products are skipped, and a GRIB 1 message is one field.
    pub fn next_field(&mut self, stream: &mut ffi::ReadStream<'_>) -> Option<Result<CBytes>> {
        loop {
            if let Some(split) = &mut self.split {
                match split.next_field(&mut self.bitmap) {
                    Ok(Some(field)) => return Some(CBytes::copy_of(&field)),
                    Ok(None) => self.split = None,
                    Err(err) => return Some(Err(err)),
                }
            }
            let message = match stream.next_message()? {
                Ok(message) => message,
                Err(err) => return Some(Err(err)),
            };
            // SAFETY: just read, and no handle has been made over them.
            let bytes = unsafe { message.as_slice() };
            if Kind::from_bytes(bytes) != Kind::Grib {
                continue;
            }
            if !has_sections(bytes) {
                return Some(Ok(message));
            }
            self.split = Some(Split {
                message,
                at: FIRST_SECTION,
                previous: 0,
                sections: Default::default(),
                bitmap_again: false,
            });
        }
    }
}

impl Split {
    /// The bytes of the next field: the latest section of each number up to
    /// the next data section, as `grib2_build_message` in the C library puts
    /// them together. `None` after the last field.
    fn next_field(&mut self, bitmap: &mut Option<Vec<u8>>) -> Result<Option<Vec<u8>>> {
        // SAFETY: no handle is made over the message: each field is a copy.
        let message = unsafe { self.message.as_slice() };
        loop {
            let Some((number, length)) = section(message, self.at, self.previous)? else {
                return Ok(None);
            };
            let here = self.at..self.at + length;
            self.at = here.end;
            self.previous = number;
            if number == 6 {
                // Octet 6 says where the bitmap is: 254 for the one before.
                self.bitmap_again = match message[here.start + 5] {
                    254 if bitmap.is_some() => true,
                    254 => return Err(Error::from(Code::InvalidMessage)),
                    // No bitmap: one kept from before stays for a later field.
                    255 if bitmap.is_some() => false,
                    _ => {
                        *bitmap = Some(message[here.clone()].to_vec());
                        false
                    }
                };
            }
            self.sections[usize::from(number)] = here;
            if number == 7 {
                break;
            }
        }

        let mut field = message[..FIRST_SECTION].to_vec();
        for (number, range) in self.sections.iter().enumerate() {
            match bitmap {
                Some(bitmap) if number == 6 && self.bitmap_again => {
                    field.extend_from_slice(bitmap);
                }
                _ => field.extend_from_slice(&message[range.clone()]),
            }
        }
        field.extend_from_slice(b"7777");
        // Octets 9 to 16 hold the length of the message.
        let length = field.len() as u64;
        field[8..FIRST_SECTION].copy_from_slice(&length.to_be_bytes());
        Ok(Some(field))
    }
}

/// A multi-field GRIB message under construction.
///
/// Fields are appended one message at a time and written out together.
pub struct GribMultiField {
    raw: NonNull<sys::codes_multi_handle>,
}

/// The section a field's own data starts at: GRIB2's Product Definition
/// Section, which is where `grib_multi_write` and the C examples start.
const DEFAULT_START_SECTION: u8 = 4;

// SAFETY: the multi-field message owns its C object exclusively and may move
// between threads. Not `Sync`: appending mutates it.
unsafe impl Send for GribMultiField {}

impl GribMultiField {
    /// Start an empty multi-field message.
    pub fn new() -> Result<Self> {
        library::check_loaded()?;
        // `grib_multi_handle_new` turns the C library's multi-field switch on
        // for itself, although nothing on the write path reads it: appending
        // and writing never consult it. Left on, it would change how every
        // reader in the process decodes and counts, so `restoring` puts it
        // back.
        // SAFETY: a NULL context selects the default one.
        let raw = restoring(|| unsafe { sys::codes_grib_multi_handle_new(ptr::null_mut()) });
        NonNull::new(raw)
            .map(|raw| Self { raw })
            .ok_or_else(|| Error::from(Code::NullHandle))
    }

    /// Append a field, taking its sections from the Product Definition
    /// Section onwards and inheriting the earlier sections already in the
    /// message.
    pub fn push(&mut self, message: &GribMessage) -> Result<()> {
        self.push_from_section(message, DEFAULT_START_SECTION)
    }

    /// Append a field, taking its sections from `section` onwards.
    ///
    /// Sections before `section` come from what is already in the multi-field
    /// message, so a lower number repeats more of the field's own metadata.
    ///
    /// Fails with [`Code::InvalidMessage`] if the message claims more bytes
    /// than it has, as a damaged one can.
    pub fn push_from_section(&mut self, message: &GribMessage, section: u8) -> Result<()> {
        // The library copies by the length the message claims, which before
        // 2.51.0 it does not compare with the memory the message has.
        let held = message.byte_len()?;
        let claimed: i64 = message.get("totalLength")?;
        if !usize::try_from(claimed).is_ok_and(|claimed| claimed <= held) {
            return Err(Error::from(Code::InvalidMessage));
        }
        check!(sys::codes_grib_multi_handle_append(
            message.as_ptr(),
            c_int::from(section),
            self.raw.as_ptr(),
        ))
    }

    /// Write the multi-field message to `out`.
    pub fn write_to(&self, out: impl Write) -> Result<()> {
        ffi::with_memstream(out, |stream| {
            check!(sys::codes_grib_multi_handle_write(
                self.raw.as_ptr(),
                stream
            ))
        })
    }

    /// The multi-field message's bytes.
    pub fn to_vec(&self) -> Result<Vec<u8>> {
        let mut bytes = Vec::new();
        self.write_to(&mut bytes)?;
        Ok(bytes)
    }
}

impl Drop for GribMultiField {
    fn drop(&mut self) {
        // SAFETY: a valid multi-field handle owned by us, freed exactly once.
        unsafe { sys::codes_grib_multi_handle_delete(self.raw.as_ptr()) };
    }
}

impl fmt::Debug for GribMultiField {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.debug_struct("GribMultiField").finish_non_exhaustive()
    }
}

#[cfg(test)]
mod tests {
    use std::path::{Path, PathBuf};

    use super::*;
    use crate::file::GribFile;

    /// The in-repo sample, or `None` when not building from the repo
    /// checkout — the test skips then, as the integration tests do.
    fn sample() -> Option<PathBuf> {
        let path = Path::new(env!("CARGO_MANIFEST_DIR")).join("../../../samples/GRIB2.tmpl");
        path.exists().then_some(path)
    }

    /// A GRIB 2 message with sections of these numbers and lengths, filled
    /// with zeros.
    fn sized(sections: &[(u8, u8)]) -> Vec<u8> {
        let mut bytes = b"GRIB\0\0\0\x02\0\0\0\0\0\0\0\0".to_vec();
        for &(number, length) in sections {
            bytes.extend_from_slice(&[0, 0, 0, length, number]);
            bytes.resize(bytes.len() + usize::from(length) - 5, 0);
        }
        bytes.extend_from_slice(b"7777");
        claim(&mut bytes, 0);
        bytes
    }

    /// Say in octets 9 to 16 that the message has `more` bytes than it has.
    fn claim(bytes: &mut [u8], more: i64) {
        let length = bytes.len() as u64;
        bytes[8..16].copy_from_slice(&length.wrapping_add_signed(more).to_be_bytes());
    }

    /// A GRIB 2 message with sections of these numbers, of 6 bytes each.
    fn message(numbers: &[u8]) -> Vec<u8> {
        sized(
            &numbers
                .iter()
                .map(|&number| (number, 6))
                .collect::<Vec<_>>(),
        )
    }

    #[test]
    fn a_length_beyond_the_bytes_has_no_count() {
        let good = message(&[1, 3, 4, 5, 6, 7]);
        for more in [1, 4096, i64::MIN] {
            let mut bytes = good.clone();
            claim(&mut bytes, more);
            let err = field_count(&bytes).expect_err("bytes are missing");
            assert_eq!(err.code(), Some(Code::WrongLength), "{more} more");
        }

        // Bytes beyond the claimed length are not part of the message, as for
        // the C reader, which then looks for the end section at that length.
        let mut bytes = good.clone();
        bytes.extend_from_slice(b"beyond");
        assert_eq!(field_count(&bytes).expect("a whole message"), 1);
        for less in [-1, -4, -10] {
            let mut bytes = good.clone();
            claim(&mut bytes, less);
            assert!(field_count(&bytes).is_err(), "{less}");
        }
    }

    /// The bitmap section says in its octet 6 where the bitmap is.
    #[test]
    fn a_bitmap_section_has_six_bytes_or_more() {
        let of = |six| sized(&[(1, 5), (3, 5), (4, 5), (5, 5), (6, six), (7, 5)]);
        assert_eq!(field_count(&of(6)).expect("a good message"), 1);
        let err = field_count(&of(5)).expect_err("no room for the indicator");
        assert_eq!(err.code(), Some(Code::WrongLength));
    }

    #[test]
    fn fields_are_counted_from_the_section_headers() {
        for (numbers, fields) in [
            (&[1, 3, 4, 5, 6, 7][..], 1),
            (&[1, 2, 3, 4, 5, 6, 7], 1),
            (&[1, 3, 4, 5, 6, 7, 4, 5, 6, 7], 2),
            (&[1, 3, 4, 5, 6, 7, 3, 4, 5, 6, 7], 2),
            (&[1, 2, 3, 4, 5, 6, 7, 2, 3, 4, 5, 6, 7, 4, 5, 6, 7], 3),
        ] {
            let count = field_count(&message(numbers)).expect("a good message");
            assert_eq!(count, fields, "{numbers:?}");
        }
        // GRIB 1 has no such sections.
        assert_eq!(field_count(b"GRIB\0\0\x0c\x017777").expect("GRIB 1"), 1);
    }

    #[test]
    fn a_damaged_message_has_no_count() {
        let code = |bytes: &[u8]| field_count(bytes).expect_err("damaged").code();

        for numbers in [
            &[][..],
            &[1, 3, 4, 5, 6],
            &[1, 3, 4, 5, 6, 7, 4],
            &[3, 4, 5, 6, 7],
            &[1, 4, 5, 6, 7],
            &[1, 3, 4, 6, 7],
            &[1, 3, 4, 5, 6, 7, 5, 6, 7],
            &[1, 3, 4, 5, 6, 7, 1, 3, 4, 5, 6, 7],
            &[1, 3, 4, 5, 6, 7, 0],
            &[1, 3, 4, 5, 6, 7, 8],
        ] {
            assert!(code(&message(numbers)).is_some(), "{numbers:?}");
        }

        // The length of the last section: none, less than its header, up to
        // the end section, into it, and past the message.
        let good = message(&[1, 3, 4, 5, 6, 7]);
        let at = good.len() - 10;
        for length in [0, 4, 7, 10, 11, u32::MAX] {
            let mut bytes = good.clone();
            bytes[at..at + 4].copy_from_slice(&length.to_be_bytes());
            assert_eq!(code(&bytes), Some(Code::WrongLength), "length {length}");
        }
        // Too short by one, so that the end section is not where it should be.
        let mut bytes = good.clone();
        bytes[at + 3] = 5;
        assert!(code(&bytes).is_some());

        // Cut off anywhere, with the old length and with the new one, and not
        // a GRIB message at all.
        for end in 0..good.len() {
            let mut cut = good[..end].to_vec();
            assert!(code(&cut).is_some(), "cut at {end}");
            if end >= 16 {
                claim(&mut cut, 0);
                assert!(code(&cut).is_some(), "cut at {end}");
            }
        }
        assert_eq!(code(b"BUFR\0\0\x08\x047777"), Some(Code::InvalidMessage));
    }

    #[test]
    fn a_panicking_read_still_switches_it_back() {
        let Some(path) = sample() else {
            return;
        };

        // Nothing in the crate unwinds out of a C call today, but the switch
        // being on is exactly the state that must not outlive the call that
        // wanted it: were it left on, every count below — in any thread, for
        // the rest of the process — would fail with `NotImplemented`.
        let hook = std::panic::take_hook();
        std::panic::set_hook(Box::new(|_| {}));
        let panicked = std::panic::catch_unwind(|| reading(true, || panic!("a read gave up")));
        std::panic::set_hook(hook);
        assert!(panicked.is_err(), "the panic is what is being recovered");

        // The panic also poisoned the lock, which must not stop the next
        // reader either.
        let file = GribFile::open(&path).expect("the sample opens");
        assert_eq!(file.count().expect("counting after the panic"), 1);
    }
}
