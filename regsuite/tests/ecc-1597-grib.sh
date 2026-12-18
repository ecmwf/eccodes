#!/bin/sh

# DESCRIPTION: ECC-1597: GRIB2: Make several GRIB2 encodings legacy
# DISABLED: fails since ECC-2092

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1597
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

check_set_paramId_fails()
{
    pid=$1
    set +e
    ${tools_dir}/grib_set -s paramId=$pid $sample2 $temp >& /dev/null
    status=$?
    set -e
    [ $status -ne 0 ]
}

# ---------------------
PID=228080
${tools_dir}/grib_set -s stepType=accum,localTablesVersion=1,discipline=2,parameterCategory=0,parameterNumber=192 $sample2 $temp
grib_check_key_equals $temp paramId,shortName "$PID aco2nee"
check_set_paramId_fails $PID

# ---------------------
PID=228081
${tools_dir}/grib_set -s stepType=accum,localTablesVersion=1,discipline=2,parameterCategory=0,parameterNumber=193 $sample2 $temp
grib_check_key_equals $temp paramId,shortName "$PID aco2gpp"
check_set_paramId_fails $PID

# ---------------------
PID=228082
${tools_dir}/grib_set -s stepType=accum,localTablesVersion=1,discipline=2,parameterCategory=0,parameterNumber=194 $sample2 $temp
grib_check_key_equals $temp paramId,shortName "$PID aco2rec"
check_set_paramId_fails $PID

# ---------------------
PID=228083
${tools_dir}/grib_set -s localTablesVersion=1,discipline=2,parameterCategory=0,parameterNumber=195 $sample2 $temp
grib_check_key_equals $temp paramId,shortName "$PID fco2nee"
check_set_paramId_fails $PID

# ---------------------
PID=228084
${tools_dir}/grib_set -s localTablesVersion=1,discipline=2,parameterCategory=0,parameterNumber=197 $sample2 $temp
grib_check_key_equals $temp paramId,shortName "$PID fco2gpp"
check_set_paramId_fails $PID

# ---------------------
PID=228085
${tools_dir}/grib_set -s localTablesVersion=1,discipline=2,parameterCategory=0,parameterNumber=196 $sample2 $temp
grib_check_key_equals $temp paramId,shortName "$PID fco2rec"
check_set_paramId_fails $PID


rm -f $temp
