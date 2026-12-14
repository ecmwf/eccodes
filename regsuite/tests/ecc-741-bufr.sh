#!/bin/sh

# DESCRIPTION: ECC-741: BUFR decode performance: add option to exclude some attributes

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-741
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

input=$data_dir/BUFR_json_flat_dump/ocea_133.bufr
${tools_dir}/bufr_dump -s skipExtraKeyAttributes=1 -jf $input > $temp
ref=$my_ref/ocea_133.bufr.SKIP_ATTRIBS.ref
diff $ref $temp


rm -f $temp
