#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

. ./include.ctest.sh

REDIRECT=/dev/null
label="grib_second_order_test"
tempText=temp.$label.txt
tempGrib1=temp.$label.grib1

# Cannot use plain diff. We need to compare FLOAT NUMBERS with a tolerance.
# Decide if we have the numdiff commandline utility
NUMDIFF_CMD="numdiff"
USE_NUMDIFF=0
if command -v $NUMDIFF_CMD >/dev/null 2>&1; then
    USE_NUMDIFF=1
fi

cd ${data_dir}

encoding=1
simple_no_bitmap=simple.grib
simple_bitmap=simple_bitmap.grib
tempFilt=temp.$label.filter

files_no_bitmap="gen_ext.grib \
gen_ext_boust.grib \
gen_ext_spd_2.grib \
gen_ext_spd_3.grib \
gen.grib row.grib "

files_bitmap="constant_width_bitmap.grib \
constant_width_boust_bitmap.grib \
gen_bitmap.grib \
gen_ext_bitmap.grib \
gen_ext_boust_bitmap.grib \
gen_ext_spd_2_bitmap.grib \
gen_ext_spd_2_boust_bitmap.grib \
gen_ext_spd_3_boust_bitmap.grib \
simple_bitmap.grib"

no_packing="gen.grib|row.grib|gen_bitmap.grib|constant_width_bitmap.grib|constant_width_boust_bitmap.grib"

test_data() {
    ${tools_dir}/grib_filter $tempFilt $simple > $simple.data

    for f in $files
    do
        ${tools_dir}/grib_filter $tempFilt $f > $f.data
        diff $simple.data $f.data > /dev/null
        ${tools_dir}/grib_compare -cvalues $f $simple
        echo $f decoding test passed > $REDIRECT

        exclude=`echo $f | awk " /$no_packing/ {print \"found\";} "`
        if [ -z "$exclude" ] && [ $encoding != 0 ]
        then
            rm -f $f.copied
            ${tools_dir}/grib_copy -r $f $f.copied
            ${tools_dir}/grib_filter $tempFilt $f.copied > $f.copied.data
            diff $simple.data $f.copied.data > /dev/null
            ${tools_dir}/grib_compare -cvalues $f.copied $simple
            echo $f encoding test passed > $REDIRECT
            echo > $REDIRECT
        fi

    done
    rm -f *.data *.copied
}


cat > $tempFilt<<EOF
print "[values!1]!";
EOF

simple=$simple_no_bitmap
files=$files_no_bitmap
test_data

simple=$simple_bitmap
files=$files_bitmap
test_data

# Now make sure grib_dump works on a second-order row-by-row file
# See GRIB-147
${tools_dir}/grib_dump second_ord_rbr.grib1 > $REDIRECT

# ECC-2111
# Convert grid_second_order_row_by_row to grid_simple
${tools_dir}/grib_set -r -s packingType=grid_simple second_ord_rbr.grib1 $tempGrib1
grib_check_key_equals $tempGrib1 packingType grid_simple
${tools_dir}/grib_compare -c data:n second_ord_rbr.grib1 $tempGrib1
rm -f $tempGrib1

# Row-by-row data section too short for the grid: must fail to decode
# and not read beyond the end of the message
${tools_dir}/grib_set -s Ni=810 second_ord_rbr.grib1 $tempGrib1
set +e
${tools_dir}/grib_get -p max $tempGrib1 > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Data section size mismatch" $tempText

# More groups than rows
${tools_dir}/grib_set -s Nj=323 second_ord_rbr.grib1 $tempGrib1
set +e
${tools_dir}/grib_get -p max $tempGrib1 > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "numberOfGroups (324) is not equal to the number of rows (323)" $tempText
# The 'general' and 'row by row' packings can only be decoded.
# Setting the values converts the message to grid_second_order
for f in gen.grib row.grib; do
    ${tools_dir}/grib_copy -r $f $tempGrib1
    grib_check_key_equals $tempGrib1 packingType grid_second_order
    ${tools_dir}/grib_compare -c data:n $f $tempGrib1

    ${tools_dir}/grib_set -s scaleValuesBy=2 $f $tempGrib1
    grib_check_key_equals $tempGrib1 packingType grid_second_order
    stats=`${tools_dir}/grib_get -F%.0f -p max,min $tempGrib1`
    [ "$stats" = "721393 698577" ]
done

# Row-by-row packing on a regular grid (no pl) needs Ni and Nj: decoding must fail, not abort
${tools_dir}/grib_set -s Ni=missing,Nj=missing row.grib $tempGrib1
grib_check_key_equals $tempGrib1 packingType grid_second_order_row_by_row
set +e
${tools_dir}/grib_get -p min,max $tempGrib1 > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Invalid Ni" $tempText
grep -q "Decoding invalid" $tempText
rm -f $tempGrib1

# Test nearest neighbour on second order with a bitmap
# GRIB-541
sec_ord_bmp=sec_ord_bmp.$$.grib1

# Convert to second order packing
${tools_dir}/grib_set -r -s packingType=grid_second_order gen_bitmap.grib $sec_ord_bmp
grib_check_key_equals $sec_ord_bmp accuracy 4
# Check there are missing values
nums=`${tools_dir}/grib_get -p numberOfDataPoints,numberOfCodedValues,numberOfMissing $sec_ord_bmp`
[ "$nums" = "5969 4 5965" ]

if [ $HAVE_GEOGRAPHY -eq 1 ]; then
    mvalue=88888
    res=`${tools_dir}/grib_get -s missingValue=$mvalue -l 33,88.5 $sec_ord_bmp`
    [ "$res" = "$mvalue 5.51552 $mvalue $mvalue " ]

    res=`${tools_dir}/grib_get -s missingValue=$mvalue -l 30,90.0 $sec_ord_bmp`
    [ "$res" = "5.26552 $mvalue $mvalue $mvalue " ]

    res=`${tools_dir}/grib_get -s missingValue=$mvalue -l 28.5,87 $sec_ord_bmp`
    [ "$res" = "$mvalue 2.51552 $mvalue $mvalue " ]

    res=`${tools_dir}/grib_get -s missingValue=$mvalue -l 28.5,90 $sec_ord_bmp`
    [ "$res" = "3.51552 $mvalue 5.26552 $mvalue " ]

    # GRIB-203 nearest on M-F second order boustrophedonic
    res=`${tools_dir}/grib_get -w count=1 -l 0,0,1 lfpw.grib1`
    [ "$res" = "20563.4  " ]

    # Nearest on second order boustrophedonic with a bitmap:
    # the indexes are those of the grid points, not of the coded values
    ${tools_dir}/grib_set -r -s packingType=grid_second_order_boustrophedonic gen_bitmap.grib $sec_ord_bmp
    grib_check_key_equals $sec_ord_bmp packingType,boustrophedonic 'grid_second_order 1'
    nums=`${tools_dir}/grib_get -p numberOfDataPoints,numberOfCodedValues,numberOfMissing $sec_ord_bmp`
    [ "$nums" = "5969 4 5965" ]

    res=`${tools_dir}/grib_get -s missingValue=$mvalue -l 33,88.5 $sec_ord_bmp`
    [ "$res" = "$mvalue 5.51552 $mvalue $mvalue " ]

    res=`${tools_dir}/grib_get -s missingValue=$mvalue -l 28.5,90 $sec_ord_bmp`
    [ "$res" = "3.51552 $mvalue 5.26552 $mvalue " ]
fi

# Unpack/pack test for second order grib1 data
# --------------------------------------------
g1files="lfpw.grib1
   gen_ext_spd_2.grib
   gen_ext_spd_3.grib"
temp1=temp1.$label.grib
temp_stat1=temp.$label.stat1
temp_stat2=temp.$label.stat2

for f1 in $g1files; do
    # This does unpack and repack
    ${tools_dir}/grib_copy -r $f1 $temp1
    ${tools_dir}/grib_get -n statistics $f1    > $temp_stat1
    ${tools_dir}/grib_get -n statistics $temp1 > $temp_stat2
    if [ $USE_NUMDIFF -eq 1 ]; then
        $NUMDIFF_CMD $temp_stat1 $temp_stat2
    fi
done

# GRIB-883
# ------------
# Two coded values: Should stay as grid_simple
temp2=temp2.$label.grib
temp3=temp3.$label.grib
cat > $tempFilt<<EOF
 set values={ 2.1, 3.4 };
 write;
EOF
${tools_dir}/grib_filter -o $temp2 $tempFilt $ECCODES_SAMPLES_PATH/GRIB2.tmpl
ECCODES_DEBUG=1 ${tools_dir}/grib_set -r -s packingType=grid_second_order $temp2 $temp3 2>$tempText
grib_check_key_equals $temp3 packingType,accuracy 'grid_simple 24'
grep -q "Packing not changed" $tempText

# Three coded values: Now we can change to 2nd order
cat > $tempFilt<<EOF
 set values={ 2.1, 3.4, 8.9 };
 write;
EOF
${tools_dir}/grib_filter -o $temp2 $tempFilt $ECCODES_SAMPLES_PATH/GRIB2.tmpl
${tools_dir}/grib_set -r -s packingType=grid_second_order $temp2 $temp3
grib_check_key_equals $temp3 packingType,accuracy 'grid_second_order 24'

# Three coded values but orderOfSPD=3: Nothing left to encode after the SPD values
set +e
${tools_dir}/grib_set -r -s packingType=grid_second_order_SPD3 $temp2 $temp3 > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Cannot encode 3 values with orderOfSPD=3" $tempText


# ECC-1219: packingType conversion from grid_ieee to grid_second_order
# ---------------------------------------------------------------------
ALLOWED_ERROR=3e-06
if [ $ECCODES_ON_WINDOWS -eq 0 ]; then
    infile=grid_ieee.grib
    ${tools_dir}/grib_set -r -s packingType=grid_second_order $infile $temp1
    grib_check_key_equals $temp1 packingType grid_second_order
    ${tools_dir}/grib_compare -cdata:n -R all=$ALLOWED_ERROR $infile $temp1
fi

# bitsPerValue too large for the spatial differencing: must fail, not abort
# ------------------------------------------------------------------------
${tools_dir}/grib_set -r -s packingType=grid_second_order sample.grib2 $temp1
grib_check_key_equals $temp1 packingType grid_second_order
set +e
${tools_dir}/grib_set -r -s bitsPerValue=63 $temp1 $temp2 > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Invalid number of bits per value" $tempText

# Second order doesn't have a proper representation for constant fields
# So we change the packing type to grid_simple
# ---------------------------------------------------------------------
infile=gen_ext_spd_2.grib
grib_check_key_equals $infile packingType grid_second_order
${tools_dir}/grib_set -d1 $infile $temp1
grib_check_key_equals $temp1 packingType grid_simple

infile=$ECCODES_SAMPLES_PATH/GRIB1.tmpl
${tools_dir}/grib_set -r -s packingType=grid_second_order $infile $temp1
grib_check_key_equals $temp1 packingType grid_simple

infile=$ECCODES_SAMPLES_PATH/GRIB2.tmpl
${tools_dir}/grib_set -r -s packingType=grid_second_order $infile $temp1
grib_check_key_equals $temp1 packingType grid_simple

export ECCODES_GRIBEX_BOUSTROPHEDONIC=1
${tools_dir}/grib_get -n statistics boustrophedonic.grib1
${tools_dir}/grib_set -s scaleValuesBy=1.1 boustrophedonic.grib1 $temp1
unset ECCODES_GRIBEX_BOUSTROPHEDONIC

# Boustrophedonic ordering on a reduced grid scanned column by column:
# numberOfRows (=Ni) is missing so cannot match the number of entries in pl
input=reduced_gaussian_pressure_level.grib2
${tools_dir}/grib_set -r -s packingType=grid_second_order $input $temp1
${tools_dir}/grib_set -s boustrophedonicOrdering=1,jPointsAreConsecutive=1 $temp1 $temp2
grib_check_key_equals $temp2 packingType,boustrophedonicOrdering,numberOfRows 'grid_second_order 1 MISSING'
set +e
${tools_dir}/grib_get -p max $temp2 > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "boustrophedonic ordering error" $tempText
# countOfGroupLengths is one value (the sum of groupLengths), not one per group
input=boustrophedonic.grib1
echo 'print "[countOfGroupLengths]";' > $tempFilt
res=`${tools_dir}/grib_filter $tempFilt $input`
[ "$res" = "1014" ]
${tools_dir}/grib_compare -c countOfGroupLengths $input $input

# Boustrophedonic ordering on a reduced grid (rows of different lengths, given by pl)
# ----------------------------------------------------------------------------------
input=reduced_latlon_surface.grib1
${tools_dir}/grib_set -r -s packingType=grid_second_order_boustrophedonic $input $temp1
grib_check_key_equals $temp1 packingType,boustrophedonicOrdering 'grid_second_order 1'
${tools_dir}/grib_compare -c values $input $temp1

# Boustrophedonic ordering on Gaussian grids (regular and reduced):
# the legacy sub-area check of numberOfPoints must not recurse into the size of the values
# ---------------------------------------------------------------------
for infile in regular_gaussian_model_level.grib1 reduced_gaussian_model_level.grib1; do
    ${tools_dir}/grib_set -r -s packingType=grid_second_order_boustrophedonic $infile $temp1
    grib_check_key_equals $temp1 packingType,boustrophedonic,legacyGaussSubarea 'grid_second_order 1 0'
    nums1=`${tools_dir}/grib_get -p numberOfDataPoints,numberOfValues $infile`
    nums2=`${tools_dir}/grib_get -p numberOfDataPoints,numberOfValues $temp1`
    [ "$nums1" = "$nums2" ]
    ${tools_dir}/grib_compare -c data:n -R all=$ALLOWED_ERROR $infile $temp1
done


# data_g1second_order_constant_width_packing
# ------------------------------------------
input=second_ord_rbr.grib1
${tools_dir}/grib_set -s Ni=2,Nj=74,secondOrderOfDifferentWidth=0,secondaryBitmapPresent=1 $input $temp1
grib_check_key_equals $temp1 packingType grid_second_order_constant_width
${tools_dir}/grib_dump -O $temp1 > $REDIRECT
set +e
${tools_dir}/grib_set -s scaleValuesBy=2 $temp1 $temp2 > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Not implemented" $tempText

if [ $HAVE_GEOGRAPHY -eq 1 ]; then
    ${tools_dir}/grib_get_data $temp1 > $REDIRECT
    ${tools_dir}/grib_ls -l46,1 $temp1 > $REDIRECT
    ${tools_dir}/grib_ls -j -l46,1,1 $temp1 > $REDIRECT
fi

# Counts and widths which do not fit in the data section
${tools_dir}/grib_set -s numberOfSecondOrderPackedValues=65535,groupWidth=60 $temp1 $temp2
set +e
${tools_dir}/grib_get -p max $temp2 > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Data section size mismatch" $tempText

# data_g1second_order_general_packing
# -----------------------------------
# Counts and widths which do not fit in the data section
for kv in numberOfSecondOrderPackedValues=65535 widthOfFirstOrderValues=60; do
    ${tools_dir}/grib_set -s $kv gen.grib $temp1
    set +e
    ${tools_dir}/grib_get -p max $temp1 > $tempText 2>&1
    status=$?
    set -e
    [ $status -ne 0 ]
    grep -q "Data section size mismatch or invalid secondary bitmap" $tempText
done

# data_g1second_order_row_by_row_packing
# --------------------------------------
# The number of groups must be equal to the number of rows
input=row.grib
grib_check_key_equals $input packingType,Nj,numberOfGroups 'grid_second_order_row_by_row 47 47'
for nj in 46 48; do
    ${tools_dir}/grib_set -s Nj=$nj $input $temp1
    set +e
    ${tools_dir}/grib_get -p max $temp1 > $tempText 2>&1
    status=$?
    set -e
    [ $status -ne 0 ]
    grep -q "numberOfGroups (47) is not equal to the number of rows ($nj)" $tempText
done

# Reduced grid with fewer pl entries (1) than rows (5)
printf '\107\122\111\102\000\000\152\001\000\000\034\002\142\001\377\200\202\001\000\000\024\001\001\000\000\001\000\000\000\000\000\000\025\000\000\000\000\000\042\000\041\000\000\005\000\001\000\352\140\000\000\000\200' > $temp1
printf '\000\000\000\001\137\220\377\377\377\377\040\000\000\000\000\000\005\000\000\040\120\000\000\000\000\000\000\010\000\000\020\000\000\000\005\000\005\000\000\000\000\000\000\000\000\000\000\000\000\067\067\067\067' >> $temp1
for key in getNumberOfValues max; do
    set +e
    ${tools_dir}/grib_get -p $key $temp1 > $tempText 2>&1
    status=$?
    set -e
    [ $status -ne 0 ]
    grep -q "Number of rows (5) is greater than the size of pl (1)" $tempText
done

# Row by row packing with a bitmap: a column-scanned 16x8 field (jPointsAreConsecutive=1)
# must decode like the same data scanned as rows (8x16)
printf '\107\122\111\102\000\000\223\001\000\000\034\002\142\001\377\300\202\001\000\000\024\001\001\000\000\001\000\000\000\000\000\000\025\000\000\000\000\000\040\000\377\000\000\020\000\010\000\352\140\000\000\000\200\000\000\000\001\137\220\377\377\377\377\040\000\000\000\000\000\000\026\000\000' > $temp1
printf '\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\000\000\065\120\000\000\000\000\000\000\010\000\000\020\000\000\000\020\000\200\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\067\067\067\067' >> $temp1
printf '\107\122\111\102\000\000\223\001\000\000\034\002\142\001\377\300\202\001\000\000\024\001\001\000\000\001\000\000\000\000\000\000\025\000\000\000\000\000\040\000\377\000\000\010\000\020\000\352\140\000\000\000\200\000\000\000\001\137\220\377\377\377\377\000\000\000\000\000\000\000\026\000\000' > $temp2
printf '\000\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\000\000\065\120\000\000\000\000\000\000\010\000\000\020\000\000\000\020\000\200\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\067\067\067\067' >> $temp2
grib_check_key_equals $temp1 Ni,Nj,jPointsAreConsecutive,bitmapPresent '16 8 1 1'
echo 'print "[values]";' > $tempFilt
${tools_dir}/grib_filter $tempFilt $temp1 > $tempText
${tools_dir}/grib_filter $tempFilt $temp2 > $tempText.2
diff $tempText $tempText.2
rm -f $tempText.2

# Invalid widths (more bits than fit in a long)
# ---------------------------------------------
${tools_dir}/grib_set -s Ni=2,Nj=74,secondOrderOfDifferentWidth=0,secondaryBitmapPresent=1 second_ord_rbr.grib1 $temp1
${tools_dir}/grib_set -s groupWidth=65 $temp1 $temp2
set +e
${tools_dir}/grib_get -p max $temp2 > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Invalid number of bits per value" $tempText

for f in gen.grib row.grib; do
    ${tools_dir}/grib_set -s widthOfFirstOrderValues=65 $f $temp2
    set +e
    ${tools_dir}/grib_get -p max $temp2 > $tempText 2>&1
    status=$?
    set -e
    [ $status -ne 0 ]
    grep -q "Invalid number of bits per value" $tempText
done

# Row by row packing with a group width of 65 bits (more than fit in a long)
printf '\107\122\111\102\000\000\305\001\000\000\034\002\142\001\377\200\202\001\000\000\024\001\001\000\000\001\000\000\000\000\000\000\025\000\000\000\000\000\040\000\377\000\000\004\000\002\000\352\140\000\000\000\200\000\000\000\001\137\220\377\377\377\377\000\000\000\000\000\000\000\175\120\000\000\000\000\000\000\010\000\000\020\000\000\000\002\000\010\000\101\101\000\000\377\377\377\377\377' > $temp2
printf '\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\067\067\067\067' >> $temp2
grib_check_key_equals $temp2 packingType grid_second_order_row_by_row
set +e
${tools_dir}/grib_get -p max $temp2 > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Invalid number of bits per value" $tempText

# Encoding
input=second_ord_rbr.grib1
${tools_dir}/grib_set -s scaleValuesBy=1.01 $input $temp1
${tools_dir}/grib_dump $temp1
grib_check_key_equals $temp1 packingType grid_second_order

# ECC-1986: GRIB1: Setting field values in second order packing
cat > $tempFilt<<EOF
  if (count==1) {
    # min = 19074.9, max = 20717.6
    assert( min < 20000 );
    set offsetValuesBy = 1000.0;
    assert( min > 20000 );
  }
EOF
input=lfpw.grib1
${tools_dir}/grib_filter $tempFilt $input

# Spatial differencing but no groups: decoding the values should fail with an error
# ----------------------------------------------------------------------------------
input=gen_ext_spd_2.grib
${tools_dir}/grib_set -s codedNumberOfGroups=0 $input $temp1
grib_check_key_equals $temp1 numberOfGroups,orderOfSPD '0 2'
${tools_dir}/grib_dump -j $temp1 > $tempText 2>&1
grep -q "Invalid orderOfSPD" $tempText
set +e
${tools_dir}/grib_get -p values $temp1 > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Decoding invalid" $tempText

# A failed read of the values (array read as a scalar) must not mark the cached values as decoded
cat > $tempFilt<<EOF
  print "[values:s]";
  assert( max > 360000 );
EOF
input=gen_ext.grib
${tools_dir}/grib_filter $tempFilt $input

# Invalid group lengths
# ----------------------
# With a width of 64 bits the group lengths are garbage (negative or huge)
input=gen_ext_spd_2.grib
${tools_dir}/grib_set -s widthOfLengths=64 $input $temp1
set +e
${tools_dir}/grib_get -p max $temp1 > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Invalid length" $tempText

# Local entries in table 5.0
# ---------------------------
latestOfficial=$( ${tools_dir}/grib_get -p tablesVersionLatestOfficial $ECCODES_SAMPLES_PATH/GRIB2.tmpl )
for drtn in 50001 50002; do
    ${tools_dir}/grib_set -r -s tablesVersion=$latestOfficial,dataRepresentationTemplateNumber=$drtn sample.grib2 $temp1
    ${tools_dir}/grib_dump -O -p section_5 $temp1 > $temp2
    grep -q "dataRepresentationTemplateNumber = $drtn .*Second order packing.*/5.0.table" $temp2
done

# ${tools_dir}/grib_set -r -s tablesVersion=$latestOfficial,dataRepresentationTemplateNumber=50001 sample.grib2 $temp1
# ${tools_dir}/grib_dump -O -p section_5 $temp1 > $temp2
# grep -q "dataRepresentationTemplateNumber = 50001 .*Second order packing.*/5.0.table" $temp2

# Boustrophedonic ordering: rows x columns must match the number of data points
# ------------------------------------------------------------------------------
${tools_dir}/grib_set -r -s packingType=grid_second_order sample.grib2 $temp1
${tools_dir}/grib_set -s boustrophedonic=1 $temp1 $temp2
grib_check_key_equals $temp2 Ni,Nj,numberOfDataPoints "16 31 496"
${tools_dir}/grib_get -p max $temp2 > $REDIRECT
${tools_dir}/grib_set -s boustrophedonic=1,Ni=17 $temp1 $temp2
grib_check_key_equals $temp2 Ni,Nj,numberOfDataPoints "17 31 496"
set +e
${tools_dir}/grib_get -p max $temp2 > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Grid description is wrong or inconsistent" $tempText
# Boustrophedonic ordering with no groups: decoding the values must fail
# ----------------------------------------------------------------------
${tools_dir}/grib_set -r -s packingType=grid_second_order sample.grib2 $temp1
${tools_dir}/grib_set -s boustrophedonicOrdering=1,numberOfGroups=0 $temp1 $temp2
grib_check_key_equals $temp2 numberOfGroups,numberOfPoints '0 496'
set +e
${tools_dir}/grib_get -p min,max $temp2 > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "boustrophedonic ordering error" $tempText
# Splitting of long groups
# ---------------------------
# One long constant run among short ones: the groups are split in successive passes and the
# pass which would give more than twice the initial number of groups (27) has to be discarded
vals=`awk 'BEGIN { for (r = 0; r < 27; r++) { n = (r == 13) ? 255 : 15; for (k = 0; k < n; k++) printf("%s%d", (c++ ? "," : ""), r % 2) } }'`
cat > $tempFilt<<EOF
 set Ni = 43; set Nj = 15;
 set bitsPerValue = 1;
 set values = { $vals };
 write;
EOF
for sample in GRIB1 GRIB2; do
    ${tools_dir}/grib_filter -o $temp2 $tempFilt $ECCODES_SAMPLES_PATH/$sample.tmpl
    ${tools_dir}/grib_set -r -s packingType=grid_second_order_no_SPD $temp2 $temp3
    grib_check_key_equals $temp3 packingType,numberOfGroups,widthOfLengths 'grid_second_order_no_SPD 41 5'
    ${tools_dir}/grib_compare -c data:n $temp2 $temp3
done

# Clean up
rm -f $temp_stat1 $temp_stat2
rm -f $temp1 $temp2 $temp3 $sec_ord_bmp
rm -f $tempFilt $tempText
