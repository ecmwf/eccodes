#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
# 
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# Tests for TAF (Terminal Aerodrome Forecast)

. ./include.ctest.sh

label="taf_test"
tempTaf=temp.$label.taf
tempOut=temp.$label.out
tempTxt=temp.$label.txt
tempRef=temp.$label.ref
tempFilt=temp.$label.filt

cat >$tempTaf<<EOF
TAF 
KXYZ 051730Z 0518/0624 31008KT 3SM -SHRA BKN020
FM052300 30006KT 5SM -SHRA OVC030
PROB30 0604/0606 VRB20G35KT 1SM TSRA BKN015CB
FM060600 25010KT 4SM -SHRA OVC050 TEMPO 0608/0611 2SM -SHRA OVC030
RMK NXT FCST BY 00Z=
EOF

${tools_dir}/grib_dump -TF -O $tempTaf
id=`${tools_dir}/grib_get -TF -p identifier $tempTaf`
[ "$id" = "TAF" ]

# A runway state group repeated after an unknown group: its keys occur twice
cat >$tempTaf<<EOF
TAF EGLL 241700Z 24010KT CAVOK R24/190060 XXX R25/280070=
EOF
cat >$tempFilt<<EOF
  print "[runwayFrictionCodeValueState1]";
EOF
${tools_dir}/grib_filter -TF $tempFilt $tempTaf > $tempOut
numvals=`wc -w < $tempOut | tr -d ' '`
[ $numvals -eq 2 ]
# Directional variation of visibility in a trend group
cat >$tempTaf<<EOF
TAF LQMO 022340Z 09003KT CAVOK BECMG 5000 2000 2000N=
EOF
${tools_dir}/grib_dump -TF -O $tempTaf
result=`${tools_dir}/grib_get -TF -p variationOfVisibilityTrend1,variationOfVisibilityDirectionTrend1 $tempTaf`
[ "$result" = "2000 North" ]

# Decoding must not modify the message: a non-printable character in the
# undecoded part is replaced with a space in the decoded string only
printf 'TAF EGLL 291100Z NIL RMK a\351=' > $tempTaf
${tools_dir}/grib_get -TF -p identifier $tempTaf
${tools_dir}/grib_copy -TF $tempTaf $tempOut
cmp $tempTaf $tempOut

# Reading theMessage must not modify the message either
printf 'TAF EGLL 291100Z NIL RMK a\351=' > $tempTaf
cat > $tempFilt <<EOF
  print "[theMessage]";
  write;
EOF
${tools_dir}/grib_filter -TF -o $tempOut $tempFilt $tempTaf
cmp $tempTaf $tempOut

# Clean up
rm -f $tempTaf $tempOut $tempRef $tempTxt $tempFilt
