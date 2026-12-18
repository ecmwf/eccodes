#!/bin/sh

# DESCRIPTION: ECC-904: grib_get_data returns wrong lat-lons for sub-area of a reduced Gaussian grid
# REQUIRES: numdiff

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-904
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=temp.test.${my_ID}
tempDir=$TMPDIR/temp.test.${my_ID}.dir

# Temporary directory
rm -rf "$tempDir"
mkdir $tempDir
cd $tempDir

# mars << EOF  1>/dev/null
#     RETRIEVE,
#     CLASS      = OD,
#     TYPE       = FC,
#     STREAM     = OPER,
#     EXPVER     = 0001,
#     REPRES     = GG,
#     LEVTYPE    = SFC,
#     PARAM      = 167.128,
#     DATE       = 20190308,
#     TIME       = 0000,
#     STEP       = 0,
#     DOMAIN     = G,
#     TARGET     = "2t_20190308_00_I2_area_O1280.grib",
#     RESOL      = AUTO,
#     AREA       = 58/-130/25/-60,
#     GRID       = O1280
# EOF

ref=$my_ref/grib_get_data.txt
infile=$my_data/2t_20190308_00_I2_area_O1280.grib
${tools_dir}/grib_get_data $infile > $temp
numdiff $ref $temp >/dev/null


# Clean up
cd
rm -fr $tempDir
