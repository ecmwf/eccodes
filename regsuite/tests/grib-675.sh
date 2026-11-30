#!/bin/sh

# DESCRIPTION: GRIB-675: Changes in NCEP GRIB2 model output

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=675
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID.txt
filter=$TMPDIR/temp.$my_ID.filt

# Create rule for grib filter to print out values
cat > $filter <<EOF
print "[values!1]" ;
EOF

gribs="ncep576.grib2 ncep275.grib2"
for grib in $gribs; do
    input=$my_data/$grib
    # Make sure this is grib2 with 2nd order complex packing
    grib_check_key_equals $input edition,packingType "2 grid_complex_spatial_differencing"
    
    # Now check decoding the values
    $tools_dir/grib_filter $filter $input > $temp
    diff $my_ref/$grib.ref $temp
done

rm -f $temp $filter
