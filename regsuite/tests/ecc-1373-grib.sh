#!/bin/sh

# DESCRIPTION: ECC-1373: GRIB2: Two CAMS parameters have duplicate encodings

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1373
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample=$samples_dir/GRIB2.tmpl

pids="
223001
223003
223006
223007
223008
223012
223013
223014
223015
223016
223017
223019
223020
223021
223022
223023
223025
223026
223027
223028
223029
223031
223032
223033
223034
223042
223043
223044
223045
223046
223050
223051
223052
223064
223065
223068
223070
223086
223099
223100
223101
223107
223118
223161
223186
223187
223188
223194
223200
223224
223226
223227
223228

222001
222003
222005
222006
222007
222008
222012
222013
222014
222015
222016
222017
222019
222020
222021
222023
222024
222027
222028
222029
222031
222032
222033
222034
222042
222043
222044
222045
222046
222050
222051
222052
222086
222099
222100
222101
222107
222118
222161
222224
222226
"

fails=0
for p in $pids; do
    #echo Doing $p ...
    ${tools_dir}/grib_set -s stepType=accum,paramId=$p $sample $temp
    res=$(${tools_dir}/grib_get -M -p paramId $temp)
    if [ "$res" != $p ]; then
        echo "ERROR: input pid=$p but output gave $res!"
        fails=$(($fails + 1))
    fi
    rm -f $temp
done

if [ $fails -gt 0 ]; then
    echo "ERROR: Number of failures=$fails"
    exit 1
fi
