#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

. ./include.ctest.sh

# ---------------------------------------------------------------------
# This is the test for JIRA issue ECC-1671
# Issue in reading glofas data
# ---------------------------------------------------------------------

label="grib_ecc-1671_test"

if [ $HAVE_GEOGRAPHY -eq 0 ]; then
    exit 0
fi

tempGrib=temp.$label.grib
tempFilt=temp.${label}.filt
tempOut=temp.${label}.txt

sample="$samp_dir/GRIB2.tmpl"

cat > $tempFilt <<EOF
  set numberOfDataPoints = 5400000;
  set numberOfValues = 5400000;
  set Ni = 3600;
  set Nj = 1500;
  set latitudeOfFirstGridPoint = 89950000;
  set longitudeOfFirstGridPoint = 180050000;
  set latitudeOfLastGridPoint = -59950000;
  set longitudeOfLastGridPoint = 539950000;
  set iDirectionIncrement = 100000;
  set jDirectionIncrement = 100000;
  write;
EOF

${tools_dir}/grib_filter -o $tempGrib $tempFilt $sample
# ${tools_dir}/grib_ls -j -n geography $tempGrib

# the last longitude is 179.95, modulo 360 (the iterator's longitudes may be of any 360 degree range)
cat > $tempFilt <<EOF
  meta last_elem element(distinctLongitudes, 3599);
  print "[last_elem:d]";
EOF
last=$(${tools_dir}/grib_filter $tempFilt $tempGrib)
awk -v x="$last" 'BEGIN { d = (x - 179.95) % 360; if (d < 0) d += 360;
    if (d > 0.001 && d < 360 - 0.001) { print "Error: last longitude is " x " but should be 179.95 (modulo 360)"; exit 1 } }'

# nearest of a point of the grid, of a longitude in either 360 degree range (row 899, column 800)
for lon in -99.95 260.05; do
    ${tools_dir}/grib_ls -l 0.05,$lon,1 $tempGrib > $tempOut
    grep -q "Grid Point chosen #[0-9] index=3237200 " $tempOut
done

# ${tools_dir}/grib_get_data $tempGrib > $tempOut
# cat $tempOut
# ${tools_dir}/grib_ls -l 37.5,16.0,1 $tempGrib > $tempOut

rm -f $tempGrib $tempFilt $tempOut
