#!/bin/sh

# DESCRIPTION: Compare generated netcdf with reference netcdf files
# REQUIRES: netcdf nccmp

# Always source the include script
. ./include


# Point to where the data is to be found and the reference files
my_data=${data_dir}/Grib2NetCdf
my_ref=${ref_dir}/Grib2NetCdf

this_test=Grib2NetCdf_Compare
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$this_test.grib
tempNetcdf=$TMPDIR/temp.$this_test.nc
edzwSample2=$TMPDIR/edzw.temp.$this_test.grib2

# IGNORE="--Attribute=calendar --warn=format"
IGNORE="--warn=format"
#if [ ! -z "$IGNORE" ]; then
#    echo
#    echo "Note: nccmp setting. Ignoring $IGNORE "
#    echo
#fi

# ------------------------------------------------------------------------------------
# See GRIB-401 regarding the file b1p9.grib
# See GRIB-403 regarding the file ss_mm_rd.grib
# See GRIB-414 and GRIB-402 re erai_20130301_an_fc.grib
# See GRIB-416 re test_dacl.grib
# See GRIB-428 re ope_ml.grb
grib_files="CO2_Mars_Retrieval.grib1 \
            CO2_Mars_Retrieval.grib2 \
            b1p9.grib \
            ss_mm_rd.grib \
            erai_20130301_an_fc.grib \
            test_dacl.grib \
            Data_For_NetCDF_1_field.grib1"

for gf in $grib_files; do
    ${tools_dir}/grib_to_netcdf -o ${tempNetcdf} $my_data/$gf > /dev/null
    ref_file=${my_ref}/${gf}.nc
    # Compare meta-data and variable values
    nccmp $IGNORE -f -d -m ${tempNetcdf} ${ref_file} 2>/dev/null
done

# Test a German grib2 file which does not have cfVarName
$tools_dir/grib_set -s centre=edzw $sample2 $edzwSample2
$tools_dir/grib_set -s paramId=502339 $edzwSample2 $temp
${tools_dir}/grib_to_netcdf -o $tempNetcdf $temp > /dev/null
# nccmp $IGNORE -f -d -m ${tempNetcdf} ${my_ref}/edzw.502339.nc 2>/dev/null

# GRIB-244 and GRIB-245: test a constant field grib2 file
sample2=$samples_dir/GRIB2.tmpl
${tools_dir}/grib_to_netcdf -o ${tempNetcdf} $sample2 > /dev/null
# nccmp $IGNORE -f -d -m ${tempNetcdf} ${my_ref}/GRIB2.tmpl.nc 2>/dev/null

# GRIB-291: check we can change the reference date
${tools_dir}/grib_to_netcdf -o ${tempNetcdf} -R 19390901 $sample2 > /dev/null
#nccmp $IGNORE -f -d -m ${tempNetcdf} ${my_ref}/GRIB2.tmpl.19390901.nc 2>/dev/null

# GRIB-419: time dimension is present even though specifying -I time and -T
${tools_dir}/grib_to_netcdf -I time -T -o ${tempNetcdf} $sample1  > /dev/null
nccmp $IGNORE -f -d -m ${tempNetcdf} ${my_ref}/GRIB1.tmpl.notime.nc 2>/dev/null

# ------------------------------------------------------------------------------------
rm -f ${tempNetcdf} ${temp} ${edzwSample2}
