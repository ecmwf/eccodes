#!/bin/sh

# DESCRIPTION: ECC-BUFR-CRASH: library should never abort encountering invalid bufr

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-BUFR-CRASH
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

# 244 = Message invalid


cd $my_data
for bufr in *; do

   # On some BUFRs, even bufr_ls would crash e.g. ECC-405.
   # bufr_ls can encounter unreadable messages but should still
   # continue with exit status 0
   set +e
   ${tools_dir}/bufr_ls $bufr > /dev/null 2>&1
   status=$?
   set -e
   if [ $status = 0 -o $status = 244 ]; then
      echo "OK bufr_ls. Got $status, a known exit code" > $temp
   else
      echo "Error bufr_ls: file=$bufr, exit code=$status"
      exit 1
   fi

   set +e
   ${tools_dir}/bufr_dump $bufr > /dev/null 2>&1
   status=$?
   set -e
   if [ $status = 1 -o $status = 243 -o $status = 219 -o $status = 254 -o $status = 252 ]; then
      echo "OK bufr_dump. Got $status, a known exit code" > $temp
   else
      echo "Error bufr_dump: file=$bufr, exit code=$status"
      exit 1
   fi
   
   set +e
   ${tools_dir}/bufr_dump -p $bufr > /dev/null 2>&1
   status=$?
   set -e
   if [ $status = 1 -o $status = 243 -o $status = 219 -o $status = 254 -o $status = 252 ]; then
      echo "OK bufr_dump -p. Got $status, a known exit code" > $temp
   else
      echo "Error bufr_dump -p: file=$bufr, exit code=$status"
      exit 1
   fi
done


rm -f $temp
