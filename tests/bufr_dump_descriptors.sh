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

# Define a common label for all the tmp files
label="bufr_dump_descriptors_test"

# Create log file
fLog=${label}".log"
rm -f $fLog
touch $fLog

if [ $HAVE_MEMFS -eq 1 ]; then
    unset ECCODES_DEFINITION_PATH
    unset ECCODES_SAMPLES_PATH
fi

#==============================================
# Test downloaded data files
#==============================================
bufr_files=`cat ${data_dir}/bufr/bufr_data_files.txt`

for file in ${bufr_files}; do
  ${tools_dir}/bufr_dump -d ${data_dir}/bufr/$file >/dev/null
done

#==============================================
# Descriptors which expand to nothing
#==============================================
# Operator 207000 (cancel 207YYY) leaves the list of expanded descriptors empty
tempBufr=temp.$label.bufr
tempFilt=temp.$label.filt
${tools_dir}/bufr_set -s unexpandedDescriptors=207000 $samp_dir/BUFR4.tmpl $tempBufr
${tools_dir}/bufr_dump -d $tempBufr >/dev/null
echo 'print "[expandedAbbreviations] [expandedNames] [expandedUnits] [expandedOriginalWidths]";' > $tempFilt
${tools_dir}/codes_bufr_filter $tempFilt $tempBufr >/dev/null
rm -f $tempBufr $tempFilt

#==============================================
# The element table is loaded once, also for
# messages without local tables
#==============================================
tempBufr=temp.$label.bufr
input=${data_dir}/bufr/PraticaTemp.bufr
cat $input $input $input > $tempBufr
ECCODES_DEBUG=1 ${tools_dir}/bufr_dump -d $tempBufr > $fLog 2>&1
count=`grep -c "Loading code table from .*element.table" $fLog`
[ $count -eq 1 ]
rm -f $tempBufr

rm -f $fLog
