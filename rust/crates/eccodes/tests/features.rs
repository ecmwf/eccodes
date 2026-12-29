//! What the loaded library says it can do.
//!
//! A test binary of its own, because it replaces the log handler and the
//! definitions of the whole process.

use std::sync::{Arc, Mutex};

use eccodes::Library;

#[test]
fn an_unknown_feature_is_not_there_and_the_library_says_nothing() {
    let said = Arc::new(Mutex::new(Vec::new()));
    let log = Arc::clone(&said);
    Library::set_log_handler(move |_, message| {
        log.lock().expect("the log").push(message.to_owned());
    });

    for name in ["NO_SUCH_FEATURE", "memfs", "MEM", "", "MEMFS\0"] {
        assert!(!Library::has_feature(name), "{name:?}");
    }

    assert_eq!(*said.lock().expect("the log"), Vec::<String>::new());
}

#[cfg(not(eccodes_vendored))]
#[test]
fn a_system_build_has_no_licences_of_other_libraries() {
    assert_eq!(Library::third_party_licenses(), "");
}

/// The tests of a build that makes the C library, as `build.rs` tells.
#[cfg(eccodes_vendored)]
mod vendored {
    use eccodes::{GribMessage, Library};

    /// Whether the library was built with memfs. eccodes-sys up to 2.51.0 does
    /// not build it in.
    const MEMFS: bool = option_env!("ECCODES_RS_BUILT_MEMFS").is_some();

    #[test]
    fn a_vendored_build_has_the_licences_of_the_libraries_that_it_makes() {
        let licenses = Library::third_party_licenses();
        for owner in ["Mathis Rosenhauer", "Universite catholique de Louvain"] {
            assert!(licenses.contains(owner), "{owner}");
        }
    }

    #[test]
    fn a_vendored_build_tells_that_it_has_memfs() {
        assert_eq!(Library::has_feature("MEMFS"), MEMFS);
    }

    #[test]
    fn definitions_path_can_be_set_after_the_first_message() {
        // `/MEMFS` is there only with memfs.
        if !MEMFS {
            return;
        }
        let first = GribMessage::from_sample("GRIB2").expect("the first message");
        Library::set_definitions_path("/MEMFS/definitions").expect("set the definitions path");
        let second = GribMessage::from_sample("GRIB2").expect("a message after it");
        for message in [first, second] {
            assert_eq!(message.get::<String>("shortName").expect("shortName"), "t");
        }
    }
}
