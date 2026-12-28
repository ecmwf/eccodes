//! The feature `jpg` of this crate alone decides whether a vendored ecCodes has
//! JPEG 2000, whatever the machine has.

#![cfg(feature = "vendored")]

use std::path::Path;

#[test]
fn eccodes_has_jpeg2000_exactly_with_the_feature_jpg() {
    let header = Path::new(env!("OUT_DIR")).join("install/eccodes/include/eccodes_config.h");
    let text = std::fs::read_to_string(&header)
        .unwrap_or_else(|err| panic!("cannot read {}: {err}", header.display()));
    for name in ["HAVE_JPEG", "HAVE_LIBOPENJPEG"] {
        let on = text
            .lines()
            .any(|line| line.split_whitespace().eq(["#define", name, "1"]));
        assert_eq!(on, cfg!(feature = "jpg"), "{name} in {}", header.display());
    }
}
