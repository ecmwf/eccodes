# ecCodes regression test suite

Extended regression tests for ecCodes. They need external test data and
some extra tools, so they are not part of the default `ctest` run.

## Running

The suite is part of the build when ecCodes is configured with `-DENABLE_INTERNAL_TESTS=ON`
(default: off; it needs `ENABLE_BUILD_TOOLS`, `ENABLE_PRODUCT_GRIB` and `ENABLE_PRODUCT_BUFR`).

```sh
cmake -DENABLE_INTERNAL_TESTS=ON ... && cmake --build /path/to/build
export ECCODES_REGSUITE_ROOT=/path/to/regression   # must contain DATA and REF
cd /path/to/build
ctest -L regsuite -j 32                    # the regression tests (without the performance tests)
ctest -L regsuite -R ecc-1008              # selected tests
ctest -L performance                       # the performance tests
ctest -L 'regsuite|performance' -j 32      # both
```

The tests are registered only when the CTest label filter (`-L`/`--label-regex`)
selects `regsuite` or `performance`. A plain `ctest` neither runs nor lists them.
CTest reads the label filter from `/proc/self/cmdline`. On systems without `/proc`,
set `ECCODES_REGSUITE=1` to register the tests.

If `ECCODES_REGSUITE_ROOT` is not set, or it has no `DATA` or `REF` directory,
none of the regression tests is run. Only the test `eccodes_regsuite_data` is
registered, and CTest reports it as skipped with the reason.

The tests run against the build tree: the tools in `<build>/bin`, the library
in `<build>/lib`, and the definitions and samples in `<build>/share/eccodes`.

Labels:

* `regsuite`: the regression tests
* `performance`: the performance tests (`tests/PERFORMANCE-*.sh`). They run with
  `RUN_SERIAL`, because their time limits only hold on a machine that is otherwise idle.

Environment variables:

| Variable                         | Meaning                                                           |
|----------------------------------|-------------------------------------------------------------------|
| `ECCODES_REGSUITE_ROOT`          | Test data root with `DATA` and `REF` (required)                   |
| `ECCODES_REGSUITE_PYTHON`        | Python interpreter with the `eccodes` module (default: Python found by CMake) |
| `ECCODES_REGSUITE_DEBUG=1`       | Trace the test scripts (`set -x`)                                 |
| `ECCODES_REGSUITE_RUN_DISABLED=1`| Also run the tests marked `# DISABLED:`                           |
| `ECCODES_TEST_WITH_VALGRIND=1`   | Run the ecCodes tools under valgrind                              |
| `ECCODES_REGSUITE=1`             | Register the tests even without a matching `-L` filter            |

## Skipped tests

A test is reported as skipped (exit code 77, `SKIP_RETURN_CODE`) when a tool or
an ecCodes feature that it needs is missing. The reason is in the test output,
for example `ctest -L regsuite -R grib_netcdf-cmp -V`, or in
`Testing/Temporary/LastTest.log`:

    SKIPPED: grib_netcdf-cmp.sh: required tool 'nccmp' not found in PATH

The requirements of a test are declared in its script:

```sh
# REQUIRES: python netcdf nccmp
```

| Requirement | Checked by `regsuite_run.sh`                                              |
|-------------|---------------------------------------------------------------------------|
| `python`    | `$ECCODES_REGSUITE_PYTHON` imports `eccodes` and loads the library of this build tree |
| `netcdf`    | ecCodes was built with `ENABLE_NETCDF` (`grib_to_netcdf`)                  |
| `jpeg`, `png`, `aec`, `fortran`, `threads` | the matching ecCodes build option is enabled |
| `valgrind`  | `valgrind` exists and works (on Arch Linux it needs `DEBUGINFOD_URLS` for the glibc debug info) |
| `installed` | the compiled-in definitions path exists, i.e. ecCodes was installed (`cmake --install`) |
| `network`   | `wget` exists and `https://sites.ecmwf.int` can be reached                |
| any other   | an executable of that name is in `PATH` (e.g. `cdo`, `numdiff`, `nccmp`, `ncdump`, `valgrind`, `mars`, `bc`) |

A test script can also skip itself with `regsuite_skip "reason"`.
A test with the line `# DISABLED: <reason>` is always skipped.

## Adding a test

Add an executable script `tests/<name>.sh`. Each script is one CTest test,
named `eccodes_regsuite_<name>`. Use `regsuite/create_regression_test.sh` to
generate a template. The script sources `./include`, which provides:

* `tools_dir`, `samples_dir`, `defs_dir`: tools, samples and definitions of the build
* `data_dir`, `ref_dir`: `$ECCODES_REGSUITE_ROOT/DATA` and `$ECCODES_REGSUITE_ROOT/REF`
* `TMPDIR`: a scratch directory for this test (`<build>/regsuite/scratch/<name>`),
  which is removed if the test passes
* `PYTHON_EXEC`, `CC`, `ECCODES_CFLAGS`, `ECCODES_LIBS`, `FC`, `ECCODES_FFLAGS`, `ECCODES_FLIBS`
* `regsuite_bin_dir`: the programs that are built with ecCodes (see `regsuite/CMakeLists.txt`)
* helper functions such as `grib_check_key_equals` and `regsuite_skip`

### Long tests: split into parts

A long test can be split into parts that CTest runs in parallel. The test
`tests/<name>/` is a directory with:

* `<name>.inc`: the test body. Its main loop runs only over the items of the
  current part, `for pid in $(regsuite_part $all_params); do`, or a function
  skips the other items with `regsuite_next || return 0`.
* `part01.sh` ... `partNN.sh`: one CTest test each, `eccodes_regsuite_<name>_partNN`.
  They set `REGSUITE_PART` and `REGSUITE_PARTS` and source the body:

```sh
#!/bin/sh

# DESCRIPTION: ... (part 3 of 16)
# REQUIRES: ...

REGSUITE_PART=3
REGSUITE_PARTS=16
. ./<name>/<name>.inc
```

The `DESCRIPTION`, `REQUIRES` and `DISABLED` lines must be in the part scripts.
Run all parts of a test with `ctest -L regsuite -R <name>_part`.

Tests that need the ecCodes test data tarball call `regsuite_test_data_tarball`.
It downloads and unpacks the tarball once into `<build>/regsuite/cache`
(shared by all tests, protected by `flock`) and links it as `./data`.

New test data goes into `$ECCODES_REGSUITE_ROOT/DATA/<TEST-ID>`, and reference
files into `$ECCODES_REGSUITE_ROOT/REF/<TEST-ID>`.

## Usage of ecCodes by the ECMWF applications

The tests `tests/apps/<app>.sh` (CTest: `eccodes_regsuite_apps_<app>`) replicate how the
applications of https://github.com/ecmwf use ecCodes, to detect changes that break backwards
compatibility. `<app>` is the name of the repository, lower-cased, with `-` replaced by `_`.
Each test may run the programs of `tests/apps/<app>.cc` (the usage of the C API, also for the
Python applications, whose bindings call the C API) and `tests/apps/<app>.f90` (the Fortran
API), and runs the tools as the application does. The programs are built with ecCodes, into
`<build>/regsuite/bin` (`apps_<app>`, `apps_<app>_f90`). The header of every file names the replicated
call sites of the application.

```sh
ctest -L regsuite -R regsuite_apps_ -j 32
```

The tests use the ecCodes test data tarball (`regsuite_test_data_tarball`), the samples and
only the public API: `tests/apps/apps_test.h` has the checks of the programs, and
`tests/apps/apps.inc` the setup and the functions `apps_run_cc` and `apps_run_f90`.
Optional codecs are tested only when they are enabled (`ECCODES_APPS_HAVE_AEC` and
`HAVE_AEC` etc.); the Fortran programs are only run with the Fortran interface.

### Data of the applications and bit-identity

The tests `tests/apps_reference/part*.sh` and `edges.sh` (`ctest -L regsuite -R apps_reference`)
compare the behaviour of ecCodes with references. A difference in a single bit of a decoded value
or of an encoded message fails them.

* `part*.sh` run the program of `apps_capture.cc` on the GRIB and BUFR files of the applications in
  `$ECCODES_REGSUITE_ROOT/DATA/APPS/<repository>/<path>` (their provenance is in
  `DATA/APPS/SOURCES.tsv`) and compare the output with `REF/APPS/<repository>/<path>.txt`. For
  every message (the first 500 of a file) the output has the keys the applications read with
  their native types, hashes of the decoded values (as doubles and as floats) and coordinates,
  hashes of the messages ecCodes encodes from it (a clone, the values packed again, also with 12
  bits per value, the other edition, CCSDS and back), and the behaviour on the truncated message.
* `edges.sh` runs the program of `apps_edges.cc`, which encodes computed fields (constant, missing values, large
  and tiny ranges, ...) with every packing type and several bits per value, and compares with
  `REF/APPS_EDGES/apps_edges.txt`. The last column is the largest difference between the decoded
  values and the field.

The references were written with a Release build (GCC, x86_64, AEC and JPEG enabled). Debug
builds and Clang give the same output. A build with FMA instructions (`-march=x86-64-v3`) gives
the same decoded values and the same encoded grid-point fields, but other last bits of the
coordinates (Gaussian latitudes, projections), of the distances of the nearest points and of
spectral fields packed again: `part*.sh` fail for such a build, and are skipped on other
architectures than x86_64.
After an intended change of the behaviour, write the references again and review their diff:

```sh
ECCODES_REGSUITE_APPS_UPDATE=1 ctest -L regsuite -R apps_reference -j 9
git -C $ECCODES_REGSUITE_ROOT diff --stat
```
