#!/bin/sh
# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_data=${data_dir}/md5
my_ref=${ref_dir}/md5

test_md5()
{
	file=$samples_dir/$1
	expected=$2
	
	result=`${tools_dir}/grib_get -p md5GridSection:s $file`
	[ "$result" = "$expected" ]
}

############################################################################################
# GRIB edition 1
test_md5 "sh_sfc_grib1.tmpl"        "5b68b3d2c6e834fd501a123391b6b8a2"
test_md5 "sh_pl_grib1.tmpl"         "5b68b3d2c6e834fd501a123391b6b8a2"
test_md5 "gg_sfc_grib1.tmpl"        "97451fbe92a77bdeb4582fadc9b65e9d"

# GRIB edition 2
test_md5 "sh_sfc_grib2.tmpl"        "b10d32ebf4f91e52df0fc5d1deb57c3d"
test_md5 "rotated_ll_pl_grib2.tmpl" "775bd4622d6becca2d2da9e308c97a7d"
test_md5 "gg_sfc_grib2.tmpl"        "a63333bd3cb80563e66907bb66d82cda"
