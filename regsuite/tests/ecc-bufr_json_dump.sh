#!/bin/sh

# DESCRIPTION: ECCODES: BUFR JSON dump output

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=json_dump
this_test=BUFR_json_dump
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID.dump

cd $my_data
for f in *.bufr; do
  # Every BUFR file in the DATA dir must have its
  # reference JSON dump in the REF dir
  ref=$my_ref/dump.$f.json
  $tools_dir/bufr_dump -js $f > $temp

  diff $ref $temp # >/dev/null
done

rm -f $temp
