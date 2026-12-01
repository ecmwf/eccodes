#!/bin/sh

# DESCRIPTION: EFAS anoffset calculation

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB_EFAS_ANOFFSET
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

input=$my_data/dwd.fu.nodata.grib
${tools_dir}/grib_get -p dataDate,dataTime,stepRange,validityDate,validityTime,dateOfForecast,timeOfForecast,anoffset $input > $temp
diff $my_ref/dwd.fu.nodata.grib.ref $temp

input=$my_data/eud.fu.nodata.grib
${tools_dir}/grib_get -p dataDate,dataTime,stepRange,validityDate,validityTime,dateOfForecast,timeOfForecast,anoffset $input > $temp
diff $my_ref/eud.fu.nodata.grib.ref $temp

###
rm -f $temp
