//! The `count` key reads a counter of the library, which every file read in
//! the process moves. So this test has a binary of its own.

use std::path::Path;

use eccodes::{GribFile, GribMessage};

#[test]
fn messages_from_memory_leave_the_count() -> eccodes::Result<()> {
    let sample = Path::new(env!("CARGO_MANIFEST_DIR")).join("../../../samples/GRIB2.tmpl");
    // Not building from the repo checkout (e.g. a packaged crate).
    if !sample.exists() {
        return Ok(());
    }
    let grib = std::fs::read(sample)?;
    let two = Path::new(env!("CARGO_TARGET_TMPDIR")).join("count.grib2");
    std::fs::write(&two, [&grib[..], &grib].concat())?;

    // Reading a file counts its messages.
    for message in &GribFile::open(&two)? {
        message?;
    }

    let message = GribFile::messages_from(&grib[..])
        .next()
        .expect("the sample holds a message")?;
    assert_eq!(message.get::<i64>("count")?, 2);
    assert_eq!(message.get::<i64>("countTotal")?, 2);

    let message = GribMessage::from_bytes(&grib)?;
    assert_eq!(message.get::<i64>("count")?, 2);
    assert_eq!(message.get::<i64>("countTotal")?, 2);
    Ok(())
}
