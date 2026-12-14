#!/bin/sh

# DESCRIPTION: GRIB-LOCAL-cfVarNames: Check cfVarName for other centres

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=GRIB-LOCAL-cfVarNames
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempOut=$TMPDIR/temp.test.${my_ID}
tempRef=$TMPDIR/temp.test.${my_ID}

# KWBC grib2 data
input=$my_data/cfrzr_and_cprat.grib
${tools_dir}/grib_get -p shortName,cfVarName $input > $tempOut

cat > $tempRef <<EOF
cprat cprat
cprat cprat
cfrzr cfrzr
cfrzr cfrzr
EOF
diff $tempRef $tempOut

# Clean up
rm -f $tempRef $tempOut
