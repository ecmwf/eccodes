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
#   apps_run_cc <app>   the usage of the C API (C/C++ applications, and the Python applications,
#                       whose bindings call the C API): apps/<app>.cc
#   apps_run_f90 <app>  the usage of the Fortran API: apps/<app>.f90
# and the usage of the tools in the script itself. The programs are built with ecCodes
# (regsuite/CMakeLists.txt), get the directory of the ecCodes test data as first argument and
# use only the public API (checks in apps/apps_test.h).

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

# Run a program in a directory of its own: apps_run <program> [args]
apps_run()
{
    _program=$1
    shift
    mkdir -p "$apps_work_dir/$_program.run"
    (cd "$apps_work_dir/$_program.run" && "$regsuite_bin_dir/$_program" "$data_dir" "$@")
}

# The program of apps/<app>.cc: apps_run_cc <app> [args]
apps_run_cc()
{
    _app=$1
    shift
    apps_run apps_$_app "$@"
}

# The program of apps/<app>.f90: apps_run_f90 <app> [args]
apps_run_f90()
{
    _app=$1
    shift
    if [ $HAVE_FORTRAN -eq 0 ]; then
        echo "apps_run_f90 $_app: no Fortran interface in this build, not run"
        return 0
    fi
    apps_run apps_${_app}_f90 "$@"
}
