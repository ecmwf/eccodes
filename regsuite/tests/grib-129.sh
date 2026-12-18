#!/bin/sh

# DESCRIPTION: GRIB-129 grib_compare misbehaving

# Always source the include script
. ./include

this_test=GRIB-129
temp=$TMPDIR/temp.$this_test


# Don't fail on errors.  The files we compare ARE different so expect grib_compare to
# exit with non-zero exit code
set +e

file1=$samples_dir/reduced_gg_pl_200_grib1.tmpl
file2=$samples_dir/reduced_gg_pl_256_grib1.tmpl

${tools_dir}/grib_compare $file1 $file2 > $temp
grep -q 'Passed array is too small' $temp >/dev/null

# ${tools_dir}/grib_compare $file1 $file2 | grep -q 'Passed array is too small'
if [ $? -eq 0 ]; then
	# Oops.  Grep found the offending text in the output
	echo "grib_compare produced error!"
	exit 1
fi
rm -f $temp
