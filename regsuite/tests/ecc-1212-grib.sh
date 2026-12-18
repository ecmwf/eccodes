#!/bin/sh

# DESCRIPTION: ECC-1212: MARS key mapping for local time templates

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1212
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

ltgrib=$my_data/fwi.small.grib

# Remove files names from grib_ls output
${tools_dir}/grib_ls $ltgrib    | head -n -3 | sed 1d > $temp
ref=$my_ref/fwi.small.grib.ls.txt
diff $ref $temp

# Remove files names from grib_ls output
${tools_dir}/grib_ls -m $ltgrib | head -n -3 | sed 1d > $temp
ref=$my_ref/fwi.small.grib.mars.txt
diff $ref $temp

rm -f $temp
