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

# ---------------------------------------------------------------------------
# With a missing definition file, a loop which reads the messages of a file
# and only ends at the end of the file does end: every read gives the error
# GRIB_NO_DEFINITIONS (-38), and the file advances by one message.
# ---------------------------------------------------------------------------

label="codes_missing_definitions_read_loop_test"
tempDir=temp.$label.dir
tempOut=temp.$label.out
tempErr=temp.$label.err
tempGrib=temp.$label.grib

PROG="${test_dir}/codes_missing_definitions_read_loop"
sample=$ECCODES_SAMPLES_PATH/GRIB2.tmpl

rm -rf $tempDir
mkdir -p $tempDir
cat $sample $sample $sample > $tempGrib

# With complete definitions
$EXEC $PROG $tempGrib > $tempOut
[ "`tr -d '\r' < $tempOut`" = "handle
handle
handle
end" ]

# A copy of boot.def which also includes a file that does not exist, found before the standard one
cp ${proj_dir}/definitions/boot.def $tempDir/boot.def
echo 'include "missing_definitions_test.def"' >> $tempDir/boot.def
export ECCODES_EXTRA_DEFINITION_PATH=$tempDir

$EXEC $PROG $tempGrib > $tempOut 2>$tempErr
[ "`tr -d '\r' < $tempOut`" = "error -38
error -38
error -38
end" ]

# The missing file is logged where it is found, not again for each message
cat $tempErr
grep -q "missing_definitions_test.def" $tempErr
[ `grep -c "Cannot create handle" $tempErr` -le 1 ]

unset ECCODES_EXTRA_DEFINITION_PATH

# Clean up
rm -rf $tempDir
rm -f $tempOut $tempErr $tempGrib
