#!/bin/sh

# DESCRIPTION: GRIB-972: grib_compare: Using -P and -R switches together (JPEG packing)

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB-972
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

# --------------------------------------
# JPEG GRIB2 files
# Lossless so no packingError key
#---------------------------------------
f1=$my_data/oper.grib2
f2=$my_data/test.grib2

# Plain compare. Expected to fail
# --------------------------------------
set +e
${tools_dir}/grib_compare $f1 $f2>/dev/null
status=$?
set -e
[ $status -eq 1 ]

# Compare with -P. Expected to fail
# --------------------------------------
set +e
${tools_dir}/grib_compare -c codedValues -P $f1 $f2>/dev/null
status=$?
set -e
[ $status -eq 1 ]

# Compare with relative tolerance. Passes
# ---------------------------------------
${tools_dir}/grib_compare -c codedValues -R codedValues=5e-5 $f1 $f2>/dev/null

# Compare with relative tolerance and -P
# ---------------------------------------
${tools_dir}/grib_compare -c codedValues -P -R codedValues=5e-5 $f1 $f2>/dev/null

# --------------------------------------
# Simple packed GRIB1 files
# Have packingError
#---------------------------------------
f1=$my_data/dwi.test.grib1
f2=$my_data/dwi.oper.grib1
NAMESPACES="data:n,time:n,geography:n,parameter:n,vertical:n"

# Expected to fail. Doing REL compare. REL diff =0.886297
set +e
${tools_dir}/grib_compare -c $NAMESPACES -R packedValues=0.009 $f1 $f2>/dev/null
status=$?
set -e
[ $status -eq 1 ]

# Expected to fail. Doing ABS compare. ABS diff=7.8125e-03
set +e
${tools_dir}/grib_compare -c $NAMESPACES -R packedValues=0.009 -P $f1 $f2>/dev/null
status=$?
set -e
[ $status -eq 1 ]

# Should work. Doing ABS compare. Twice packing error is good enough
${tools_dir}/grib_compare -c $NAMESPACES -R packedValues=0.009 -P -T2 $f1 $f2


rm -f $temp
