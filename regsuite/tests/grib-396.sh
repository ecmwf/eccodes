#!/bin/sh

# DESCRIPTION: GRIB-396 grib_get_data printing longitudes larger than 360
# DISABLED: fails, to be fixed

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GRIB-396
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=${TMPDIR}/grib-396.temp.data
samples_ref=${my_ref}/samples

cd ${samples_ref}
for f in *.data; do
   # f is the reference file
   base=`echo $f | sed -e "s/\.data$//"`
   the_sample=${samples_dir}/$base
   [ -f "$the_sample" ]
   
   ${tools_dir}/grib_get_data $the_sample > $temp
   # realpath $f
   diff $f $temp  >/dev/null
done

# Do some test data files for the mars retrieval
# in the bug
cd ${my_data}
other_ref=${my_ref}/other
for f in *; do
   ${tools_dir}/grib_get_data $f > $temp
   f_ref=${other_ref}/$f.data
   diff $temp ${f_ref} >/dev/null
done

rm -f $temp
