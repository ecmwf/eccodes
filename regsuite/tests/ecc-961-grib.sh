#!/bin/sh

# DESCRIPTION: ECC-961: grib_dump: ability to dump specific keys

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-961
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

# GRIB 1
# -------
${tools_dir}/grib_dump -D -p marsClass $sample1 > $temp
#cat $temp
fgrep -q 'codetable marsClass = 1 [Operational archive (mars/class.table) ] [mars.class]' $temp

${tools_dir}/grib_dump -p latLonValues $sample1 > $temp
grep -q 'latLonValues(195480)' $temp

${tools_dir}/grib_dump -p dataFlag $sample1 > $temp
grep -q "(1=0) Grid-point data;(2=0) Simple packing" $temp

# GRIB 2
# -------
${tools_dir}/grib_dump -p pl $samples_dir/reduced_gg_pl_32_grib2.tmpl > $temp
grep -q "pl(64)" $temp

${tools_dir}/grib_dump -p JS,KS,MS,spectralType $samples_dir/sh_ml_grib2.tmpl > $temp
grep -q "Legendre Functions" $temp
grep -q "= 20" $temp

${tools_dir}/grib_dump -Ht -p spectralType $samples_dir/sh_ml_grib2.tmpl > $temp
grep -q "type codetable" $temp
grep -q "Octet: 64  =  0x01" $temp

# Non-existent key not an error
# --------------------------------
${tools_dir}/grib_dump -p Johnny,edition $sample2 1>$temp 2>&1
grep -q "ECCODES ERROR .*Johnny: Key/value not found" $temp

# Clean up
rm -f $temp
