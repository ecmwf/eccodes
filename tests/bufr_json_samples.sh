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


# Test sample BUFR files
# -------------------------
for file in $ECCODES_SAMPLES_PATH/BUFR*.tmpl; do
  ${tools_dir}/bufr_dump     $file >/dev/null
  ${tools_dir}/bufr_dump -ja $file >/dev/null
  ${tools_dir}/bufr_dump -jf $file >/dev/null
done

# A message without subsets has no data keys to dump in 'flat' mode
# -----------------------------------------------------------------
tempBufr=temp.bufr_json_samples_test.bufr
${tools_dir}/bufr_set -s numberOfSubsets=0 $ECCODES_SAMPLES_PATH/BUFR4.tmpl $tempBufr
${tools_dir}/bufr_dump -jf $tempBufr >/dev/null
rm -f $tempBufr
