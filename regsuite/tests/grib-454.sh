#!/bin/sh

# DESCRIPTION: GRIB-454: Parameter 211015 does not have a GRIB2 representation
# DISABLED: ifsParam was removed

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GRIB-454
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample=$samples_dir/sh_sfc_grib2.tmpl
temp=$TMPDIR/temp.454.grib2

testp()
{
   ifs_param=$1
   expected=$2
   $tools_dir/grib_set -s type=4i,ifsParam=$ifs_param $sample $temp
   paramId=`$tools_dir/grib_get -p paramId $temp`
   [ "$paramId" = "$expected" ]
}

testp 210010 211010
testp 210011 211011
testp 210012 211012
testp 210013 211013
testp 210014 211014

# This is the one that failed
testp 210015 211015

testp 210016 211016
testp 210017 211017
testp 210018 211018
testp 210019 211019
testp 210020 211020
testp 210021 211021
testp 210022 211022
testp 210023 211023
testp 210024 211024
testp 210025 211025
testp 210026 211026
testp 210027 211027
testp 210031 211031
testp 210032 211032
testp 210033 211033
testp 210034 211034
testp 210035 211035
testp 210036 211036
testp 210037 211037
testp 210038 211038
testp 210039 211039
testp 210040 211040
testp 210041 211041
testp 210042 211042

# Clean up
rm -f $temp
