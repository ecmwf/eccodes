//! An installable program that reads a GRIB sample, turns it into bytes and
//! reads them back. It only succeeds when the program finds its libraries,
//! samples and definitions at runtime.

use std::error::Error;
use std::process::ExitCode;

use eccodes::{GribFile, GribMessage, Library};

const SAMPLE: &str = "GRIB2";

/// The `shortName` of that sample, which only the definitions can tell.
const SHORT_NAME: &str = "t";

fn main() -> ExitCode {
    match check() {
        Ok(()) => ExitCode::SUCCESS,
        Err(err) => {
            eprintln!("eccodes-example: {err}");
            ExitCode::FAILURE
        }
    }
}

fn check() -> Result<(), Box<dyn Error>> {
    println!("eccodes {}", Library::version());

    let bytes = GribMessage::from_sample(SAMPLE)?.to_vec()?;
    let message = GribFile::messages_from(&bytes[..])
        .next()
        .ok_or("the bytes of the sample hold no GRIB message")??;

    let short_name: String = message.get("shortName")?;
    if short_name != SHORT_NAME {
        return Err(format!("shortName is {short_name:?}, expected {SHORT_NAME:?}").into());
    }

    let values = message.values()?;
    if values.is_empty() {
        return Err("the message has no values".into());
    }

    println!("shortName {short_name}, {} values", values.len());
    Ok(())
}
