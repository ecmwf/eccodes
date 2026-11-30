#!/bin/sh

# DESCRIPTION: ECC-920: Add WMO GRIB2 to the existing "tpg" parameters and backward compatibility GRIB1 to the new ones

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-920
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
temp1=$TMPDIR/temp.test.${my_ID}.1
temp2=$TMPDIR/temp.test.${my_ID}.2
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

KEYS="shortName,units,name"

g1_local()
{
   paramID=$1
   expected=$2

   # Test with ECMWF grib1 sample
   $tools_dir/grib_set -s paramId=$paramID $sample1 $temp
   info=`$tools_dir/grib_get -M -p $KEYS $temp`
   [ "$info" = "$expected" ]

   t2v=`echo $paramID | cut -c 1-3`
   iop=`echo $paramID | cut -c 4-6`
   $tools_dir/grib_set -s table2Version=$t2v,indicatorOfParameter=$iop $sample1 $temp
   grib_check_key_equals $temp paramId $paramID
}

g2_wmo()
{
    paramID=$1
    expected=$2
    #echo "g2_wmo $paramID ..."
    
    $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    # Ensure we do not use the ECMWF local codes. Change centre
    $tools_dir/grib_set -s centre=255,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]
    
    result=`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`
    [ "$result" = "0 1 52" ]
}

#########################
# GRIB1 representation
#########################
g1_local 131098 "tpg25 % Total precipitation of at least 25 mm"
g1_local 131099 "tpg50 % Total precipitation of at least 50 mm"


#########################
# GRIB2 representation
#########################
#            paramId "shortName units name"
g2_wmo 131060 "tpg1 % Total precipitation of at least 1 mm"
g2_wmo 131061 "tpg5 % Total precipitation of at least 5 mm"
g2_wmo 131082 "tpg40 % Total precipitation of at least 40 mm"
g2_wmo 131083 "tpg60 % Total precipitation of at least 60 mm"
g2_wmo 131084 "tpg80 % Total precipitation of at least 80 mm"
g2_wmo 131086 "tpg150 % Total precipitation of at least 150 mm"
g2_wmo 131087 "tpg200 % Total precipitation of at least 200 mm"
g2_wmo 131088 "tpg300 % Total precipitation of at least 300 mm"

# Test legacy
$tools_dir/grib_set -s discipline=192,parameterCategory=131,parameterNumber=60 $sample2 $temp
grib_check_key_equals $temp paramId,cfName,cfVarName,shortName,units,name \
  '131060 unknown tpg1 tpg1 % Total precipitation of at least 1 mm'

$tools_dir/grib_set -s discipline=192,parameterCategory=131,parameterNumber=61 $sample2 $temp
grib_check_key_equals $temp paramId,cfName,cfVarName,shortName,units,name \
  '131061 unknown tpg5 tpg5 % Total precipitation of at least 5 mm'

$tools_dir/grib_set -s discipline=192,parameterCategory=131,parameterNumber=82 $sample2 $temp
grib_check_key_equals $temp paramId,cfName,cfVarName,shortName,units,name \
  '131082 unknown tpg40 tpg40 % Total precipitation of at least 40 mm'

$tools_dir/grib_set -s discipline=192,parameterCategory=131,parameterNumber=83 $sample2 $temp
grib_check_key_equals $temp paramId,cfName,cfVarName,shortName,units,name \
  '131083 unknown tpg60 tpg60 % Total precipitation of at least 60 mm'

$tools_dir/grib_set -s discipline=192,parameterCategory=131,parameterNumber=84 $sample2 $temp
grib_check_key_equals $temp paramId,cfName,cfVarName,shortName,units,name \
  '131084 unknown tpg80 tpg80 % Total precipitation of at least 80 mm'

$tools_dir/grib_set -s discipline=192,parameterCategory=131,parameterNumber=86 $sample2 $temp
grib_check_key_equals $temp paramId,cfName,cfVarName,shortName,units,name \
  '131086 unknown tpg150 tpg150 % Total precipitation of at least 150 mm'

$tools_dir/grib_set -s discipline=192,parameterCategory=131,parameterNumber=87 $sample2 $temp
grib_check_key_equals $temp paramId,cfName,cfVarName,shortName,units,name \
  '131087 unknown tpg200 tpg200 % Total precipitation of at least 200 mm'

$tools_dir/grib_set -s discipline=192,parameterCategory=131,parameterNumber=88 $sample2 $temp
grib_check_key_equals $temp paramId,cfName,cfVarName,shortName,units,name \
  '131088 unknown tpg300 tpg300 % Total precipitation of at least 300 mm'

rm -f $temp

# Convert g1 -> g2
$tools_dir/grib_set -s paramId=131098 $sample1 $temp1
$tools_dir/grib_set -s edition=2 $temp1 $temp2
grib_check_key_equals $temp2 shortName tpg25

$tools_dir/grib_set -s paramId=131099 $sample1 $temp1
$tools_dir/grib_set -s edition=2 $temp1 $temp2
grib_check_key_equals $temp2 shortName tpg50


rm -f $temp $temp1 $temp2
