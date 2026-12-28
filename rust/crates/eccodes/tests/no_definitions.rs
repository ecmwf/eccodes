//! A message the library cannot create is an error, the same from a reader and
//! from bytes.
//!
//! A test binary of its own, because it replaces the definitions of the whole
//! process.

use std::path::Path;
use std::sync::Once;

use eccodes::{AnyFile, Code, Library, Message};

/// The smallest GRIB 2 message: indicator section and end section.
const MESSAGE: &[u8] = b"GRIB\0\0\0\x02\0\0\0\0\0\0\0\x147777";

/// Leave the library without definitions, before any test creates a message.
fn without_definitions() {
    static SET: Once = Once::new();
    SET.call_once(|| {
        let definitions = Path::new(env!("CARGO_TARGET_TMPDIR")).join("unreadable_definitions");
        std::fs::create_dir_all(&definitions).expect("create the folder");
        // A `boot.def` that does not parse.
        std::fs::write(definitions.join("boot.def"), "this is not a definition\n")
            .expect("write boot.def");
        Library::set_definitions_path(&definitions).expect("set the definitions path");
    });
}

#[test]
fn reader_reports_a_message_that_cannot_be_created() {
    without_definitions();
    let stream = [MESSAGE, MESSAGE].concat();

    let mut messages = AnyFile::messages_from(&stream[..]);
    let err = messages
        .next()
        .expect("the failure is reported, not taken for the end")
        .expect_err("the library has no definitions to create the message with");
    assert_eq!(err.code(), Some(Code::InvalidMessage), "{err}");
    assert!(messages.next().is_none(), "a failed stream is done");
}

#[test]
fn from_bytes_reports_a_message_that_cannot_be_created() {
    without_definitions();
    let err = <Message>::from_bytes(MESSAGE)
        .expect_err("the library has no definitions to create the message with");
    assert_eq!(err.code(), Some(Code::InvalidMessage), "{err}");
}
