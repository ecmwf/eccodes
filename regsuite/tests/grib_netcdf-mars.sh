#!/bin/sh

# DESCRIPTION: Compare generated netcdf with reference netcdf files from MARS
# REQUIRES: netcdf nccmp

# Always source the include script
. ./include


# Point to where the data is to be found and the reference files

this_test=Grib2NetCdf_MARS
my_data=${data_dir}/Grib2NetCdf/MARS
my_ref=${ref_dir}/Grib2NetCdf/MARS

tempDir=$TMPDIR/tempdir.test.${this_test}
tempNetcdf=$TMPDIR/temp.$this_test.nc

rm -rf "$tempDir"
mkdir -p $tempDir
cd $tempDir

#IGNORE="--Attribute=calendar --warn=format"
IGNORE="--warn=format"

for req in $my_data/*.req; do
    reqfilename=`basename $req`
    dataset=`echo $reqfilename | cut -d. -f1`
    
    #echo Retrieving $dataset
    #mars $req >/dev/null
    # output grib is called changeMyTarget
    gribFile=$my_data/$dataset.grib
    #mv changeMyTarget $gribFile
    
    # Convert
    ${tools_dir}/grib_to_netcdf -o $tempNetcdf $gribFile >/dev/null
    
    # Compare with reference file
    ref_nc=$my_ref/$dataset.nc
    nccmp $IGNORE -f -d -m $ref_nc ${tempNetcdf} 2>/dev/null
    rm -f $tempNetcdf
done

# Clean up
# --------------------
cd
rm -rf "$tempDir"
