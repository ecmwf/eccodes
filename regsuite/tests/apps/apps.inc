# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# Sourced by the tests apps/<app>.sh after ./include.
#
# The tests replicate how the ECMWF applications (repositories of https://github.com/ecmwf) use
# ecCodes, to detect changes that break backwards compatibility. Each application <app> has a
# test script apps/<app>.sh, which may run
#   apps/<app>.cc   the usage of the C API (C/C++ applications, and the Python applications, whose
#                   bindings call the C API), compiled and run by apps_run_cc
#   apps/<app>.f90  the usage of the Fortran API, compiled and run by apps_run_f90
# and the usage of the tools in the script itself. The programs get the directory of the ecCodes
# test data as first argument and use only the public API (checks in apps/apps_test.h).

apps_src_dir=$test_dir/apps

# Run in the scratch directory of the test, with the ecCodes test data as ./data
apps_work_dir=$TMPDIR/work
rm -rf "$apps_work_dir"
mkdir -p "$apps_work_dir"
cd "$apps_work_dir"
regsuite_test_data_tarball

# The names used by the test scripts
data_dir=$apps_work_dir/data
samp_dir=$samples_dir
def_dir=$defs_dir

# Compile apps/<app>.cc and run it in a directory of its own: apps_run_cc <app> [args]
apps_run_cc()
{
    _app=$1
    shift
    mkdir -p "$apps_work_dir/$_app.cc.run"
    $CXX -std=c++17 $ECCODES_CFLAGS -I"$apps_src_dir" \
        -DECCODES_APPS_HAVE_AEC=$HAVE_AEC -DECCODES_APPS_HAVE_JPEG=$HAVE_JPEG -DECCODES_APPS_HAVE_PNG=$HAVE_PNG \
        ${ASAN_COMPILE_FLAGS:-} "$apps_src_dir/$_app.cc" $ECCODES_LIBS -o "$apps_work_dir/$_app.cc.exe"
    (cd "$apps_work_dir/$_app.cc.run" && "$apps_work_dir/$_app.cc.exe" "$data_dir" "$@")
}

# Compile apps/<app>.f90 and run it in a directory of its own: apps_run_f90 <app> [args]
apps_run_f90()
{
    _app=$1
    shift
    if [ $HAVE_FORTRAN -eq 0 ]; then
        echo "apps_run_f90 $_app: no Fortran interface in this build, not run"
        return 0
    fi
    mkdir -p "$apps_work_dir/$_app.f90.run"
    _flags=""
    if $FC --version 2>/dev/null | grep -q GNU; then
        _flags="-ffree-line-length-none"
    fi
    $FC $ECCODES_FFLAGS $_flags "$apps_src_dir/$_app.f90" $ECCODES_FLIBS -o "$apps_work_dir/$_app.f90.exe"
    (cd "$apps_work_dir/$_app.f90.run" && "$apps_work_dir/$_app.f90.exe" "$data_dir" "$@")
}
