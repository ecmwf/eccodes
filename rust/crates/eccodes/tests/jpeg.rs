//! JPEG 2000 packing (`grid_jpeg`).

// Loop indices cast to f64 stay far below 2^52.
#![allow(clippy::cast_precision_loss)]

use eccodes::{GribMessage, Library};

const BITS_PER_VALUE: i64 = 16;

#[test]
fn grid_jpeg_round_trip() -> eccodes::Result<()> {
    // A vendored build with `jpg` must have it. Any other build may lack it.
    if cfg!(all(feature = "vendored", feature = "jpg")) {
        assert!(
            Library::has_feature("JPG"),
            "a vendored build with the feature `jpg` has no JPEG 2000"
        );
    } else if !Library::has_feature("JPG") {
        return Ok(());
    }

    let mut message = GribMessage::from_sample("GRIB2")?;
    let count = message.key("values").len()?;
    assert!(count >= 256, "too few values for JPEG 2000: {count}");
    // Not constant: a constant field is stored without any packed data.
    let values: Vec<f64> = (0..count)
        .map(|i| 40.0_f64.mul_add((i as f64 * 0.05).sin(), 273.0))
        .collect();
    message.set("bitsPerValue", BITS_PER_VALUE)?;
    message.set_values(&values)?;
    message.set("packingType", "grid_jpeg")?;
    let bytes = message.to_vec()?;

    let reread = GribMessage::from_bytes(&bytes)?;
    assert_eq!(reread.get::<String>("packingType")?, "grid_jpeg");
    assert_eq!(reread.get::<i64>("bitsPerValue")?, BITS_PER_VALUE);
    let decoded = reread.values()?;
    assert_eq!(decoded.len(), count);

    // The packing step is a power of two, at most twice the range of the values
    // divided by the largest packed integer. The error is half a step at most.
    let range = 80.0;
    let tolerance = range / f64::from((1_u32 << BITS_PER_VALUE) - 1);
    for (i, (decoded, value)) in decoded.iter().zip(&values).enumerate() {
        assert!(
            (decoded - value).abs() <= tolerance,
            "value {i}: {decoded} vs {value}"
        );
    }
    Ok(())
}

#[test]
#[cfg(all(feature = "vendored", not(feature = "jpg")))]
fn a_vendored_build_without_jpg_has_no_jpeg2000() {
    assert!(!Library::has_feature("JPG"));
}
