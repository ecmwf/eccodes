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

grib1=${data_dir}/regular_latlon_surface.grib1
grib2=${data_dir}/regular_latlon_surface.grib2
infile=${data_dir}/reduced_gaussian_model_level.grib1
outfile=${data_dir}/with_bitmap.grib1
outfile1=${data_dir}/without_bitmap.grib1
temp1=out.bmp.grib1
temp2=out.bmp.grib2
tempData1=out.bmp.grib1.data
tempData2=out.bmp.grib2.data
tempRules=bitmap.rules
tempRef=grib_bitmap.ref
tempOut=grib_bitmap.txt

rm -f $outfile

echo "Test: Add a bitmap..."
# ---------------------------
${tools_dir}/grib_set -s bitmapPresent=1 $infile $outfile >$REDIRECT

${tools_dir}/grib_dump -s missingValue=9999 $infile  | grep -v FILE > $infile.dump
${tools_dir}/grib_dump -s missingValue=9999 $outfile | grep -v FILE > $outfile.dump

grib_check_key_equals $outfile section1Flags,section3Length '192 772'

if [ $ECCODES_ON_WINDOWS -eq 0 ]; then
    # There are some minute floating point differences on Windows
    # so the diff would not work there
    diff $outfile.dump ${data_dir}/bitmap.diff
    diff $infile.dump ${data_dir}/no_bitmap.diff
fi

${tools_dir}/grib_dump -O -p bitmap $outfile | grep -v FILE > $outfile.dump
cat > $tempRef <<EOF
963-1728  bitmap = 766 {
   ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, 
   ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, 
   ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, 
   ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, 
   ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, 
   ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, ff, 
   ff, ff, ff, ff
   ... 665 more values
} # g1bitmap bitmap 
EOF
diff $tempRef $outfile.dump

rm -f $infile.dump $outfile.dump $tempRef


echo "Test: Remove the bitmap..."
# --------------------------------
${tools_dir}/grib_set -s bitmapPresent=0 $outfile $outfile1 >$REDIRECT

${tools_dir}/grib_dump -s missingValue=9999 $outfile1 | grep -v FILE > $outfile1.dump
${tools_dir}/grib_dump -s missingValue=9999 $outfile  | grep -v FILE > $outfile.dump

if [ $ECCODES_ON_WINDOWS -eq 0 ]; then
    diff $outfile1.dump ${data_dir}/no_bitmap.diff
fi

rm -f $outfile1 $outfile1.dump $outfile $outfile.dump


cat > $tempRules<<EOF
 set bitmapPresent = 1;
 set missingValue = 1111;
 set Ni = 6;
 set Nj = 2;
 set iDirectionIncrementGiven = 0;
 set jDirectionIncrementGiven = 0;
 set iDirectionIncrement = MISSING;
 set jDirectionIncrement = MISSING;
 set values={1,2,3,4,5,6,7,1111,1111,8,9,10};
 write;
EOF

${tools_dir}/grib_filter -o $temp1 $tempRules $grib1
${tools_dir}/grib_filter -o $temp2 $tempRules $grib2

grib_check_key_equals $temp1 isMessageValid 1
grib_check_key_equals $temp2 isMessageValid 1

if [ $HAVE_GEOGRAPHY -eq 1 ]; then
  ${tools_dir}/grib_get_data -m missing $temp1 > $tempData1
  ${tools_dir}/grib_get_data -m missing $temp2 > $tempData2

  diff $tempData1 $tempData2
  rm -f $tempData1 $tempData2
fi

echo "Test: ECC-1233: Allow printing of 'byte' keys e.g., bitmap, section paddings..."
# -------------------------------------------------------------------------------------
cat > $tempRules<<EOF
 print " bitmap=[bitmap]";
 print " padding_local1_1=[padding_local1_1]";
EOF
${tools_dir}/grib_filter $tempRules $temp1 > $tempData1
cat $tempData1
cat > $tempRef <<EOF
 bitmap=fe70
 padding_local1_1=00
EOF
diff $tempRef $tempData1
rm -f  $tempData1 $temp1 $tempRules $tempRef


# Secondary bitmap
grib2_sample=$ECCODES_SAMPLES_PATH/GRIB2.tmpl
${tools_dir}/grib_set -s bitMapIndicator=254 $grib2_sample $tempData1
set +e
${tools_dir}/grib_dump -O $tempData1 > $tempOut 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "missing bitmap" $tempOut


# Bitmap too small for the number of data points
${tools_dir}/grib_set -s bitmapPresent=1 $grib2_sample $tempData1
${tools_dir}/grib_set -s numberOfDataPoints=100000 $tempData1 $tempData2
set +e
${tools_dir}/grib_get_data $tempData2 > $tempOut 2>&1
status=$?
set -e
[ $status -ne 0 ]
if [ "${HAVE_ECKIT_GEO:-0}" -ne 1 ] || [ "${ECCODES_ECKIT_GEO:-0}" -eq 0 ]; then
    # ecCodes native geoiterator (eckit::geo reports the error with its own message)
    grep -q "bits are needed (corrupt message)" $tempOut
fi


# bitmap as string
cat > $tempRules<<EOF
  print "[bitmap:s]";
EOF
${tools_dir}/grib_filter $tempRules $data_dir/boustrophedonic.grib1 > $REDIRECT
${tools_dir}/grib_filter $tempRules $data_dir/missing_field.grib1 > $REDIRECT
${tools_dir}/grib_filter $tempRules $data_dir/reduced_latlon_surface.grib2 > $REDIRECT

# Decoding the values of a GRIB1 missing field (data_dummy_field) should not change the message
cat > $tempRules<<EOF
  print "[values]";
  write;
EOF
${tools_dir}/grib_filter -o $tempData1 $tempRules $data_dir/missing_field.grib1 > $REDIRECT
cmp $data_dir/missing_field.grib1 $tempData1
# All the points of a missing field are missing
if [ $HAVE_GEOGRAPHY -eq 1 ]; then
    [ `${tools_dir}/grib_get_data $data_dir/missing_field.grib1 | wc -l` -eq 1 ]
    [ `${tools_dir}/grib_get_data -m XX $data_dir/missing_field.grib1 | grep -c XX` -eq 29040 ]
fi

# ECC-1858: grid_complex_spatial_differencing
# Optimize binary_scale_factor, decimal_scale_factor by default
# ----------------------------------------------------------
# Repack

in=${data_dir}/grid_complex_spatial_differencing.grib2
in_with_bitmap=${data_dir}/temp_grid_complex_spatial_differencing_bitmap.grib2
in_no_bitmap=${data_dir}/temp_grid_complex_spatial_differencing_no_bitmap.grib2

${tools_dir}/grib_set -s bitmapPresent=1 $in $in_with_bitmap 
${tools_dir}/grib_set -s bitmapPresent=0 $in $in_no_bitmap

# No bitmap
# Repack
${tools_dir}/grib_copy -r $in_no_bitmap $temp2
stats=`${tools_dir}/grib_get -F%.2f -p max,min,avg $temp2`
[ "$stats" = '549.61 11.61 203.28'  ]

# Rescale
${tools_dir}/grib_set -s scaleValuesBy=0.001 $in_no_bitmap $temp2
stats=`${tools_dir}/grib_get -F%.4f -p max,min,avg $temp2`
[ "$stats" = '0.5496 0.0116 0.2033'  ]

# BitsPerValue=16
# If required bits and wanted bits are not the same, use an extra bit (see code)
${tools_dir}/grib_set -s setBitsPerValue=15 $in_no_bitmap $temp2
stats=`${tools_dir}/grib_get -F%.2f -p max,min,avg $temp2`
[ "$stats" = '549.61 11.61 203.28'  ]
grib_check_key_equals $temp2 bitsPerValue 16

# BitsPerValue=24 (see comment above)
${tools_dir}/grib_set -s setBitsPerValue=23 $in_no_bitmap $temp2
stats=`${tools_dir}/grib_get -F%.2f -p max,min,avg $temp2`
[ "$stats" = '549.61 11.61 203.28'  ]
grib_check_key_equals $temp2 bitsPerValue 24

# Change packing type
${tools_dir}/grib_set -r -s packingType=grid_simple $in_no_bitmap $temp2
stats=`${tools_dir}/grib_get -F%.2f -p max,min,avg $temp2`
[ "$stats" = '549.61 11.61 203.28'  ]

tempSimple=temp.grib_bitmap.simple.grib
${tools_dir}/grib_set -r -s packingType=grid_complex_spatial_differencing $temp2 $tempSimple
stats=`${tools_dir}/grib_get -F%.2f -p max,min,avg $temp2`
[ "$stats" = '549.61 11.61 203.28'  ]

# With bitmap
# Repack
${tools_dir}/grib_copy -r $in_with_bitmap $temp2
stats=`${tools_dir}/grib_get -F%.2f -p max,min,avg $temp2`
[ "$stats" = '549.61 11.61 203.28'  ]

# Rescale
${tools_dir}/grib_set -s scaleValuesBy=0.001 $in_with_bitmap $temp2
stats=`${tools_dir}/grib_get -F%.4f -p max,min,avg $temp2`
[ "$stats" = '0.5496 0.0116 0.2033'  ]

# BitsPerValue=16 (see comment above)
${tools_dir}/grib_set -s setBitsPerValue=15 $in_with_bitmap $temp2
stats=`${tools_dir}/grib_get -F%.2f -p max,min,avg $temp2`
[ "$stats" = '549.61 11.61 203.28'  ]
grib_check_key_equals $temp2 bitsPerValue 16

# BitsPerValue=24 (see comment above)
${tools_dir}/grib_set -s setBitsPerValue=23 $in_with_bitmap $temp2
stats=`${tools_dir}/grib_get -F%.2f -p max,min,avg $temp2`
[ "$stats" = '549.61 11.61 203.28'  ]
grib_check_key_equals $temp2 bitsPerValue 24

# Change packing type
${tools_dir}/grib_set -r -s packingType=grid_simple $in_with_bitmap $temp2
stats=`${tools_dir}/grib_get -F%.2f -p max,min,avg $temp2`
[ "$stats" = '549.61 11.61 203.28'  ]

${tools_dir}/grib_set -r -s packingType=grid_complex_spatial_differencing $temp2 $tempSimple
stats=`${tools_dir}/grib_get -F%.2f -p max,min,avg $temp2`
[ "$stats" = '549.61 11.61 203.28'  ]

# ECC-1968
# ---------
in=${data_dir}/grid_complex_spatial_differencing.grib2
${tools_dir}/grib_set -s setBitsPerValue=28 $in $temp2
grib_check_key_equals $temp2 bitsPerValue 24 # Update this once wgrib2 fixes this bug

# Clean up for ECC-1858
rm -f $in_with_bitmap $in_no_bitmap
rm -f $tempSimple

# ----------------------------------------------------------

echo "Test: Invalid message with a bitmap section length of zero..."
# -------------------------------------------------------------------
# Decoding must not abort. Overwrite section3Length (3 octets) and section6Length (4 octets)
${tools_dir}/grib_set -s bitmapPresent=1 $ECCODES_SAMPLES_PATH/GRIB1.tmpl $temp1
${tools_dir}/grib_set -s bitmapPresent=1 $ECCODES_SAMPLES_PATH/GRIB2.tmpl $temp2
offset1=`${tools_dir}/grib_get -p offsetSection3 $temp1`
offset2=`${tools_dir}/grib_get -p offsetSection6 $temp2`

head -c $offset1 $temp1 > $tempData1
printf '\0\0\0' >> $tempData1
tail -c +`expr $offset1 + 4` $temp1 >> $tempData1

head -c $offset2 $temp2 > $tempData2
printf '\0\0\0\0' >> $tempData2
tail -c +`expr $offset2 + 5` $temp2 >> $tempData2

${tools_dir}/grib_get -M -p bitmapPresent $tempData1 > $tempOut 2>&1
grep -q "Invalid size 0 found for section_3" $tempOut
${tools_dir}/grib_get -M -p bitmapPresent $tempData2 > $tempOut 2>&1
grep -q "Invalid size 0 found for section_6" $tempOut
# Bitmap smaller than the number of points (field without a geoiterator)
# ----------------------------------------------------------
if [ $HAVE_GEOGRAPHY -eq 1 ]; then
  ${tools_dir}/grib_set -s bitmapPresent=1 $ECCODES_SAMPLES_PATH/sh_ml_grib1.tmpl $temp1
  set +e
  ${tools_dir}/grib_get_data $temp1 > $tempOut 2>&1
  status=$?
  set -e
  [ $status -ne 0 ]
  grep -q "Wrong bitmap size" $tempOut
fi

# GRIB1 second-order field whose bitmap has more bits set (24) than there are coded values (22)
printf '\107\122\111\102\000\000\156\001\000\000\034\003\142\000\377\300\202\001\000\000\002\001\001\000\000\000\000\000\000\000\000\000\025\000\000\000\000\000\040\000\377\000\000\010\000\003\000\000\000\000\000\000\200\000\000' > $tempData1
printf '\000\000\000\000\003\350\003\350\000\000\000\000\000\000\000\012\010\000\000\377\377\377\000\000\000\034\120\000\000\101\020\000\000\010\000\000\034\000\000\000\001\000\000\000\010\010\000\000\000\026\007\067\067\067\067' >> $tempData1
set +e
${tools_dir}/grib_get -p max $tempData1 > $tempOut 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "too few coded values for the bitmap: codedValues contains 22 value(s)" $tempOut

# Clean up
rm -f  $tempData1 $tempData2 $temp1 $temp2 $tempRules $tempOut
