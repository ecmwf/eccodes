#!/bin/sh

# DESCRIPTION: Create GRIB file with 15 minutes as forecast time step

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_data=${data_dir}/StepUnits
my_ref=${ref_dir}/StepUnits

temp=$TMPDIR/temp.GRIB-288.grib
rm -f $temp
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

# subroutine args: edition, hours, minutes, step, stepUnits, expected
testg()
{
	edition=$1
	hour=$2
	minute=$3
	step=$4
	units=$5
	expected=$6     # This should be "dataDate dataTime"
	
	sample=$samples_dir/GRIB${edition}.tmpl
	${tools_dir}/grib_set -s stepUnits=$units,hour=$hour,minute=$minute,step=$step $sample $temp
	result=`${tools_dir}/grib_get -p validityDate,validityTime $temp`
	[ "$result" = "$expected" ]
}

# subroutine args: hours, minutes, step, stepUnits, expected
testg2()
{
	# Run test for edition 2
	testg 2 "$@"
}
testg1()
{
	# Run test for edition 1
	testg 1 "$@"
}

############################################################################################
# The dataDate of GRIB2.tmpl is 2007.03.23

# Args to testg2 func: hour, min, step, units, expected result
# step unit in HOURs
testg2 0  0  0  h  "20070323 0"
testg2 0  0  1  h  "20070323 100"
testg2 5  30 1  h  "20070323 630"
testg2 5  30 2  h  "20070323 730"
testg2 5  30 13 h  "20070323 1830"
testg2 5  30 24 h  "20070324 530"
testg2 5  30 25 h  "20070324 630"
testg2 12 00 0  h  "20070323 1200"
testg2 12 00 1  h  "20070323 1300"
testg2 12 00 24 h  "20070324 1200"
testg2 12 00 27 h  "20070324 1500"
testg2 12 59 27 h  "20070324 1559"
testg2 23 59 2  h  "20070324 159"
testg2 20 00 46 h  "20070325 1800"

# step unit in DAYs
testg2 12 45 1 D   "20070324 1245"
testg2 14 11 2 D   "20070325 1411"
testg2 23 55 9 D   "20070401 2355"

# step unit in MINUTEs
testg2 12 45 30 m  "20070323 1315" # actual test case from bug
testg2 0  0  0  m  "20070323 0"
testg2 0  10 0  m  "20070323 10"
testg2 0  10 28 m  "20070323 38"
testg2 0  10 67 m  "20070323 117"
testg2 12 45 0  m  "20070323 1245"
testg2 12 45 15 m  "20070323 1300"
testg2 12 45 16 m  "20070323 1301"
testg2 12 45 60 m  "20070323 1345"
testg2 11 55 24 m  "20070323 1219"
testg2 11 55 99 m  "20070323 1334"
testg2 5  30 1  m  "20070323 531"
testg2 3  11 44 m  "20070323 355"
testg2 12 45 80 m  "20070323 1405"
testg2 23 56 65 m  "20070324 101"
testg2 23 56 4  m  "20070324 0"
testg2 23 56 5  m  "20070324 1"
testg2 23 00 75 m  "20070324 15"

# step unit in SECONDs
testg2 12 45 1800 s  "20070323 1315" # actual test case from bug
testg2 0  0  0    s  "20070323 0"
testg2 0  10 0    s  "20070323 10"
testg2 0  10 1680 s  "20070323 38"
testg2 12 45 0    s  "20070323 1245"
testg2 12 45 900  s  "20070323 1300"
testg2 12 45 3600 s  "20070323 1345"
testg2 11 55 1440 s  "20070323 1219"
testg2 5  30 60   s  "20070323 531"
testg2 3  11 2640 s  "20070323 355"
testg2 12 45 4800 s  "20070323 1405"
testg2 23 56 3900 s  "20070324 101"
testg2 23 56 240  s  "20070324 0"
testg2 23 56 300  s  "20070324 1"
testg2 23 00 4500 s  "20070324 15"


#### GRIB edition 1 tests
# The dataDate of GRIB1.tmpl is 2006.03.16
# Args to testg2 func: hour, min, step, units, expected result
testg1 0  0  0  h  "20060316 0"
testg1 0  0  1  h  "20060316 100"
testg1 5  30 1  h  "20060316 630"
testg1 5  30 2  h  "20060316 730"
testg1 5  30 13 h  "20060316 1830"
testg1 5  30 24 h  "20060317 530"
testg1 5  30 25 h  "20060317 630"
testg1 12 00 0  h  "20060316 1200"
testg1 12 00 1  h  "20060316 1300"
testg1 12 00 24 h  "20060317 1200"
testg1 12 00 27 h  "20060317 1500"
testg1 12 59 27 h  "20060317 1559"
testg1 23 59 2  h  "20060317 159"
testg1 20 00 46 h  "20060318 1800"

testg1 12 45 1 D   "20060317 1245"
testg1 14 11 2 D   "20060318 1411"
testg1 23 55 9 D   "20060325 2355"

# GRIB edition 1 fails for step in minutes!

rm -f $temp
