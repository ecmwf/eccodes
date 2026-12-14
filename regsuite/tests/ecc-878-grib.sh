#!/bin/sh

# DESCRIPTION: ECC-878: Add wave parameters for cy46r1

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-878
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl
KEYS="shortName,name,units"

test_g1()
{
   paramID=$1
   expected=$2

   $tools_dir/grib_set -s paramId=$paramID $sample1 $temp
   res=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$res" = "$expected" ]
}
test_g2()
{
   paramID=$1
   expected=$2

   $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
   res=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$res" = "$expected" ]
}
test_g12()
{
    paramID=$1
    expected=$2
    test_g1 $paramID "$expected"
    test_g2 $paramID "$expected"
}
# --------------------------------------
#        pid     shortName name units
test_g1  140098 'weta Wave induced mean sea level correction m'
test_g1  140099 'wraf Ratio of wave angular and frequency width Numeric'
test_g1  140100 'wnslc Number of events in freak waves statistics Numeric'

test_g1  140101 'utaua U-component of atmospheric surface momentum flux N m**-2'
test_g1  140102 'vtaua V-component of atmospheric surface momentum flux N m**-2'
test_g1  140103 'utauo U-component of surface momentum flux into ocean N m**-2'
test_g1  140104 'vtauo V-component of surface momentum flux into ocean N m**-2'
test_g1  140105 'wphio Wave turbulent energy flux into ocean W m**-2'

test_g1  140106 'wdw1 Wave directional width of first swell partition radians'
test_g1  140107 'wfw1 Wave frequency width of first swell partition dimensionless'
test_g1  140108 'wdw2 Wave directional width of second swell partition radians'
test_g1  140109 'wfw2 Wave frequency width of second swell partition dimensionless'
test_g1  140110 'wdw3 Wave directional width of third swell partition radians'
test_g1  140111 'wfw3 Wave frequency width of third swell partition dimensionless'


rm -f $temp
