#!/bin/sh
# DESCRIPTION: tests for grib_index_build

# Always source the include script
. ./include


# Point to where the data is to be found and the reference files
this_test=GribIndexBuild
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl
tempIndex=$TMPDIR/temp.$this_test.index
tempText=$TMPDIR/temp.$this_test.txt

$tools_dir/grib_index_build -N -o $tempIndex $sample1 >& /dev/null

# $tools_dir/grib_dump $tempIndex


# Directory traversal and error handling
# ---------------------------------------
tempDir=$TMPDIR/temp.$this_test.dir
rm -rf $tempDir
mkdir -p $tempDir
mkdir -p $tempDir/subdir
cp $sample1 $tempDir/subdir
${tools_dir}/grib_index_build -N -o $tempIndex $tempDir > /dev/null
rm -f $tempIndex

chmod 0 $tempDir/subdir
set +e
${tools_dir}/grib_index_build -N -o $tempIndex $tempDir > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "ECCODES ERROR.*opendir.*subdir (Permission denied)" $tempText

chmod 777 $tempDir/subdir
rm -rf $tempDir

# Clean up
rm -f $tempIndex  $tempText
