#!/bin/sh

# Always source the include script
. ./include

# DESCRIPTION: tigge key recognition related to GRIB-531
# DISABLED: deprecated test

# Point to where the data is to be found and the reference files
this_test=tigge_recognition
my_data=${data_dir}/Tigge
my_ref=${ref_dir}/Tigge

temp=$TMPDIR/temp.$this_test.tigge.out
rm -f $temp

TIGGE_ROOT=/vol/marsdev/mars_grib2/workdir/class
KEYS="-P paramId,shortName,units,name -m"

for type in cf fc pf; do
   # TIGGE_DIR=${TIGGE_ROOT}/ti/expver/prod/levtype/sfc/type/$type
   TIGGE_DIR=/var/tmp/masn/DATA/MARSDEV_TIGGE/$type
   #echo "Using copied tigge dir: $TIGGE_DIR ..."
   if [ -d "$TIGGE_DIR" ]; then
      ${tools_dir}/grib_get $KEYS ${TIGGE_DIR}/data.[0-9]  > $temp
      diff ${my_ref}/ti/expver/prod/levtype/sfc/type/$type/grib_ls.$type.ref $temp > /dev/null
   fi
done

rm -f $temp

