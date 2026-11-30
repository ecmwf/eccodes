#!/bin/sh

# DESCRIPTION: GRIB-302 Valgrind: errors on grib_dump -D

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GribDump
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

# Don't fail on errors.  When grep succeeds we have a failure!
set +e

files="GRIB1.tmpl \
GRIB2.tmpl \
reduced_ll_sfc_grib2.tmpl sh_ml_grib1.tmpl \
reduced_gg_pl_160_grib2.tmpl \
polar_stereographic_sfc_grib1.tmpl \
polar_stereographic_pl_grib1.tmpl \
rotated_ll_pl_grib1.tmpl \
regular_ll_sfc_grib2.tmpl \
gg_sfc_grib1.tmpl"

for f in `echo $files`; do
	file=$samples_dir/$f
	${tools_dir}/grib_dump -D $file 2>&1 | grep -q 'Passed array is too small'
	if [ $? -eq 0 ]; then
		# grep found the offending text in the output
		echo "grib_dump -D produced error on '$file'"
		exit 1
	fi
done

