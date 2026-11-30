#!/bin/sh

# DESCRIPTION: GRIB edition 2: changing the stepType should change PDTNs correctly

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=StepTypeSwitch
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp1=$TMPDIR/temp1.steptype.grib2
temp2=$TMPDIR/temp2.steptype.grib2
sample=$samples_dir/GRIB2.tmpl                     # PDTN=0  and stepType=instant
datamax=${my_data}/reduced_gaussian_sub_area.grib2 # PDTN=11 and stepType=max

do_switch()
{
   pdtn1=$1
   pdtn2=$2
   stepType1=$3
   stepType2=$4
   input=$5
   
   # Change the input GRIB to have the given PDTN. Then check its stepType is as expected
   $tools_dir/grib_set -s productDefinitionTemplateNumber=$pdtn1 $input $temp1 2>/dev/null
   result=`$tools_dir/grib_get -p stepType $temp1`
   [ "$result" = "$stepType1" ]
   
   # Change stepType
   $tools_dir/grib_set -s stepType=$stepType2 $temp1 $temp2 2>/dev/null
   
   # Now PDTN should have changed too
   result=`$tools_dir/grib_get -p productDefinitionTemplateNumber $temp2`
   [ "$result" = "$pdtn2" ]
}

# Test changing the stepType from instant to interval
# e.g. PDTN=0         causes stepType to be instant
#      stepType=accum causes PDTN to be 8
do_switch 0  8   instant  accum     $sample
do_switch 5  9   instant  accum     $sample
do_switch 6  10  instant  accum     $sample
do_switch 1  11  instant  accum     $sample
do_switch 2  12  instant  accum     $sample
do_switch 3  13  instant  accum     $sample
do_switch 4  14  instant  accum     $sample
do_switch 41 43  instant  accum     $sample
do_switch 40 42  instant  max       $sample
do_switch 45 85  instant  avg       $sample
# do_switch 48 46  instant  min       $sample # this was wrong
do_switch 57 67  instant  accum     $sample
do_switch 70 72  instant  accum     $sample
do_switch 71 73  instant  accum     $sample

# Test changing the stepType from interval to instant
do_switch 8  0   max      instant   $datamax
do_switch 9  5   max      instant   $datamax
do_switch 10 6   max      instant   $datamax
do_switch 11 1   max      instant   $datamax
do_switch 12 2   max      instant   $datamax
do_switch 13 3   max      instant   $datamax
do_switch 14 4   max      instant   $datamax
do_switch 43 41  max      instant   $datamax
do_switch 42 40  max      instant   $datamax
do_switch 47 45  max      instant   $datamax
do_switch 46 50  max      instant   $datamax

# Test keys: is_chemical,is_chemical_distfn,is_aerosol,is_aerosol_optical
# -------------------------------------------------------------------------
# Pure Chemicals
pdts="40 41 42 43"
for pdtn in $pdts; do
    $tools_dir/grib_set -s productDefinitionTemplateNumber=$pdtn $sample $temp1
    grib_check_key_equals $temp1 is_chemical,is_chemical_distfn,is_aerosol,is_aerosol_optical "1 0 0 0"
done

# Chemicals with distrib funcs
pdts="57 58 67 68"
for pdtn in $pdts; do
    $tools_dir/grib_set -s productDefinitionTemplateNumber=$pdtn $sample $temp1
    grib_check_key_equals $temp1 is_chemical,is_chemical_distfn,is_aerosol,is_aerosol_optical "0 1 0 0"
done

# Pure Aerosols
pdts="45 46 47"
for pdtn in $pdts; do
    $tools_dir/grib_set -s productDefinitionTemplateNumber=$pdtn $sample $temp1
    grib_check_key_equals $temp1 is_chemical,is_chemical_distfn,is_aerosol,is_aerosol_optical "0 0 1 0"
done

# Both Aerosol and Aerosol Optical!!
$tools_dir/grib_set -s productDefinitionTemplateNumber=48 $sample $temp1
grib_check_key_equals $temp1 is_chemical,is_chemical_distfn,is_aerosol,is_aerosol_optical "0 0 1 1"



rm -f $temp1 $temp2
