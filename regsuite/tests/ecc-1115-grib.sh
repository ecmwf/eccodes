#!/bin/sh

# DESCRIPTION: ECC-1115: GRIB: Add new keys to get the proj strings for a grid

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1115
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

check_it_fails()
{
    _input=$1

    set +e
    $tools_dir/grib_get -p projString $_input 2>/dev/null
    status=$?
    set -e
    [ $status -ne 0 ]

    set +e
    $tools_dir/grib_get -p projSourceString $_input 2>/dev/null
    status=$?
    set -e
    [ $status -ne 0 ]
}

# Mercator
input=${data_dir}/ECC-1114/mercator.t.grib2
grib_check_key_equals $input projSourceString "EPSG:4326"
grib_check_key_equals $input projString "+proj=merc +lat_ts=14.000000 +lat_0=0 +lon_0=0 +x_0=0 +y_0=0 +R=6371229.000000"

# Lambert azimuthal equal area
input=${data_dir}/ECC-886/output.efas.grib2
grib_check_key_equals $input projSourceString "EPSG:4326"
grib_check_key_equals $input projTargetString "+proj=laea +lon_0=10.000000 +lat_0=52.000000 +R=6367470.000000"

# Lambert conformal conic
input=${data_dir}/LambertConformal/oblate.belgium.grib2
grib_check_key_equals $input projSourceString "EPSG:4326"
grib_check_key_equals $input projString \
    "+proj=lcc +lon_0=4.359000 +lat_0=49.833000 +lat_1=49.833000 +lat_2=51.167000 +a=6378160.000000 +b=6356775.000000"

# Polar stereographic
input=${data_dir}/GRIB-574/CMC_hrdps_east_TMP_TGL_2_ps2.5km_2014081512_P000-00.grib2
grib_check_key_equals $input projSourceString "EPSG:4326"
grib_check_key_equals $input projString "+proj=stere +lat_ts=60.000000 +lat_0=90 +lon_0=280.000000 +k_0=1 +x_0=0 +y_0=0 +R=6371229.000000"

# Non-projected grids
# -------------------------------------------
input=$samples_dir/GRIB1.tmpl
grib_check_key_equals $input projString "+proj=longlat +datum=WGS84 +no_defs +type=crs"
input=$samples_dir/GRIB2.tmpl
grib_check_key_equals $input projString "+proj=longlat +datum=WGS84 +no_defs +type=crs"
input=$samples_dir/reduced_gg_pl_64_grib1.tmpl
grib_check_key_equals $input projString "+proj=longlat +datum=WGS84 +no_defs +type=crs"
input=$samples_dir/reduced_ll_sfc_grib1.tmpl
grib_check_key_equals $input projString "+proj=longlat +datum=WGS84 +no_defs +type=crs"


# Check JSON mode grib_ls too
$tools_dir/grib_ls -j -p projSourceString $samples_dir/sh_ml_grib2.tmpl > $temp
grep -q '"projSourceString": "not_found"' $temp


# Make sure it fails for non-projected grids
# -------------------------------------------
check_it_fails $samples_dir/sh_ml_grib2.tmpl            # spherical harmonics


rm -f $temp
