//! A missing definition file is reported as such, the same from a reader and
//! from bytes: not as a message that is invalid.
//!
//! A test binary of its own, because it changes the definitions of the whole
//! process, and a missing definition file stops the library for good.

use std::path::Path;

use eccodes::{AnyFile, Code, Library, Message, Version};

/// The smallest GRIB 2 message: indicator section and end section.
const MESSAGE: &[u8] = b"GRIB\0\0\0\x02\0\0\0\0\0\0\0\x147777";

#[test]
fn a_missing_definition_file_is_reported_as_such() {
    // Older versions end the process when a definition file is missing.
    if Library::version() < Version::new(2, 51, 1) {
        return;
    }
    let definitions = Path::new(env!("CARGO_MANIFEST_DIR")).join("../../../definitions");
    // Not building from the repo checkout (e.g. a packaged crate).
    let Ok(boot) = std::fs::read_to_string(definitions.join("boot.def")) else {
        return;
    };

    // A `boot.def` that also includes a file which does not exist, found
    // before the one of the checkout.
    let broken = Path::new(env!("CARGO_TARGET_TMPDIR")).join("missing_definitions");
    std::fs::create_dir_all(&broken).expect("create the folder");
    std::fs::write(
        broken.join("boot.def"),
        format!("{boot}\ninclude \"missing_definitions_test.def\"\n"),
    )
    .expect("write boot.def");
    let path = std::env::join_paths([broken.as_path(), definitions.as_path()])
        .expect("join the definitions folders");
    Library::set_definitions_path(Path::new(&path)).expect("set the definitions path");

    let err = <Message>::from_bytes(MESSAGE)
        .expect_err("a definition file is missing, so there is no message");
    assert_eq!(err.code(), Some(Code::NoDefinitions), "{err}");

    let stream = [MESSAGE, MESSAGE].concat();
    let mut messages = AnyFile::messages_from(&stream[..]);
    let err = messages
        .next()
        .expect("the failure is reported, not taken for the end")
        .expect_err("a definition file is missing, so there is no message");
    assert_eq!(err.code(), Some(Code::NoDefinitions), "{err}");
    assert!(messages.next().is_none(), "a failed stream is done");
}
