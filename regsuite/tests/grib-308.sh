#!/bin/sh

# DESCRIPTION: GRIB-308 grib_filter: Ability to print integer keys using a print format specifier

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GRIB-308
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp_filter=$TMPDIR/temp.$this_test.filter

cat > $temp_filter <<EOF
print "edition=[edition%.3d], level=[level%5ld]";
EOF

result=`${tools_dir}/grib_filter $temp_filter $samples_dir/GRIB1.tmpl`
[ "$result" = "edition=001, level=  500" ]

rm -f $temp_filter

