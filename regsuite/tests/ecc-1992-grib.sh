#!/bin/sh

# DESCRIPTION: ECC-1992: Concept array mapping
# REQUIRES: installed

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1992
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempGrib=$TMPDIR/temp.test.${my_ID}.grib
tempFilt=$TMPDIR/temp.test.${my_ID}.filt
tempDir=$TMPDIR/temp.test.${my_ID}.dir
tempSample=$TMPDIR/temp.test.${my_ID}.tmpl

sample2=$samples_dir/GRIB2.tmpl

# Migration to GRIB2
tvSwitch=`${tools_dir}/grib_get -p tablesVersionMTG2Switch $sample2`
tvSwitch=$((tvSwitch+1))
${tools_dir}/grib_set -s tablesVersion=$tvSwitch $sample2 $tempSample

# Use a temporary directory
rm -rf "$tempDir"
mkdir $tempDir
cd $tempDir

mkdir -p defs/grib2
cat > defs/grib2/paramId.def << EOF
'132228' = {
   localTablesVersion = 1 ;
   discipline = 0 ;
   parameterCategory = 1 ;
   parameterNumber = 193 ;
   typeOfFirstFixedSurface = 1 ;
   typeOfSecondFixedSurface = 255 ;
   typeOfStatisticalProcessing = [102,1] ;
   numberOfTimeRanges = 2 ;
}
'111666' = {
   discipline = 0 ;
   parameterCategory = 0 ;
   parameterNumber = 0 ;
   typeOfStatisticalProcessing = [4,1,3] ;
}
'666666' = {
   discipline = 0 ;
   parameterCategory = 0 ;
   parameterNumber = 0 ;
   typeOfStatisticalProcessing = [3,1,4] ;
}
'555555' = {
   discipline = 0 ;
   parameterCategory = 0 ;
   parameterNumber = 0 ;
   typeOfStatisticalProcessing = 4 ;
}
EOF

# Create the test GRIB2 file
cat > $tempFilt << EOF
    set tablesVersion = 34;
    set productDefinitionTemplateNumber = 8;
    set discipline = 0;
    set parameterCategory = 0;
    set parameterNumber = 0;
    set numberOfTimeRange = 3;
    set typeOfStatisticalProcessing={3,1,4};
    write;
EOF
${tools_dir}/grib_filter -o $tempGrib $tempFilt $tempSample

export ECCODES_DEFINITION_PATH=$PWD/defs
grib_check_key_equals $tempGrib paramId 666666

${tools_dir}/grib_set -s paramId=132228 $tempSample $tempGrib
grib_check_key_equals $tempGrib paramId 132228
grib_check_key_equals $tempGrib numberOfTimeRanges 2
grib_check_key_equals $tempGrib productDefinitionTemplateNumber 8

# Set the PDT before setting paramId
${tools_dir}/grib_set -s productDefinitionTemplateNumber=8,paramId=132228 $tempSample $tempGrib
grib_check_key_equals $tempGrib paramId 132228
grib_check_key_equals $tempGrib numberOfTimeRanges 2

${tools_dir}/grib_set -s productDefinitionTemplateNumber=1,paramId=132228 $tempSample $tempGrib
grib_check_key_equals $tempGrib paramId 132228
grib_check_key_equals $tempGrib numberOfTimeRanges 2
grib_check_key_equals $tempGrib productDefinitionTemplateNumber 11


# Clean up
cd
rm -rf "$tempDir"
rm -f $tempGrib $tempFilt $tempSample
