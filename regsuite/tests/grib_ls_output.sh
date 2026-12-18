#!/bin/sh

# DESCRIPTION: grib_ls output: compare with previous
# DISABLED: deprecated test

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB_LS
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
ROOT=/var/tmp/masn/REGRESSION_TESTING/IFS_RUNS/fcst_v2.2.0

# Atmospheric
# -------------
my_data="$ROOT/:rd:lwda:g:gozk:20170301::"
if [ ! -d "$my_data" ]; then
  regsuite_skip "Test not run. Could not find data files from IFS Run"
fi
cd $my_data

${tools_dir}/grib_ls :0* > $temp
#ref=grib_ls.v2.2.0.output.txt
ref=$my_ref/grib_ls.v2.2.0.lwda.output.txt
diff $ref $temp > /dev/null

# Waves
# --------
my_data="$ROOT/:rd:lwwv:g:gozk:20170301::"
cd $my_data

${tools_dir}/grib_ls :0* > $temp
#ref=grib_ls.v2.2.0.output.txt
ref=$my_ref/grib_ls.v2.2.0.lwwv.output.txt
diff $ref $temp > /dev/null


rm -f $temp
