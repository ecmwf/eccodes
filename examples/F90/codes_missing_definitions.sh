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

# A missing definition file is not the end of the file: the status of the read
# is CODES_NO_DEFINITIONS (-38), not CODES_END_OF_FILE

label="f_codes_missing_definitions"
tempDir=temp.$label.dir
tempOut=temp.$label.out
tempIndex=temp.$label.idx

sample=$ECCODES_SAMPLES_PATH/GRIB2.tmpl

rm -rf $tempDir
mkdir -p $tempDir

# With complete definitions
${examples_dir}/f_codes_missing_definitions $sample > $tempOut
[ "`tr -d '\r' < $tempOut`" = "messages 1" ]

# A copy of boot.def which also includes a file that does not exist, found before the standard one
cp ${proj_dir}/definitions/boot.def $tempDir/boot.def
echo 'include "missing_definitions_test.def"' >> $tempDir/boot.def
export ECCODES_EXTRA_DEFINITION_PATH=$tempDir

${examples_dir}/f_codes_missing_definitions $sample > $tempOut 2>/dev/null
[ "`tr -d '\r' < $tempOut`" = "status -38
messages 0" ]

# The same for the messages of an index, which was made with complete definitions:
# the status is not CODES_END_OF_INDEX
unset ECCODES_EXTRA_DEFINITION_PATH
${tools_dir}/grib_index_build -k edition -o $tempIndex $sample > /dev/null
${examples_dir}/f_codes_missing_definitions index $tempIndex > $tempOut
[ "`tr -d '\r' < $tempOut`" = "messages 1" ]

export ECCODES_EXTRA_DEFINITION_PATH=$tempDir
${examples_dir}/f_codes_missing_definitions index $tempIndex > $tempOut 2>/dev/null
[ "`tr -d '\r' < $tempOut`" = "status -38
messages 0" ]

unset ECCODES_EXTRA_DEFINITION_PATH

rm -rf $tempDir
rm -f $tempOut $tempIndex
