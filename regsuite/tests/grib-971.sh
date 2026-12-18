#!/bin/sh

# DESCRIPTION: GRIB-971: grib_compare: Cannot specify real number for the '-T' switch argument

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB-971
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

file1=$my_data/prod.mdww
file2=$my_data/test.mdww

# Differences:
#  max absolute diff. = 0.0078127161
#  max packing error  = 0.00390625
#  ratio = 2.0000553216
#

# This should fail. packingError * 1.99 < diff
# --------------------------------------------------------
set +e
${tools_dir}/grib_compare -P -T1.99 -c data:n $file1 $file2 >/dev/null
status=$?
set -e
[ $status -eq 1 ]

# This should pass. packingError * 2.01 > diff
# --------------------------------------------------------
${tools_dir}/grib_compare -P -T2.01 -c data:n $file1 $file2>/dev/null


rm -f $temp
