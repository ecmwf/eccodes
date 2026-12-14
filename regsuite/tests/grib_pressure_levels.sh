#!/bin/sh
# DESCRIPTION: pressure levels, units etc
# Also see GRIB-74

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_data=${data_dir}/PressureLevels
my_ref=${ref_dir}/PressureLevels
this_test=pressure_levels

gribfile=${my_data}/cloud.grib2
temp1=$TMPDIR/temp.$this_test.1
temp2=$TMPDIR/temp.$this_test.2
sample=$samples_dir/GRIB2.tmpl

# Change type1 and then type2
list1="1 10 20 100 101 109 255"
list2="1 8 10 20 100 101 109 112 255"
for t1 in $list1; do
   for t2 in $list2; do
      ${tools_dir}/grib_set -s typeOfFirstFixedSurface=$t1  $sample $temp1
      ${tools_dir}/grib_set -s typeOfSecondFixedSurface=$t2 $temp1  $temp2
      r=`${tools_dir}/grib_get -p typeOfFirstFixedSurface:l,typeOfSecondFixedSurface:l $temp2`
      [ "$r" = "$t1 $t2" ]
   done
done


KEYS="typeOfFirstFixedSurface=100,scaledValueOfFirstFixedSurface=6,scaleFactorOfFirstFixedSurface=-1"
${tools_dir}/grib_set -s $KEYS $sample $temp1
res=`${tools_dir}/grib_ls -jm $temp1 | grep '^  *"' | sort`
[ "$res" = '    "date": 20070323,
    "levelist": 0.6,
    "levtype": "pl",
    "param": 130
    "step": 0,
    "time": 1200,' ]

res=`${tools_dir}/grib_get -p level,pressureUnits $temp1`
[ "$res" = "60 Pa" ]

KEYS="pressureUnits,bottomLevel,topLevel,typeOfFirstFixedSurface,typeOfSecondFixedSurface,shortName"
${tools_dir}/grib_get -p $KEYS $gribfile >$temp1
diff $temp1 $my_ref/cloud.grib2.gribget.out > /dev/null

##########################
rm -f $temp1 $temp2
