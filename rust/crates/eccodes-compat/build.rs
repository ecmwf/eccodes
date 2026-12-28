fn main() {
    // Rpaths for this crate's own test binaries; apps have their own build.rs.
    bindman_utils::emit_rpaths();

    // Where the libraries are, for the build script of a program that depends
    // only on this crate, as eccodes does.
    for key in ["root", "aec_root", "openjpeg_root", "eckit_root"] {
        let dep = format!("DEP_ECCODES_SYS_{}", key.to_ascii_uppercase());
        if let Ok(value) = std::env::var(dep) {
            println!("cargo:{key}={value}");
        }
    }
}
