#!/bin/sh

# DESCRIPTION: GRIB-911 UERRA: support for stream 'enda'

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=911
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
tempSample=$TMPDIR/tempSample.${this_test}.grib2
temp=$TMPDIR/temp.${this_test}.grib2
temp2=$TMPDIR/temp2.${this_test}.grib2

test_uerra()
{
    utype=$1

    if [ "$utype" = "oper" ]; then
        pspd=8
    elif [ "$utype" = "test" ]; then
        pspd=9
    fi

    $tools_dir/grib_set -s tablesVersion=16,productionStatusOfProcessedData=$pspd \
                           $sample2 $tempSample

    grib_check_key_equals $tempSample 'stream,mars.stream' 'oper oper'

    $tools_dir/grib_set -s typeOfProcessedData=0 $tempSample $temp
    grib_check_key_equals $temp 'mars.type' 'an'
    $tools_dir/grib_set -s typeOfProcessedData=1 $tempSample $temp
    grib_check_key_equals $temp 'mars.type' 'fc'

    $tools_dir/grib_set -s marsStream=enda $tempSample $temp    # ENSEMBLE
    grib_check_key_exists $temp 'perturbationNumber,mars.number'

    # All combinations
    for mt in an fc; do
        for ms in oper enda; do
            #echo "Testing stream=$ms type=$mt ..."
            $tools_dir/grib_set -s marsStream=$ms,marsType=$mt $tempSample $temp
            grib_check_key_equals $temp 'mars.stream,mars.type' "$ms $mt"

            # Param 228228 (accum) and 167 (instant)
            $tools_dir/grib_set -s stepType=accum,paramId=228228 $temp $temp2
            grib_check_key_equals $temp2 'stream,type' "$ms $mt"

            $tools_dir/grib_set -s paramId=167                   $temp $temp2
            grib_check_key_equals $temp2 'stream,type' "$ms $mt"
        done
    done
    
}

test_uerra 'oper'
test_uerra 'test'

rm -f $temp $temp2 $tempSample
