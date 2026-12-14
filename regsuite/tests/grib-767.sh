#!/bin/sh

# DESCRIPTION: GRIB-767: hl levtype for Uerra

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=767
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

#temp=$TMPDIR/temp.${this_test}.grib
files="
an.10si.10.fp.grib2
an.t.fp.grib2
an.u.fp.grib2
fc.10si.10.fp.grib2
fc.clwc.fp.grib2
fc.v.fp.grib2
fc.u.fp.grib2
fc.q.fp.grib2
fc.pres.fp.grib2
uerra.10u.grib2
uerra.10v.grib2
uerra.2t.grib2
"

for f in $files; do
  grib_check_key_equals ${my_data}/$f typeOfFirstFixedSurface:i 103
done

# level == 10
grib_check_key_equals ${my_data}/an.10si.10.fp.grib2 "level,levtype" "10 sfc"
grib_check_key_equals ${my_data}/fc.10si.10.fp.grib2 "level,levtype" "10 sfc"
grib_check_key_equals ${my_data}/uerra.10u.grib2     "level,levtype" "10 sfc"
grib_check_key_equals ${my_data}/uerra.10v.grib2     "level,levtype" "10 sfc"
grib_check_key_equals ${my_data}/uerra.2t.grib2      "level,levtype" "2 sfc"

# level > 10
grib_check_key_equals ${my_data}/an.t.fp.grib2       "level,levtype" "15 hl"
grib_check_key_equals ${my_data}/an.u.fp.grib2       "level,levtype" "15 hl"
grib_check_key_equals ${my_data}/fc.clwc.fp.grib2    "level,levtype" "15 hl"
grib_check_key_equals ${my_data}/fc.pres.fp.grib2    "level,levtype" "15 hl"
grib_check_key_equals ${my_data}/fc.q.fp.grib2       "level,levtype" "15 hl"
grib_check_key_equals ${my_data}/fc.u.fp.grib2       "level,levtype" "15 hl"
grib_check_key_equals ${my_data}/fc.v.fp.grib2       "level,levtype" "15 hl"


#rm -f $temp
