#!/bin/sh
# DESCRIPTION: python/example py_bufr_copy_data
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_bufr_copy_data
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


export ECCODES_DIR=$WORK

$PYTHON_EXEC --version

data_dir="${data_dir}/py_examples/data"

label="bufr_copy_data_py"
TEMP=$TMPDIR/$label.out.bufr
REF=$TMPDIR/$label.compare.log.ref
MYLOG=$TMPDIR/$label.compare.log

rm -f ${TEMP} ${REF} ${MYLOG}

cat > ${REF} <<EOF
== 1 == DIFFERENCE == Different size for "unexpandedDescriptors"  [43]  [28]
== 1 == DIFFERENCE == [#2#icaoLocationIndicator] not found in 2nd field
== 1 == DIFFERENCE == [#2#stationType] not found in 2nd field
== 1 == DIFFERENCE == [#2#year] not found in 2nd field
== 1 == DIFFERENCE == [#2#month] not found in 2nd field
== 1 == DIFFERENCE == [#2#day] not found in 2nd field
== 1 == DIFFERENCE == [#2#hour] not found in 2nd field
== 1 == DIFFERENCE == [#2#minute] not found in 2nd field
== 1 == DIFFERENCE == [#2#latitude] not found in 2nd field
== 1 == DIFFERENCE == [#2#longitude] not found in 2nd field
== 1 == DIFFERENCE == [#2#heightOfStation] not found in 2nd field
== 1 == DIFFERENCE == [#4#heightAboveStation] not found in 2nd field
== 1 == DIFFERENCE == [#2#windDirection] not found in 2nd field
== 1 == DIFFERENCE == [#2#extremeCounterclockwiseWindDirectionOfAVariableWind] not found in 2nd field
== 1 == DIFFERENCE == [#2#extremeClockwiseWindDirectionOfAVariableWind] not found in 2nd field
== 1 == DIFFERENCE == [#2#windSpeed] not found in 2nd field
EOF

INPUT=${data_dir}/bufr/metar_with_2_bias.bufr
$PYTHON_EXEC py_bufr_copy_data.py ${INPUT} ${TEMP}
# The input and output BUFR messages should be different
set +e
${tools_dir}/bufr_compare ${TEMP} ${INPUT} > ${MYLOG}
status=$?
set -e
[ $status -eq 1 ]

diff ${MYLOG} ${REF}

# Test for operator 203YYY
# --------------------------
INPUT=${data_dir}/bufr/israel_observations_2017041010.bufr
rm -f ${TEMP}
$PYTHON_EXEC py_bufr_copy_data2.py ${INPUT} ${TEMP}
${tools_dir}/bufr_compare -b meanWindDirectionForSurfaceTo1500M,unexpandedDescriptors ${TEMP} ${INPUT}

# WIGOS test
# --------------------------
INPUT=${data_dir}/bufr/synop_multi_subset.bufr
rm -f ${TEMP}
$PYTHON_EXEC py_bufr_copy_data3.py ${INPUT} ${TEMP}
val=`${tools_dir}/bufr_get -s unpack=1 -p '#2#wigosIssuerOfIdentifier' ${TEMP}`
[ "$val" = "6" ]
val=`${tools_dir}/bufr_get -s unpack=1 -p '#2#stationOrSiteName' ${TEMP}`
[ "$val" = "PASVIK" ]


# Clean up
rm -f ${TEMP} ${REF} ${MYLOG}
