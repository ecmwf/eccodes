#!/bin/sh

# DESCRIPTION: GRIB-534: clean way of removing vertical coordinates

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=534
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempGribA=$TMPDIR/tempA.$my_ID.grib2
tempGribB=$TMPDIR/tempB.$my_ID.grib2
tempGribC=$TMPDIR/tempC.$my_ID.grib2

sample1=$samples_dir/regular_gg_ml_grib1.tmpl
sample2=$samples_dir/regular_gg_ml_grib2.tmpl

# Check our samples have pv array (NV>0)
grib_check_key_equals $sample1 PVPresent,NV "1 184"
grib_check_key_equals $sample2 PVPresent,NV "1 184"

remove_pv()
{
    edition=$1
    sample=$sample1
    if [ "$edition" = "grib2" ]; then
        sample=$sample2
    fi

    # Remove the pv array using different methods which
    # should all be identical
    ${tools_dir}/grib_set -s NV=0,PVPresent=0 $sample $tempGribA
    ${tools_dir}/grib_set -s PVPresent=0,NV=0 $sample $tempGribB
    ${tools_dir}/grib_set -s deletePV=1       $sample $tempGribC

    cmp $tempGribA $tempGribC
    cmp $tempGribB $tempGribC

    # Setting deletePV to 0 should have no effect
    ${tools_dir}/grib_set -s deletePV=0       $sample $tempGribC
    cmp $sample $tempGribC
}


remove_pv grib2
remove_pv grib1


rm -f $tempGribA $tempGribB $tempGribC
