#!/bin/sh

# DESCRIPTION: GRIB Copernicus Regional Reanalysis

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=GRIB_CRRA
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

# Check the MARS keys
# --------------------
cd $my_data/CARRA
for gf in *.grib2; do
    #${tools_dir}/grib_ls -jm $gf | grep '^  *"' | sort > $my_ref/CARRA/$gf.ref
    ${tools_dir}/grib_ls -jm $gf | grep '^  *"' | sort > $temp
    diff $my_ref/CARRA/$gf.ref $temp
done

cd $my_data/CERRA
for gf in *.grib2; do
    grib_check_key_equals $gf productionStatusOfProcessedData '10'
    # ${tools_dir}/grib_ls -jm $gf | grep '^  *"' | sort > $my_ref/CERRA/$gf.ref
    ${tools_dir}/grib_ls -jm $gf | grep '^  *"' | sort > $temp
    diff $my_ref/CERRA/$gf.ref $temp
done



rm -f $temp
