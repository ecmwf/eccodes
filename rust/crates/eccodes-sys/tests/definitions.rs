//! Packages that build on a vendored ecCodes read its definition files from the
//! install folder, for example to generate tables when `CMake` configures them.
//! The library having them built in does not help these.

#![cfg(feature = "vendored")]

use std::path::Path;

fn assert_installed(names: &[&str]) {
    let definitions = Path::new(env!("OUT_DIR")).join("install/eccodes/share/eccodes/definitions");
    for name in names {
        let file = definitions.join(name);
        assert!(file.is_file(), "not installed: {}", file.display());
    }
}

#[test]
fn the_install_folder_holds_the_definitions() {
    assert_installed(&["boot.def"]);
}

/// `CMake` leaves the GRIB definitions out without `product-grib`.
#[cfg(feature = "product-grib")]
#[test]
fn the_install_folder_holds_the_grib2_definitions() {
    assert_installed(&[
        "grib2/paramId.def",
        "grib2/paramId.chemsplit.def",
        "grib2/localConcepts/ecmf/paramId.def",
        "grib2/localConcepts/ecmf/paramId.chemsplit.def",
    ]);
}
