#!/bin/sh

# DESCRIPTION: GRIB2: Change productDefinitionTemplate and check keys

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=GRIB2_change_PDTNs
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempA=$TMPDIR/tempA.test.${my_ID}
tempB=$TMPDIR/tempB.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl
verbose=0
err_count=0
for i in $(seq 0 255) ; do
    # Exclude general vertical level
    if [ $i -eq 150 ]; then continue; fi

   ${tools_dir}/grib_set -s productDefinitionTemplateNumber=0,typeOfFirstFixedSurface=$i $sample2 $tempA
   ${tools_dir}/grib_set -s productDefinitionTemplateNumber=1 $tempA $tempB

   result0=$(${tools_dir}/grib_get -p scaledValueOfFirstFixedSurface,scaleFactorOfFirstFixedSurface $tempA)
   result1=$(${tools_dir}/grib_get -p scaledValueOfFirstFixedSurface,scaleFactorOfFirstFixedSurface $tempB)

    if [[ $result0 != $result1 ]] ; then
        # Error!
        out='changed'
        err_count=$((err_count + 1))
    else
        out='unchanged'
    fi
    if [ $verbose -eq 1 ]; then
        echo $i $result0 $result1 $out
    fi
done
rm -f $tempA $tempB

if [ $err_count -ne 0 ]; then
    echo "Error count = $err_count"
    exit 1
fi
