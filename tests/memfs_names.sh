#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

. ./include.ctest.sh

# The names which memfs.py gives to the files inside the library start at the
# input directory, wherever the checkout is: also below a directory which has
# the name of an input directory.
# Argument: the Python interpreter

label="memfs_names_test"
python=$1
work=temp.$label.dir
rm -rf $work

for parent in samples definitions; do
    root=$work/$parent/checkout
    mkdir -p $root/definitions/grib2 $root/samples
    echo "# test" >$root/definitions/boot.def
    echo "# test" >$root/definitions/grib2/test.def
    echo "test" >$root/samples/GRIB2.tmpl

    "$python" "$proj_dir/memfs.py" --count 1 --output $root/memfs_gen $root/definitions $root/samples

    cat >$root/names.good <<EOF
/MEMFS/definitions/boot.def
/MEMFS/definitions/grib2/test.def
/MEMFS/samples/GRIB2.tmpl
EOF
    sed -n 's|^{"\(/MEMFS/[^"]*\)".*|\1|p' $root/memfs_gen_final.c >$root/names
    diff $root/names.good $root/names
done

rm -rf $work
