#!/bin/sh

# DESCRIPTION: Codetable_abbrevs: GRIB codetable abbreviations

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=GRIB_codetable_abbrevs
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample_latest=$TMPDIR/temp.samples.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

# Use latest GRIB2 tables version
latest_wmo_version=`${tools_dir}/grib_get -p tablesVersionLatest $sample2`
${tools_dir}/grib_set -s tablesVersion=$latest_wmo_version $sample2 $sample_latest

# typeOfProcessedData, table 1.4
# -------------------------------
for i in `seq 0 8`; do
    ${tools_dir}/grib_set -s typeOfProcessedData=$i $sample_latest $temp
    res=`${tools_dir}/grib_get -p typeOfProcessedData $temp`
    [ "$res" = "an" -o "$res" = "fc" -o "$res" = "af" -o "$res" = "cf" -o "$res" = "pf" -o "$res" = "cp" -o "$res" = "sa" -o "$res" = "ra" -o "$res" = "ep" ]
done

# typeOfStatisticalProcessing, table 4.10
# ----------------------------------------
for i in 0 1 2 3 4 5 6 7 9; do
    ${tools_dir}/grib_set -s productDefinitionTemplateNumber=11,typeOfStatisticalProcessing=$i $sample_latest $temp
    res=`${tools_dir}/grib_get -p typeOfStatisticalProcessing:s $temp`
    [ "$res" = 'avg' -o "$res" = 'accum' -o "$res" = 'max' -o "$res" = 'min' -o "$res" = 'diff' -o "$res" = 'rms' -o "$res" = 'sd' -o "$res" = 'cov' -o "$res" = 'ratio' ]
done

# typeOfFirstFixedSurface, table 4.5
# -----------------------------------
for i in 1 8 100 101 103 105 106 107 109 118 119 151 177; do
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=$i $sample_latest $temp
    res=`${tools_dir}/grib_get -p typeOfFirstFixedSurface:s $temp`
    [ "$res" = 'sfc' -o "$res" = 'pl' -o "$res" = 'ml' -o "$res" = 'pt' -o "$res" = 'pv' -o "$res" = 'hhl' -o "$res" = 'hpl' -o "$res" = 'sol' ]
done


rm -f $temp $sample_latest
