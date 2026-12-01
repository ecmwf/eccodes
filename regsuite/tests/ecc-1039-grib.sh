#!/bin/sh

# DESCRIPTION: ECC-1039: Problem converting to expver=test of new ocean data with levtype=o2d

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1039
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
tempRef=$TMPDIR/temp.test.${my_ID}.ref

input=$my_data/ecc-1039.grib2
grib_check_key_equals $input paramId,expver,levtype,class '151127 prod o2d s2'

${tools_dir}/grib_set -s productionStatusOfProcessedData=7 $input $temp
grib_check_key_equals $temp paramId,expver,levtype,class '151127 test o2d s2'

# S2S from France
# ---------------
cd $my_data
input=s2s.enfh.lfpw.o2d.pf1.test.24.grib2
${tools_dir}/grib_ls -m $input > $temp
cat > $tempRef << EOF
s2s.enfh.lfpw.o2d.pf1.test.24.grib2
origin      hdate       number      date        time        step        param       expver      class       model       type        stream      levtype     
lfpw        19921231    1           20190701    0000        0-24        151225      test        s2          glob        pf          enfh        o2d        
lfpw        19921231    1           20190701    0000        0-24        151126      test        s2          glob        pf          enfh        o2d        
lfpw        19921231    1           20190701    0000        0-24        151131      test        s2          glob        pf          enfh        o2d        
lfpw        19921231    1           20190701    0000        0-24        151132      test        s2          glob        pf          enfh        o2d        
lfpw        19921231    1           20190701    0000        0-24        151175      test        s2          glob        pf          enfh        o2d        
lfpw        19921231    1           20190701    0000        0-24        174098      test        s2          glob        pf          enfh        o2d        
lfpw        19921231    1           20190701    0000        0-24        151219      test        s2          glob        pf          enfh        o2d        
lfpw        19921231    1           20190701    0000        0-24        151163      test        s2          glob        pf          enfh        o2d        
lfpw        19921231    1           20190701    0000        0-24        151145      test        s2          glob        pf          enfh        o2d        
9 of 9 messages in s2s.enfh.lfpw.o2d.pf1.test.24.grib2

9 of 9 total messages in 1 files
EOF

diff $tempRef $temp

rm -f $temp $tempRef
