#!/bin/sh

# DESCRIPTION: Local tables for DWD

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=DWD
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl
temp1=$TMPDIR/temp.DWD.grib1

#################################
# Check DWD's GRIB1 code table 5
#
#################################
test_TRI()
{
   # Test timeRangeIndicator with DWD grib1 file
   tri=$1
   expected_stepType=$2
   ${tools_dir}/grib_set -s centre=edzw,timeRangeIndicator=$tri $sample1 $temp1
   ${tools_dir}/grib_ls        $temp1  >/dev/null
   ${tools_dir}/grib_ls -ntime $temp1  >/dev/null
   grib_check_key_equals $temp1 stepType $expected_stepType
}

test_TRI 11 instant
test_TRI 13 instant
test_TRI 14 instant


#################################
# This group of tests disabled. DWD do not use GRIB1 anymore
# Also see issue GRIB-856
#################################

# Check a WMO code which has a DWD abbrev
# ${tools_dir}/grib_set -s centre=edzw,indicatorOfTypeOfLevel=1 $sample1 $temp1
# res=`${tools_dir}/grib_get -p indicatorOfTypeOfLevel $temp1`
# [ "$res" = "G" ]

# Check code not in WMO but only in DWD table
# ${tools_dir}/grib_set -s centre=edzw,indicatorOfTypeOfLevel=222 $sample1 $temp1
# res=`${tools_dir}/grib_get -p indicatorOfTypeOfLevel $temp1`
# [ "$res" = "SYN" ]


rm -f $temp1

