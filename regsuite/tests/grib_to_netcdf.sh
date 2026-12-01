#!/bin/sh
# DESCRIPTION: tests for converting grib to netcdf
# REQUIRES: netcdf ncdump

# Always source the include script
. ./include


# Point to where the data is to be found and the reference files
this_test=Grib2NetCdf
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$this_test.grib
tempNetcdf=$TMPDIR/temp.$this_test.nc
tempText=$TMPDIR/temp.$this_test.txt
edzwSample2=$TMPDIR/edzw.temp.$this_test.grib2
ecmfSample1=$TMPDIR/ecmf.temp.$this_test.grib1
ecmfSample2=$TMPDIR/ecmf.temp.$this_test.grib2

# By default assume we have Dump and Comparator for Netcdf
have_ncdump=1
ncdump >/dev/null 2>&1 || { echo >&2 "No ncdump"; have_ncdump=1; }
# echo "have_ncdump=$have_ncdump"

# GRIB-495 NetCDF long_name length exceeded
# GRIB-626: CF checker warning about calendar
$tools_dir/grib_set -s paramId=215095 $sample1 $temp
${tools_dir}/grib_to_netcdf -o ${tempNetcdf} $temp > /dev/null
ncdump -h ${tempNetcdf} | grep -q "long_name.*Anthropogenic.*aerosol optical thickness at 532 nm"
ncdump -h ${tempNetcdf} | grep -q "time:calendar = \"gregorian\""

# GRIB-413: store command-line switches in output netcdf file
${tools_dir}/grib_to_netcdf -o ${tempNetcdf} -R 19390901 $sample2 > /dev/null
ncdump -h ${tempNetcdf} | grep -q ":history.*${tempNetcdf}.*19390901.*GRIB2.tmpl"


# GRIB-420: Should fail if several messages have the same validity time
# ---------------------------------------------------------------------------------------
# The eqvalid.grib file was created with the MARS request:
# retrieve,
#  target=eqvalid.grib,
#  grid=1/1,
#  type=fc,
#  step=0/24,
#  date=-1/-2
set +e
${tools_dir}/grib_to_netcdf -o ${tempNetcdf} ${my_data}/eqvalid.grib 2>/dev/null 1>&2
status=$?
set -e
if [ $status != 1 ]; then
   echo "ERROR: GRIB-420: grib_to_netcdf should have failed!" 1>&2
   exit 1
fi
# Now retry it this time ignoring the validity time
${tools_dir}/grib_to_netcdf -Itime -T -o ${tempNetcdf} ${my_data}/eqvalid.grib >/dev/null


# Mixed level types are not allowed
set +e
${tools_dir}/grib_to_netcdf -o ${tempNetcdf} ${my_data}/mixed_levels.grib2 2>/dev/null 1>&2
status=$?
set -e
if [ $status != 1 ]; then
   echo "ERROR: Mixed level types: grib_to_netcdf should have failed!" 1>&2
   exit 1
fi



# Check the variable names are like they used to be for MARS2Netcdf
# ---------------------------------------------------------------------------------------
testp()
{
   pid=$1
   sample=$2
   expected=$3  # The cf variable name
   ${tools_dir}/grib_set -s paramId=$pid $sample $temp
   ${tools_dir}/grib_to_netcdf -o ${tempNetcdf} $temp >/dev/null
   # ncdump will fail if we pass in a variable name not in the file
   ncdump -v$expected ${tempNetcdf} > /dev/null
}

$tools_dir/grib_set -s centre=ecmf $sample1 $ecmfSample1
$tools_dir/grib_set -s centre=ecmf $sample2 $ecmfSample2

# Check expected cf variable names
testp 228028 "$sample1"      fg10_3
testp 200049 "$ecmfSample1"  fgdiff10
testp 200166 "$ecmfSample1"  vdiff10
testp 228249 "$ecmfSample1"  si100
testp 200168 "$ecmfSample1"  ddiff2

testp 228246 "$ecmfSample1"  u100
testp 2      "$sample1"      vp
testp 2      "$ecmfSample1"  vp
testp 2      "$sample2"      vp
testp 2      "$ecmfSample2"  vp

testp 167    "$sample1"      t2m
testp 167    "$ecmfSample1"  t2m
testp 167    "$sample2"      t2m
testp 167    "$ecmfSample2"  t2m

# ---------------------------------------------------------------------------------------
# GRIB-437
input=${my_data}/tigge.grib2

# No unlimited dimension (have "time" and it's fixed)
${tools_dir}/grib_to_netcdf -o ${tempNetcdf} $input >/dev/null
ncdump ${tempNetcdf} > $temp
grep -q "time = 3 ;" $temp
grep -q "time = 933216, 938544, 933120 ;" $temp

# Make "time" unlimited
${tools_dir}/grib_to_netcdf -utime -o ${tempNetcdf} $input >/dev/null
ncdump ${tempNetcdf} > $temp
grep -q "time = UNLIMITED ; // (3 currently)" $temp
grep -q "time = 933216, 938544, 933120 ;" $temp

# No time dimension. Use "date" (fixed)
${tools_dir}/grib_to_netcdf -T -o ${tempNetcdf} $input >/dev/null
ncdump ${tempNetcdf} > $temp
grep -q "date = 2 ;" $temp
grep -q "step = 2 ;" $temp
grep -q "short u10(date, step, number, latitude, longitude) ;" $temp
grep -q "step = 96, 0 ;" $temp
grep -q "date = 38880, 39102 ;" $temp


# Dimension "date" is now unlimited
${tools_dir}/grib_to_netcdf -udate -T -o ${tempNetcdf} $input >/dev/null
ncdump ${tempNetcdf} > $temp
grep -q "date = UNLIMITED ; // (2 currently)" $temp
grep -q "step = 2 ;" $temp
grep -q "short u10(date, step, number, latitude, longitude) ;" $temp
grep -q "step = 96, 0 ;" $temp
grep -q "date = 38880, 39102 ;" $temp

# Ignore the time dimension. Make "type" unlimited
${tools_dir}/grib_to_netcdf -u type -Itime -o ${tempNetcdf} $input >/dev/null
ncdump ${tempNetcdf} > $temp
grep -q "number = 2 ;" $temp
grep -q "stream = 2 ;" $temp
grep -q "type = UNLIMITED ; // (3 currently)" $temp
grep -q "short u10(type, stream, number, latitude, longitude) ;" $temp
grep -q "number = 0, 42 ;" $temp
# For string-valued dimensions see ECC-725
grep -q "stream = [0-9]*, [0-9]* ;" $temp
grep -q "type = [0-9]*, [0-9]*, [0-9]* ;" $temp
#grep -q "type = 0, 0, 0 ;" $temp

# ECC-685:  Assertion on nearly constant GRIB
# -------------------------------------------
input=$my_data/msg01.ei_2009_173.128.grib
rm -f ${tempNetcdf}
${tools_dir}/grib_to_netcdf -o ${tempNetcdf} $input >/dev/null
ncdump -h ${tempNetcdf} >/dev/null


# Directory traversal and error handling
# ---------------------------------------
tempDir=$TMPDIR/temp.$this_test.dir
rm -rf $tempDir
mkdir -p $tempDir
mkdir -p $tempDir/subdir
cp $sample1 $tempDir/subdir
${tools_dir}/grib_to_netcdf -o $tempNetcdf $tempDir  > /dev/null
rm -f $tempNetcdf

chmod 0 $tempDir/subdir
set +e
${tools_dir}/grib_to_netcdf -o $tempNetcdf $tempDir > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "ECCODES ERROR.*opendir.*subdir (Permission denied)" $tempText

chmod 777 $tempDir/subdir
rm -rf $tempDir

# Clean up
rm -f $tempNetcdf $temp $edzwSample2 $ecmfSample1 $ecmfSample2 $tempText
