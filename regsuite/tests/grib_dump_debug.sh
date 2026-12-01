#!/bin/sh

# DESCRIPTION: GRIB_DUMP_DEBUG: Check output of grib_dump -Dat
# DISABLED: disabled in the original regression suite

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=GRIB_DUMP_DEBUG
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

files="
  $samples_dir/GRIB1.tmpl
  $samples_dir/GRIB2.tmpl"

for f in $files; do
    b=$(basename $f)
    echo "Checking $b ..."
    ref=$my_ref/dump.$b.ref
    # Note: We have to strip out the file path
    #       also the version of the library which keeps changing
    ${tools_dir}/grib_dump -Dat $f |\
        grep -v -e 'tablesVersionLatest' -e 'tablesVersion = ' -e 'library_version' -e '\*\* FILE: ' > $temp
    # cp $temp $ref
    diff $ref $temp
done


# Clean up
rm -f $temp
