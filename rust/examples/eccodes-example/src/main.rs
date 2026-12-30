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

    // A vendored build has JPEG 2000. An installed ecCodes may lack it.
    if cfg!(feature = "vendored") || Library::has_feature("JPG") {
        check_jpeg(values.len())?;
    } else {
        println!("JPEG 2000: not in this ecCodes, skipped");
    }
    Ok(())
}

/// Pack `count` values with JPEG 2000 and read them back from the bytes.
fn check_jpeg(count: usize) -> Result<(), Box<dyn Error>> {
    // Not constant: a constant field is stored without any packed data.
    let values: Vec<f64> = (0..count)
        .map(|i| f64::from(u8::from(i % 7 == 0)))
        .collect();
    let mut message = GribMessage::from_sample(SAMPLE)?;
    message.set("bitsPerValue", 16_i64)?;
    message.set_values(&values)?;
    message.set("packingType", "grid_jpeg")?;

    let reread = GribMessage::from_bytes(&message.to_vec()?)?;
    let packing: String = reread.get("packingType")?;
    let decoded = reread.values()?;
    let same = decoded.len() == count
        && decoded
            .iter()
            .zip(&values)
            .all(|(decoded, value)| (decoded - value).abs() < 1e-3);
    if packing != "grid_jpeg" || !same {
        return Err(format!("JPEG 2000: the values came back wrong ({packing})").into());
    }

    println!("JPEG 2000: {count} values read back");
    Ok(())
}
