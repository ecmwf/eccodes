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
# The local BUFR tables are selected by centre AND sub-centre.
# Two messages which differ only in the sub-centre must each be decoded
# with their own tables, whatever was decoded before them in the same
# process (the expanded descriptors are cached in the context).
#
# Descriptor 015042 (reflectance), centre=98, localTablesVersionNumber=101:
#   sub-centre 0:  local table entry, scale=6, width=20
#   sub-centre 99: no local tables, so WMO entry, scale=2, width=14
# ---------------------------------------------------------------------

label="bufr_local_tables_subcentre_test"
tempBufrA=temp.$label.A.bufr
tempBufrB=temp.$label.B.bufr
tempBufr=temp.$label.bufr
tempFilt=temp.$label.filt
tempOut=temp.$label.txt
tempRef=temp.$label.ref

sample_bufr4=$ECCODES_SAMPLES_PATH/BUFR4.tmpl

# Arguments: sub-centre, reflectance, output file
encode_message()
{
    cat > $tempFilt <<EOF
set masterTablesVersionNumber = 31;
set localTablesVersionNumber = 101;
set bufrHeaderCentre = 98;
set bufrHeaderSubCentre = $1;
set numberOfSubsets = 1;
set compressedData = 0;
set unexpandedDescriptors = 15042;
set reflectance = $2;
set pack = 1;
write;
EOF
    ${tools_dir}/bufr_filter -o $3 $tempFilt $sample_bufr4
}

encode_message  0 0.5  $tempBufrA
encode_message 99 12.5 $tempBufrB

# Each message on its own
res=`${tools_dir}/bufr_get -s unpack=1 -p bufrHeaderSubCentre,reflectance $tempBufrA`
[ "$res" = "0 0.5" ]
res=`${tools_dir}/bufr_get -s unpack=1 -p bufrHeaderSubCentre,reflectance $tempBufrB`
[ "$res" = "99 12.5" ]

# Both messages in one process, in both orders
cat $tempBufrA $tempBufrB > $tempBufr
${tools_dir}/bufr_get -s unpack=1 -p bufrHeaderSubCentre,reflectance $tempBufr > $tempOut
cat > $tempRef <<EOF
0 0.5
99 12.5
EOF
diff $tempRef $tempOut

cat $tempBufrB $tempBufrA > $tempBufr
${tools_dir}/bufr_get -s unpack=1 -p bufrHeaderSubCentre,reflectance $tempBufr > $tempOut
cat > $tempRef <<EOF
99 12.5
0 0.5
EOF
diff $tempRef $tempOut

# Clean up
rm -f $tempBufrA $tempBufrB $tempBufr $tempFilt $tempOut $tempRef
