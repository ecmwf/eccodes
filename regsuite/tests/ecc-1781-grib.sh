#!/bin/sh

# DESCRIPTION: ECC-1781: Geoiterator: Support reduced Gaussian grid with rotation

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1781
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

input=$my_data/Nordic_BoundaryForcing.N320.grib
${tools_dir}/grib_ls -l 36.870,11.160,1 $input > $temp

grep -q "Grid Point chosen #1 index=21224 .* distance=0.04" $temp

grib_check_key_equals $input isRotatedGrid 1

# Clean up
rm -f $temp
