#!/bin/sh

# DESCRIPTION: : DWD grib2 to grib1 conversion (Cristiano Zanna)

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=DWD_grib2to1_conv
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempData=$TMPDIR/temp.test.${my_ID}.data
tempFilter=$TMPDIR/temp.test.${my_ID}.filt
cat > $tempFilter<<EOF
 switch (shortName,centre) {
  case "prmsl",78:
    set paramId=151;   #pid=260074 does not exist in grib1
    set stepUnits='h'; #Force hourly steps
    set edition=1;
    set subCentre=98;
    set table2Version=128;
    set indicatorOfParameter=151;
    set timeRangeIndicator = 0; #fcst product
    set stream=1052;
    if (step != 0 ) { set type="fc";}
    else { set type="an"; }
    set swapScanningY=1;
    write;
  case "z",78:
    set stepUnits='h'; #Force hourly steps
    set edition=1;
    set subCentre=98;
    set table2Version=128;
    set indicatorOfParameter=129;
    set timeRangeIndicator = 0; #fcst product
    set stream=1052;
    if (step != 0 ) { set type="fc";}
    else { set type="an"; }
    set swapScanningY=1;
    write;
  default:
    assert(0); #unexpected
 }
EOF

# Pressure reduced to MSL
# ------------------------
input=$my_data/HPXS89_EDZW.NO_DATA.grib2
${tools_dir}/grib_filter -o $tempData $tempFilter $input
${tools_dir}/grib_compare $my_ref/HPXS89_EDZW.NO_DATA.grib1 $tempData

# Geopotential
# ------------------------
input=$my_data/edzw.129.NO_DATA.grib2
${tools_dir}/grib_filter -o $tempData $tempFilter $input
${tools_dir}/grib_compare $my_ref/edzw.129.NO_DATA.grib1 $tempData

rm -f $tempData $tempFilter
