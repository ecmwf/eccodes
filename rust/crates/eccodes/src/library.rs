//! [`Library`] — the eccodes C library itself: which build is loaded, where
//! it looks for its definitions, and the tables it can compute.
//!
//! ```no_run
//! use eccodes::{Library, Version};
//!
//! # fn main() -> eccodes::Result<()> {
//! println!("eccodes {}", Library::version());
//! if Library::version() < Version::new(2, 49, 0) {
//!     println!("older than this crate was written against");
//! }
//! Library::set_definitions_path("/usr/share/eccodes/definitions")?;
//! # Ok(())
//! # }
//! ```
//!
//! Everything here is process-wide: the C library keeps one context, and
//! these calls configure it for the whole program.
//!
//! The library that is loaded at run time need not be the one that the program
//! was built with. A `vendored` build checks it before its first message;
//! [`Library::version`] and [`Library::has_feature`] let any program check what
//! it needs.

use std::ffi::{CStr, CString, c_char, c_int, c_void};
use std::fmt;
use std::path::{Path, PathBuf};
use std::ptr::{self, NonNull};
use std::sync::OnceLock;

use eccodes_sys as sys;

use crate::error::{Code, Error, Result, check};
use crate::ffi;

/// A released version of the eccodes C library.
#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct Version {
    /// Major version.
    pub major: u32,
    /// Minor version.
    pub minor: u32,
    /// Patch version.
    pub patch: u32,
}

impl Version {
    /// A version from its three parts.
    #[must_use]
    pub const fn new(major: u32, minor: u32, patch: u32) -> Self {
        Self {
            major,
            minor,
            patch,
        }
    }

    /// Unpack the library's `MMmmpp` encoding, e.g. `24900` for 2.49.0.
    fn from_packed(packed: i64) -> Self {
        let part = |value: i64| u32::try_from(value).unwrap_or(0);
        Self {
            major: part(packed / 10_000),
            minor: part((packed / 100) % 100),
            patch: part(packed % 100),
        }
    }
}

impl fmt::Display for Version {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        write!(f, "{}.{}.{}", self.major, self.minor, self.patch)
    }
}

/// The eccodes C library loaded into this process.
///
/// A handle to something global rather than something owned — hence
/// associated functions and no constructor.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct Library;

impl Library {
    /// The library's version.
    #[must_use]
    pub fn version() -> Version {
        // SAFETY: takes no arguments and returns a packed integer.
        Version::from_packed(unsafe { sys::codes_get_api_version() })
    }

    /// Whether the library has the feature `name`, such as `"MEMFS"` (the
    /// definitions and samples are built in) or `"AEC"` (CCSDS packing).
    ///
    /// The names are those of `codes_get_features`, in upper case. The answer
    /// is `false` for a name that the library does not know, and for a library
    /// older than 2.38.0, which cannot tell.
    #[must_use]
    pub fn has_feature(name: &str) -> bool {
        feature(name).unwrap_or(false)
    }

    /// The licences of libaec and `OpenJPEG`. Empty in a `system` build.
    ///
    /// A `vendored` build makes these libraries for the features `aec` and
    /// `jpg`. The licences ask that their texts come with every copy of the
    /// built libraries. So every program with a `vendored` build holds both
    /// texts, whatever its features are. Let it show them, for example with an
    /// option `--licenses`.
    #[must_use]
    pub const fn third_party_licenses() -> &'static str {
        THIRD_PARTY_LICENSES
    }

    /// The commit the library was built from.
    #[must_use]
    pub fn git_sha1() -> &'static str {
        // SAFETY: returns a static NUL-terminated string, never NULL.
        unsafe { ffi::static_str(sys::codes_get_git_sha1()) }.unwrap_or_default()
    }

    /// When the library was built.
    #[must_use]
    pub fn build_date() -> &'static str {
        // SAFETY: returns a static NUL-terminated string, never NULL.
        unsafe { ffi::static_str(sys::codes_get_build_date()) }.unwrap_or_default()
    }

    /// Where the library looks for sample messages — the names
    /// [`Message::from_sample`](crate::Message::from_sample) accepts.
    pub fn samples_path() -> Result<PathBuf> {
        // SAFETY: a NULL context selects the default one; the returned string
        // is owned by the library and outlives the call.
        let path = unsafe { ffi::static_str(sys::codes_samples_path(ptr::null())) };
        path.map(PathBuf::from)
            .ok_or_else(|| Error::from(Code::NullPointer))
    }

    /// Look for sample messages in `path` instead.
    pub fn set_samples_path(path: impl AsRef<Path>) -> Result<()> {
        let path = path.as_ref();
        let cpath = ffi::cpath(path)?;
        // SAFETY: a NULL context selects the default one; `cpath` is
        // NUL-terminated and copied by the library.
        unsafe { sys::codes_context_set_samples_path(ptr::null_mut(), cpath.as_ptr()) };
        Ok(())
    }

    /// Look for key definitions in `path` instead.
    pub fn set_definitions_path(path: impl AsRef<Path>) -> Result<()> {
        let path = path.as_ref();
        let cpath = ffi::cpath(path)?;
        // SAFETY: as for `set_samples_path`.
        unsafe { sys::codes_context_set_definitions_path(ptr::null_mut(), cpath.as_ptr()) };
        Ok(())
    }

    /// Print the library's debug output — wherever
    /// [`set_logging`](Self::set_logging) says diagnostics go.
    pub fn set_debug(enabled: bool) {
        // SAFETY: a NULL context selects the default one.
        unsafe { sys::codes_context_set_debug(ptr::null_mut(), i32::from(enabled)) };
    }

    /// The `2 * n` Gaussian latitudes of a global Gaussian grid of order `n`,
    /// from north to south.
    ///
    /// `n` is the Gaussian number — 640 for O640, and so on.
    pub fn gaussian_latitudes(n: usize) -> Result<Vec<f64>> {
        let mut latitudes = vec![0.0_f64; n.saturating_mul(2)];
        check!(sys::codes_get_gaussian_latitudes(
            ffi::to_c_long(n)?,
            latitudes.as_mut_ptr()
        ))?;
        Ok(latitudes)
    }
}

/// See [`Library::third_party_licenses`]. The texts are those of the releases
/// that eccodes-sys builds.
///
/// `#[used]` keeps them in a program that never shows them.
#[used]
static THIRD_PARTY_LICENSES: &str = if cfg!(eccodes_vendored) {
    concat!(
        "libaec\n\n",
        include_str!("../licenses/libaec.txt"),
        "\nOpenJPEG\n\n",
        include_str!("../licenses/openjpeg.txt"),
    )
} else {
    ""
};

/// `codes_get_features` of `eccodes.h`.
type GetFeatures = unsafe extern "C" fn(*mut c_char, *mut libc::size_t, c_int) -> c_int;

/// `codes_is_feature_enabled` of `eccodes.h`.
type IsFeatureEnabled = unsafe extern "C" fn(*const c_char) -> c_int;

/// `CODES_FEATURES_ALL` of `eccodes.h`.
const ALL_FEATURES: c_int = 0;

/// [`Library::has_feature`], or `None` if the library cannot tell.
fn feature(name: &str) -> Option<bool> {
    let get_features = symbol(c"codes_get_features")?.as_ptr();
    let is_enabled = symbol(c"codes_is_feature_enabled")?.as_ptr();
    // SAFETY: the functions of these names have these signatures.
    let (get_features, is_enabled) = unsafe {
        (
            std::mem::transmute::<*mut c_void, GetFeatures>(get_features),
            std::mem::transmute::<*mut c_void, IsFeatureEnabled>(is_enabled),
        )
    };

    // The library logs an error when asked about a name that it does not know,
    // so it is first asked for the names, which it separates by spaces. It
    // checks the length only after it has written them, so the buffer is far
    // larger than the names, which take about 100 bytes.
    let mut names = [0_u8; 1024];
    let mut len = names.len();
    // SAFETY: `names` has `len` bytes to write to.
    let status = unsafe { get_features(names.as_mut_ptr().cast(), &raw mut len, ALL_FEATURES) };
    if status != 0 {
        return None;
    }
    let known = CStr::from_bytes_until_nul(&names)
        .ok()?
        .to_bytes()
        .split(|&byte| byte == b' ')
        .any(|known| known == name.as_bytes());
    if !known {
        return Some(false);
    }
    let name = ffi::cstring(name).ok()?;
    // SAFETY: a NUL-terminated string that is only read.
    Some(unsafe { is_enabled(name.as_ptr()) } == 1)
}

/// The loader's record of the file that `address` is in.
fn object_of(address: *const c_void) -> Option<libc::Dl_info> {
    let mut info = std::mem::MaybeUninit::<libc::Dl_info>::uninit();
    // SAFETY: any address can be asked about; `info` is writable.
    if unsafe { libc::dladdr(address, info.as_mut_ptr()) } == 0 {
        return None;
    }
    // SAFETY: `dladdr` filled `info`, as it did not return 0.
    Some(unsafe { info.assume_init() })
}

/// The file that the loader took the ecCodes library from.
fn loaded_file() -> Option<CString> {
    let mut library = object_of(sys::codes_get_api_version as *const c_void)?;
    // In a program that is not position independent, the address of a function
    // of a library can be that of a stub in the program itself. The definition
    // after the program's own is then the library's.
    if library.dli_fbase == object_of(loaded_file as *const c_void)?.dli_fbase {
        // SAFETY: a NUL-terminated name.
        let next = unsafe { libc::dlsym(libc::RTLD_NEXT, c"codes_get_api_version".as_ptr()) };
        library = object_of(NonNull::new(next)?.as_ptr())?;
    }
    if library.dli_fname.is_null() {
        return None;
    }
    // SAFETY: a NUL-terminated string of the loader, which keeps it while the
    // library is loaded.
    Some(unsafe { CStr::from_ptr(library.dli_fname) }.to_owned())
}

/// `name` in the ecCodes library that is loaded, or `None` if it has none.
///
/// For functions that an older library does not have. A direct reference to
/// one would make the loader refuse such a library, with a message of its own,
/// before the program starts.
fn symbol(name: &CStr) -> Option<NonNull<c_void>> {
    let file = loaded_file()?;
    // SAFETY: a NUL-terminated name; `RTLD_NOLOAD` loads nothing, it only
    // gives a handle to the library that is loaded.
    let library = unsafe { libc::dlopen(file.as_ptr(), libc::RTLD_LAZY | libc::RTLD_NOLOAD) };
    if library.is_null() {
        return None;
    }
    // SAFETY: an open handle and a NUL-terminated name.
    let symbol = unsafe { libc::dlsym(library, name.as_ptr()) };
    // SAFETY: closes the handle of above; the program keeps the library loaded.
    unsafe { libc::dlclose(library) };
    NonNull::new(symbol)
}

/// What a loaded library lacks to replace the one of a `vendored` build.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
struct Lacks {
    /// It is older than that one.
    version: bool,
    /// It has no memfs, and that one has.
    memfs: bool,
}

/// Compare the loaded library with the one of the build; `None` accepts it.
fn lacks(loaded: Version, built: Version, memfs_needed: bool, memfs_there: bool) -> Option<Lacks> {
    let lacks = Lacks {
        version: loaded < built,
        memfs: memfs_needed && !memfs_there,
    };
    (lacks.version || lacks.memfs).then_some(lacks)
}

/// The version of the ecCodes that a `vendored` build made, from its header
/// (see `build.rs`). `None` in a `system` build, and on docs.rs, which makes no
/// library.
fn built_version() -> Option<Version> {
    let packed = option_env!("ECCODES_RS_BUILT_VERSION")?;
    packed.parse().ok().map(Version::from_packed)
}

/// Why the loaded library cannot be used, or `None` if it can.
fn refusal() -> Option<String> {
    let built = built_version()?;
    let memfs_needed = option_env!("ECCODES_RS_BUILT_MEMFS").is_some();
    let loaded = Library::version();
    let memfs_there = memfs_needed && Library::has_feature("MEMFS");
    let lacks = lacks(loaded, built, memfs_needed, memfs_there)?;

    let file = loaded_file().map_or_else(
        || "an unknown file".to_owned(),
        |file| file.to_string_lossy().into_owned(),
    );
    let older = lacks.version.then_some("is older");
    let without_memfs = lacks
        .memfs
        .then_some("has no built-in definitions and samples (memfs)");
    let missing = older
        .into_iter()
        .chain(without_memfs)
        .collect::<Vec<_>>()
        .join(" and ");
    let search_path = if cfg!(target_os = "macos") {
        "DYLD_LIBRARY_PATH"
    } else {
        "LD_LIBRARY_PATH"
    };
    Some(format!(
        "this program was built with ecCodes {built}, but at run time it loaded ecCodes {loaded} \
         from {file}, which {missing}. Add `bindman_utils::install_runtime_libs();` to the \
         build.rs of the program, with `bindman-utils` in its build-dependencies, and build it \
         again. If build.rs has this line already, check {search_path}."
    ))
}

/// Refuse a library that cannot replace the one of a `vendored` build. To be
/// called before the first handle or index of the process is made.
///
/// The answer is kept: every later call only reads it.
pub fn check_loaded() -> Result<()> {
    static REFUSAL: OnceLock<Option<String>> = OnceLock::new();
    REFUSAL
        .get_or_init(refusal)
        .as_ref()
        .map_or(Ok(()), |why| Err(Error::unsuitable_library(why.clone())))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn version_unpacks_the_librarys_encoding() {
        // The C API reports 2.49.0 as the integer 24900; the point of `Version`
        // is that callers never see that.
        assert_eq!(Version::from_packed(24_900), Version::new(2, 49, 0));
        assert_eq!(Version::from_packed(21_007), Version::new(2, 10, 7));
        assert_eq!(Version::from_packed(0), Version::new(0, 0, 0));
    }

    #[test]
    fn versions_order_by_significance() {
        // Ordering is what callers actually do with a version.
        assert!(Version::new(2, 49, 0) > Version::new(2, 9, 9));
        assert!(Version::new(2, 49, 0) < Version::new(10, 0, 0));
    }

    #[test]
    fn version_displays_as_three_parts() {
        assert_eq!(Version::new(2, 49, 0).to_string(), "2.49.0");
    }

    const BUILT: Version = Version::new(2, 51, 0);
    const OLDER: Version = Version::new(2, 41, 0);
    const NEWER: Version = Version::new(2, 52, 0);

    const fn lacking(version: bool, memfs: bool) -> Lacks {
        Lacks { version, memfs }
    }

    #[test]
    fn an_older_library_is_refused() {
        assert_eq!(lacks(OLDER, BUILT, true, true), Some(lacking(true, false)));
        assert_eq!(lacks(OLDER, BUILT, true, false), Some(lacking(true, true)));
    }

    #[test]
    fn a_library_without_the_memfs_of_the_build_is_refused() {
        assert_eq!(lacks(BUILT, BUILT, true, false), Some(lacking(false, true)));
        assert_eq!(lacks(NEWER, BUILT, true, false), Some(lacking(false, true)));
    }

    #[test]
    fn a_library_that_is_new_enough_and_has_memfs_is_accepted() {
        assert_eq!(lacks(BUILT, BUILT, true, true), None);
        assert_eq!(lacks(NEWER, BUILT, true, true), None);
    }

    #[test]
    fn memfs_is_demanded_only_of_a_build_that_has_it() {
        assert_eq!(lacks(BUILT, BUILT, false, false), None);
        assert_eq!(
            lacks(OLDER, BUILT, false, false),
            Some(lacking(true, false))
        );
    }

    #[test]
    #[cfg(eccodes_vendored)]
    fn a_vendored_build_knows_what_it_was_built_with() {
        assert_eq!(built_version(), Some(Library::version()));
        // eccodes-sys up to 2.51.0 does not build memfs in.
        let memfs = option_env!("ECCODES_RS_BUILT_MEMFS").is_some();
        assert_eq!(Library::has_feature("MEMFS"), memfs);
        assert!(check_loaded().is_ok());
    }
}
