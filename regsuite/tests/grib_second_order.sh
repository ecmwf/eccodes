#!/bin/sh

# DESCRIPTION: Second order packing
# Related issues:  ECC-441, ECC-261

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=second_order
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$this_test
temp_stats1=$TMPDIR/temp.stats1.$this_test
temp_stats2=$TMPDIR/temp.stats2.$this_test

input=$my_data/simple.rgg.10u.grib1
$tools_dir/grib_set -r -s packingType=grid_second_order $input $temp

nums=`$tools_dir/grib_get -p numberOfDataPoints,numberOfCodedValues,numberOfMissing $temp`
[ "$nums" = "2140702 2140702 0" ]

# Check statistics before and after
$tools_dir/grib_get -F%.2f -p max,min,avg,sd $input > $temp_stats1
$tools_dir/grib_get -F%.2f -p max,min,avg,sd $temp  > $temp_stats2
diff $temp_stats1 $temp_stats2

# Test conversion from simple to 2nd order on big file
input=$my_data/CLD01271200012900001.grib
if [ -f "$input" ]; then
    $tools_dir/grib_set -r -s packingType=grid_second_order $input $temp
    # Count how many messages stayed as grid_simple
    c=`$tools_dir/grib_get -w packingType=grid_simple -p packingType $temp | wc -l`
    [ $c -eq 333 ]
    
    # Count how many messages got converted
    c=`$tools_dir/grib_get -w packingType=grid_second_order -p packingType $temp|wc -l`
    [ $c -eq 777 ]
fi

# GRIB2 second order. Test repack (grib_copy -r unpacks and packs)
input=$my_data/wind_model.grib2
$tools_dir/grib_copy -r $input $temp
$tools_dir/grib_compare $input $temp

rm -f $temp $temp_stats1 $temp_stats2
