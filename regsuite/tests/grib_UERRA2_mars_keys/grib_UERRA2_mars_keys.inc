#!/bin/sh
# Test body, run in parts by the scripts part*.sh in this directory

# DESCRIPTION: UERRA ( set 2 )  mars keys

# Always source the include script
. ./include

set -u

# Point to where the data is to be found and the reference files
my_ID=UERRA2_mars_keys
this_test=UERRA2
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
temp=$TMPDIR/temp.test.${my_ID}

cd $my_data
for file in $(regsuite_part *); do
  # Note: we changed the MARS key order so difficult to compare
  #       ecCodes v2.23.0 grib_ls -m keys with v2.25.0
  # Just do the parameter recognition for now
  ${tools_dir}/grib_ls -p shortName,paramId,origin $file > $temp
  ref=$my_ref/$file.ls
  diff $ref $temp
done

rm -f $temp
