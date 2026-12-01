#!/bin/sh

# DESCRIPTION: ECCODES: bufr_ls output

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ecc-bufr_ls
my_data=${data_dir}/BUFR_json_flat_dump
my_ref=${ref_dir}/BUFR_bufr_ls

temp=$TMPDIR/temp.$my_ID.txt

ref=$my_ref/reference.v2.7.3.bufr_ls.txt
cd $my_data
rm -f $temp
# Process the files in the order of the reference (the order of a glob depends on the locale)
files=`sed -n '/^[^ ]*\.bufr$/p' $ref`
[ "`ls *.bufr | LC_ALL=C sort`" = "`echo "$files" | LC_ALL=C sort`" ]
for f in $files; do
  $tools_dir/bufr_ls $f >> $temp
done
diff $ref $temp >/dev/null

rm -f $temp
