#!/bin/sh
# Always source the include script
. ./include

# GRIB-189, GRIB-223, GRIB-248

# Point to where the data is to be found and the reference files
this_test=Longitudes
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

#set -x

temp=$TMPDIR/temp.data.out
rm -f $temp
cd ${my_data}

# Longitude going from -180 to 178.5
${tools_dir}/grib_get_data global.grb1 > $temp
diff $temp $my_ref/global.grb1.data    > /dev/null

# Longitude going from 180 to 178.5
${tools_dir}/grib_get_data c1.grib1 > $temp
diff $temp $my_ref/c1.grib1.data    > /dev/null

# Longitude going from 180 to 180. Should be right round globe
${tools_dir}/grib_get_data dragan.grb1 > $temp
diff $temp $my_ref/dragan.grb1.data    > /dev/null

${tools_dir}/grib_get_data HRES_ENS.grib2 > $temp
diff $temp $my_ref/HRES_ENS.grib2.data    > /dev/null

# Now the reduced latlon case
${tools_dir}/grib_get_data hlw.14 > $temp
diff $temp $my_ref/hlw.14.data    > /dev/null

# JPEG packing
${tools_dir}/grib_get_data fic.grib > $temp
diff $temp $my_ref/fic.data         > /dev/null


rm -f $temp
