#!/bin/sh

# DESCRIPTION: ECC-323: bufr_dump should fail if decoding fails

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-323
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/test.temp.${my_ID}

command_should_fail()
{
  all_args="$@"
  set +e
  ${tools_dir}/bufr_dump $all_args >/dev/null 2>&1
  status=$?
  set -e
  [ $status -ne 0 ]
}
command_should_pass()
{
  all_args="$@"
  ${tools_dir}/bufr_dump $all_args >/dev/null
}

#############################################
# A message which can be read but not unpacked
command_should_fail    $my_data/cannot_unpack.bufr
command_should_fail    $my_data/good+cannot_unpack.bufr
command_should_fail    $my_data/cannot_unpack+good.bufr

# A message which is unreadable
command_should_fail    $my_data/unreadable.no777.bufr
command_should_fail    $my_data/good+unreadable.bufr
command_should_fail    $my_data/unreadable+good.bufr

##############################################
#command_should_pass -f $my_data/cannot_unpack+good.bufr
#command_should_pass -f $my_data/unreadable+good.bufr

rm -f $temp
