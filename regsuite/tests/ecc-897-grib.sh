#!/bin/sh

# DESCRIPTION: ECC-897: Add GRIB edition 2 representation to 8 vegetation/biomass parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-897
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$this_test.grib

KEYS="shortName,units,name"

g2_local_new()
{
    # We no longer use discipline=192 way
    # Now we set localTablesVersion=1 and extra code in Common Table C-14
    paramID=$1
    expected=$2
    #echo "g2_local_new $paramID ..."

    $tools_dir/grib_set -s stepType=accum,paramId=$paramID $sample2 $temp
    result=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$expected" = "$result" ]

    grib_check_key_equals $temp 'localTablesVersion,discipline,parameterCategory' '1 2 0'

    pnum=`$tools_dir/grib_get -M -p parameterNumber $temp`
    [ $pnum -gt 191 ]

    # Check conversion from grib1 to grib2
    $tools_dir/grib_set -s paramId=$paramID $sample1 $temp
    $tools_dir/grib_set -s stepType=accum,edition=2 $temp $temp.2
    result=`$tools_dir/grib_get -M -p $KEYS $temp.2`
    [ "$expected" = "$result" ]

    rm -f $temp $temp.2
}

#########################
# GRIB2 representation
#########################
#            paramId "shortName units name"

# See ECC-1597
# g2_local_new 228080 "aco2nee kg m**-2 Accumulated Carbon Dioxide Net Ecosystem Exchange"
# g2_local_new 228081 "aco2gpp kg m**-2 Accumulated Carbon Dioxide Gross Primary Production"

# g2_local_new 228082 "aco2rec kg m**-2 Accumulated Carbon Dioxide Ecosystem Respiration"
# g2_local_new 228083 "fco2nee kg m**-2 s**-1 Flux of Carbon Dioxide Net Ecosystem Exchange"
# g2_local_new 228085 "fco2rec kg m**-2 s**-1 Flux of Carbon Dioxide Ecosystem Respiration"
# g2_local_new 228084 "fco2gpp kg m**-2 s**-1 Flux of Carbon Dioxide Gross Primary Production"
g2_local_new 228078 "gppbfas dimensionless GPP coefficient from Biogenic Flux Adjustment System"
g2_local_new 228079 "recbfas dimensionless Rec coefficient from Biogenic Flux Adjustment System"

# Clean up
rm -f $temp
