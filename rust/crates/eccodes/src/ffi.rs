//! C plumbing — crate-internal.
//!
//! Everything the C API needs but a Rust caller should never see lives here:
//! NUL-terminated strings, owned `FILE*` streams, library-allocated string
//! arrays and the `c_int`/`usize` conversions. No item in this module is
//! public, and no type in the public API mentions one.
//!
//! The rule for the rest of the crate: call `sys::` functions freely, but
//! build no `CString`, open no stream and cast no integer by hand — use the
//! helpers here, so each of those has exactly one audited implementation.

use std::ffi::{CStr, CString, c_char, c_int, c_long, c_void};
use std::io::{ErrorKind, Read, Write};
use std::path::Path;
use std::ptr::{self, NonNull};

use eccodes_sys as sys;

use crate::error::{Code, Error, ErrorContext, Result};

// A public function of `grib_api.h`, declared here and not in `eccodes-sys`:
// its releases up to 2.51.0 have no binding for it, and this crate should still
// compile with one of those in a lock file.
unsafe extern "C" {
    fn wmo_read_any_from_stream_malloc(
        stream_data: *mut c_void,
        stream_proc: Option<unsafe extern "C" fn(*mut c_void, *mut c_void, c_long) -> c_long>,
        size: *mut libc::size_t,
        err: *mut c_int,
    ) -> *mut c_void;
}

/// A NUL-terminated copy of `text`, for the C API.
pub fn cstring(text: &str) -> Result<CString> {
    Ok(CString::new(text)?)
}

/// A NUL-terminated copy of `path`, for the C API.
pub fn cpath(path: &Path) -> Result<CString> {
    CString::new(path.as_os_str().as_encoded_bytes()).map_err(Error::from)
}

/// Borrow a static string the library owns (version strings, messages,
/// paths). `None` for NULL or non-UTF-8.
///
/// # Safety
///
/// `ptr` must be NULL or point to a NUL-terminated string that lives for the
/// rest of the process — a string literal or a static buffer inside the C
/// library, never something the caller has to free.
pub unsafe fn static_str(ptr: *const c_char) -> Option<&'static str> {
    if ptr.is_null() {
        return None;
    }
    // SAFETY: non-null and NUL-terminated by the caller's contract; the
    // 'static lifetime is sound because the string outlives the process.
    unsafe { CStr::from_ptr(ptr) }.to_str().ok()
}

/// Take ownership of an array of strings the library allocated with `malloc`,
/// freeing every one of them.
///
/// Conversion failures are reported after the whole array has been freed, so
/// a bad string cannot leak the rest.
///
/// # Safety
///
/// Each non-null pointer in `ptrs` must be a NUL-terminated string allocated
/// by the C library and not freed elsewhere; ownership moves to this call.
pub unsafe fn take_strings(ptrs: &[*mut c_char]) -> Result<Vec<String>> {
    let mut values = Vec::with_capacity(ptrs.len());
    let mut failure = None;
    for &ptr in ptrs {
        if ptr.is_null() {
            continue;
        }
        // SAFETY: non-null NUL-terminated string owned by the library.
        match unsafe { CStr::from_ptr(ptr) }.to_str() {
            Ok(text) => values.push(text.to_owned()),
            Err(err) => failure = Some(err),
        }
        // SAFETY: allocated by the library with malloc; freed exactly once.
        unsafe { libc::free(ptr.cast::<c_void>()) };
    }
    failure.map_or(Ok(values), |err| Err(Error::from(err)))
}

/// Take ownership of an array of file offsets the library allocated with
/// `malloc`, freeing it.
///
/// Always call this once the C function has returned, success or not: the
/// library allocates before it can fail, and hands the array over either way.
///
/// # Safety
///
/// `offsets` must be NULL, or an array of at least `count` offsets allocated
/// by the C library and not freed elsewhere; ownership moves to this call.
pub unsafe fn take_offsets(offsets: *mut libc::off_t, count: usize) -> Result<Vec<u64>> {
    let taken = if offsets.is_null() {
        Ok(Vec::new())
    } else {
        // SAFETY: `count` offsets allocated by the library, by the caller's
        // contract.
        unsafe { std::slice::from_raw_parts(offsets, count) }
            .iter()
            .map(|&offset| u64::try_from(offset).map_err(|_| Error::from(Code::InternalError)))
            .collect()
    };
    // SAFETY: allocated by the library with malloc; freed exactly once, after
    // the last read above. `free` accepts NULL.
    unsafe { libc::free(offsets.cast::<c_void>()) };
    taken
}

/// An owned `FILE*`, closed on drop.
pub struct CFile {
    raw: NonNull<sys::FILE>,
}

impl CFile {
    /// Open `path` for reading (`fopen`).
    pub(crate) fn open(path: &Path) -> Result<Self> {
        let cpath = cpath(path)?;
        // SAFETY: NUL-terminated path and mode strings.
        let raw = unsafe { sys::fopen(cpath.as_ptr(), c"rb".as_ptr()) };
        NonNull::new(raw)
            .map(|raw| Self { raw })
            .ok_or_else(Error::last_os_error)
            .with_path(path)
    }

    pub(crate) const fn as_ptr(&self) -> *mut sys::FILE {
        self.raw.as_ptr()
    }
}

impl Drop for CFile {
    fn drop(&mut self) {
        // SAFETY: an open stream owned by us; closed exactly once.
        unsafe { sys::fclose(self.raw.as_ptr()) };
    }
}

/// A Rust reader the C library can pull messages out of.
///
/// `wmo_read_any_from_stream_malloc` reads through a callback and an opaque
/// pointer rather than a `FILE*`, which is what lets a message come from a
/// socket, a pipe or a buffer. This holds the reader that callback pulls
/// from, together with the I/O failure it hit — the C signature has nowhere
/// to put one.
///
/// The reader is called from a C frame, so a panic inside it aborts the
/// process, as any panic crossing one does.
pub struct ReadStream<'src> {
    reader: Box<dyn Read + 'src>,
    failure: Option<std::io::Error>,
}

impl<'src> ReadStream<'src> {
    pub fn new(reader: impl Read + 'src) -> Self {
        Self {
            reader: Box::new(reader),
            failure: None,
        }
    }

    /// The bytes of the next message in the reader, whatever its product
    /// (`wmo_read_any_from_stream_malloc`), or `None` at the end of the stream.
    pub fn next_message(&mut self) -> Option<Result<CBytes>> {
        let mut len: libc::size_t = 0;
        let mut status: c_int = 0;
        // SAFETY: `self` is borrowed for the call and is the stream that
        // `read_stream` expects; the out-pointers address locals.
        let buffer = unsafe {
            wmo_read_any_from_stream_malloc(
                (&raw mut *self).cast::<c_void>(),
                Some(read_stream),
                &raw mut len,
                &raw mut status,
            )
        };
        // Owned at once: the library can hand a buffer over and still fail.
        let bytes = NonNull::new(buffer.cast::<u8>()).map(|ptr| CBytes { ptr, len });

        let failed = match (Error::from_raw(status).err(), bytes) {
            (None, Some(bytes)) => return Some(Ok(bytes)),
            (failed, _) => failed,
        };
        // The end of the stream with nothing of a message read is no error.
        let ended = status == sys::CODES_END_OF_FILE && len == 0;
        // The reader's own failure is reported to C as the end of the stream,
        // and says more than the status does.
        self.failure
            .take()
            .map(Error::from)
            .or_else(|| {
                (!ended).then(|| failed.unwrap_or_else(|| Error::from(Code::InternalError)))
            })
            .map(Err)
    }
}

/// The bytes of a message in memory from `malloc`, freed on drop.
///
/// For a handle that reads them in place. The library writes into them through
/// that handle, so this type gives out their address, and a reference only to
/// bytes which no handle has.
pub struct CBytes {
    ptr: NonNull<u8>,
    len: usize,
}

// SAFETY: the sole owner of memory from `malloc`, which any thread can free.
unsafe impl Send for CBytes {}

impl CBytes {
    /// A copy of `bytes`.
    pub fn copy_of(bytes: &[u8]) -> Result<Self> {
        // SAFETY: `malloc` has no preconditions.
        let ptr = unsafe { libc::malloc(bytes.len()) };
        let ptr = NonNull::new(ptr.cast::<u8>()).ok_or_else(|| Error::from(Code::OutOfMemory))?;
        // SAFETY: a new allocation of `bytes.len()` bytes, apart from `bytes`.
        unsafe {
            ptr.as_ptr()
                .copy_from_nonoverlapping(bytes.as_ptr(), bytes.len());
        }
        Ok(Self {
            ptr,
            len: bytes.len(),
        })
    }

    /// The address and the number of the bytes.
    pub const fn as_raw_parts(&self) -> (*mut u8, usize) {
        (self.ptr.as_ptr(), self.len)
    }

    /// The bytes, while no handle has them.
    ///
    /// # Safety
    ///
    /// No handle may have been made over these bytes: the library writes into
    /// them through it.
    pub const unsafe fn as_slice(&self) -> &[u8] {
        // SAFETY: `len` bytes at `ptr`, all written: copied in by `copy_of`, or
        // read whole by the library, which else reports an error. Nothing
        // writes them, by the caller's contract.
        unsafe { std::slice::from_raw_parts(self.ptr.as_ptr(), self.len) }
    }
}

impl Drop for CBytes {
    fn drop(&mut self) {
        // SAFETY: allocated by the library with malloc and owned by us; freed
        // exactly once.
        unsafe { libc::free(self.ptr.as_ptr().cast::<c_void>()) };
    }
}

/// The `stream_proc` of a [`ReadStream`]: fill `buffer` with `len` bytes.
///
/// The library wants exactly what it asked for; `-1` says the stream ended,
/// and anything shorter is a message that stops in the middle, which it
/// reports as an I/O problem. A failure of the Rust reader is kept on the
/// stream and reported as the end, for the caller to replace with the real
/// error.
///
/// # Safety
///
/// `data` must point to a live [`ReadStream`] that outlives the call, and
/// `buffer` must be writable for `len` bytes — what the C reader passes back
/// from `wmo_read_any_from_stream_malloc`. The bytes need not be initialised.
pub unsafe extern "C" fn read_stream(
    data: *mut c_void,
    buffer: *mut c_void,
    len: c_long,
) -> c_long {
    /// How far ahead of the reader the buffer is zeroed.
    const PART: usize = 64 * 1024;

    let Ok(wanted) = usize::try_from(len) else {
        return -1;
    };
    // SAFETY: the caller's contract — a live stream. The borrow ends with this
    // call, so the lifetime the pointer is read back at cannot outlive the
    // reader it names.
    let stream = unsafe { &mut *data.cast::<ReadStream<'_>>() };
    let buffer = buffer.cast::<u8>();

    // The library has not initialised the buffer, and `read` may look at what
    // it is given, so a part is zeroed before a slice is made of it. `len`
    // comes from the message's header and can be far more than the reader has,
    // so parts are prepared only as the reader delivers.
    let mut zeroed = 0;
    let mut filled = 0;
    while filled < wanted {
        if filled == zeroed {
            let part = PART.min(wanted - zeroed);
            // SAFETY: `zeroed + part` is at most `wanted`, the size of the buffer.
            unsafe { buffer.add(zeroed).write_bytes(0, part) };
            zeroed += part;
        }
        let room = zeroed - filled;
        // SAFETY: `filled..zeroed` lies in the buffer and is initialised.
        let free = unsafe { std::slice::from_raw_parts_mut(buffer.add(filled), room) };
        match stream.reader.read(free) {
            Ok(0) => break,
            Ok(read) if read <= room => filled += read,
            // A broken reader: nothing says what it did write.
            Ok(read) => {
                stream.failure = Some(std::io::Error::new(
                    ErrorKind::InvalidData,
                    format!("the reader reported {read} bytes for a buffer of {room}"),
                ));
                return -1;
            }
            Err(err) if err.kind() == ErrorKind::Interrupted => {}
            Err(err) => {
                stream.failure = Some(err);
                return -1;
            }
        }
    }
    if filled == 0 && wanted > 0 {
        return -1;
    }
    // `filled` never exceeds `len`, which came from a `c_long`.
    c_long::try_from(filled).unwrap_or(-1)
}

/// Run `write_message` with a `FILE*` backed by memory, then hand the bytes
/// it wrote to `out`.
///
/// For the C entry points that only write to a stream — `codes_dump_content`
/// and `codes_grib_multi_handle_write`.
pub fn with_memstream(
    mut out: impl Write,
    write_message: impl FnOnce(*mut sys::FILE) -> Result<()>,
) -> Result<()> {
    let mut buf: *mut c_char = ptr::null_mut();
    let mut len: libc::size_t = 0;
    // SAFETY: out-pointers to locals that outlive the stream.
    let stream = unsafe { libc::open_memstream(&raw mut buf, &raw mut len) };
    let Some(stream) = NonNull::new(stream) else {
        return Err(Error::last_os_error());
    };

    let written = write_message(stream.as_ptr().cast::<sys::FILE>());
    // SAFETY: `stream` is open; fclose flushes and finalizes `buf`/`len`.
    unsafe { libc::fclose(stream.as_ptr()) };

    let result = written.and_then(|()| {
        if buf.is_null() {
            return Err(Error::last_os_error());
        }
        // SAFETY: after fclose, `buf` points to `len` initialized bytes.
        let bytes = unsafe { std::slice::from_raw_parts(buf.cast::<u8>(), len) };
        Ok(out.write_all(bytes)?)
    });

    // SAFETY: allocated by open_memstream; freed exactly once, after the last
    // read of the buffer above.
    unsafe { libc::free(buf.cast::<c_void>()) };
    result
}

/// A count or size the C API returned, as a `usize`.
///
/// A negative count means the library contradicted its own contract, which is
/// [`Code::InternalError`], not something a caller can act on.
pub fn to_usize<T: TryInto<usize>>(value: T) -> Result<usize> {
    value
        .try_into()
        .map_err(|_| Error::from(Code::InternalError))
}

/// A caller-supplied length or index, as the C `int` the API expects.
pub fn to_c_int(value: usize) -> Result<c_int> {
    c_int::try_from(value).map_err(|_| Error::from(Code::InvalidArgument))
}

/// A caller-supplied length, as the C `long` the API expects.
pub fn to_c_long(value: usize) -> Result<c_long> {
    c_long::try_from(value).map_err(|_| Error::from(Code::InvalidArgument))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn interior_nul_is_rejected_rather_than_truncated() {
        // C would silently see "short" where the caller meant "short\0Name";
        // the error keeps that from reaching the library as a valid lookup.
        let err = cstring("short\0Name").expect_err("interior NUL");
        assert_eq!(err.code(), None);
        assert!(err.to_string().starts_with("eccodes::Nul: "));
    }

    #[test]
    fn missing_file_reports_the_path_it_tried() {
        let err = CFile::open(Path::new("/nonexistent/eccodes-test.grib2"))
            .err()
            .expect("open of a missing file fails");
        assert_eq!(
            err.path(),
            Some(Path::new("/nonexistent/eccodes-test.grib2"))
        );
        assert!(err.io_error().is_some());
    }

    #[test]
    fn memstream_hands_back_what_was_written() {
        let mut out = Vec::new();
        with_memstream(&mut out, |stream| {
            // SAFETY: `stream` is the open memory stream owned by the caller.
            unsafe { libc::fputs(c"hello".as_ptr(), stream.cast()) };
            Ok(())
        })
        .expect("memstream write");
        assert_eq!(out, b"hello");
    }

    #[test]
    fn memstream_frees_its_buffer_when_the_body_fails() {
        let mut out = Vec::new();
        let err = with_memstream(&mut out, |_| Err(Error::from(Code::ReadOnly)))
            .expect_err("body failed");
        assert_eq!(err.code(), Some(Code::ReadOnly));
        assert!(out.is_empty(), "nothing is written when the body fails");
    }

    #[test]
    fn conversions_refuse_out_of_range_values() {
        assert_eq!(to_usize(7_i32).expect("in range"), 7);
        assert_eq!(
            to_usize(-1_i32).expect_err("negative count").code(),
            Some(Code::InternalError)
        );
        assert_eq!(
            to_c_int(usize::MAX).expect_err("too large").code(),
            Some(Code::InvalidArgument)
        );
    }
}
