#!/bin/sh

# DESCRIPTION: GRIB-537: Support access to environment variables within definition files

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=537
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
sample=$samples_dir/GRIB1.tmpl

# Try accessing a key that depends on env var being defined
# This was a related issue GRIB-472

env_var=ECCODES_GRIBEX_BOUSTROPHEDONIC


# If no env. var, then it should default to zero
unset $env_var
keyname=GRIBEX_boustrophedonic

res=`${tools_dir}/grib_get -f -p $keyname $sample`
[ "$res" = "0" ]

# Setting it to zero is the same as not having it
export $env_var=0
res=`${tools_dir}/grib_get -f -p $keyname $sample`
[ "$res" = "0" ]

# Set it to 1 to 'enable' this feature
export $env_var=1
res=`${tools_dir}/grib_get -f -p $keyname $sample`
[ "$res" = "1" ]

# Any old string will work
export $env_var=voila
res=`${tools_dir}/grib_get -f -p $keyname $sample`
[ "$res" = "voila" ]

