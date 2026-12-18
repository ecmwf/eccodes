#!/bin/sh

# DESCRIPTION: ECC-906: grib_get_data not working correctly with old-style sub-areas of reduced grids

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-906
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempOut=$TMPDIR/temp.test.${my_ID}.out

cd $my_data

# Old Prodgen
# -------------
prodgen=prodgen.grib1
${tools_dir}/grib_ls -l 50.5,-67.8 $prodgen > $tempOut
${tools_dir}/grib_ls -l 50.5,292.2 $prodgen > $tempOut
ref="$my_ref/prodgen_50.5_292.2.ref"
diff $ref $tempOut

# New PGen output
# -----------------
pgen=pgen.grib1

${tools_dir}/grib_ls -l 50.5,-67.8 $pgen > $tempOut
ref="$my_ref/pgen_50.5_-67.8.ref"
diff $ref $tempOut

${tools_dir}/grib_ls -l 50.5,292.2 $pgen > $tempOut
ref="$my_ref/pgen_50.5_292.2.ref"
diff $ref $tempOut


# Check new key
# ----------------
grib_check_key_equals $prodgen legacyGaussSubarea 1
grib_check_key_equals $pgen legacyGaussSubarea 0



rm -f $tempOut
