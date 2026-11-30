#!/bin/sh

# DESCRIPTION: GRIB-438: Error encoding values with mars formula (JPEG data)
# REQUIRES: mars

# Always source the include script
. ./include


# Point to where the data is to be found and the reference files
this_test=GRIB-438
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

mars_temp=$TMPDIR/test.438.grb
mars_target=$TMPDIR/testout.438.grb

cd $TMPDIR
mars << EOF  1>/dev/null
RETRIEVE,
    CLASS      = TI,
    TYPE       = PF,
    STREAM     = ENFO,
    EXPVER     = prod,
    MODEL      = GLOB,
    REPRES     = SH,
    LEVTYPE    = SFC,
    PARAM      = 228228,
    DATE       = 20170311,
    TIME       = 0000,
    STEP       = 0/6,
    NUMBER     = 10,
    ORIGIN     = KWBC,
    TARGET     = "$mars_temp"

read, 
source="$mars_temp",
param=TP,
step=0,
fieldset=tp1

read, 
source="$mars_temp",
param=TP,
step=6,
fieldset=tp2

compute,
fieldset=tprec,
formula="(tp2-tp1)/10000"

write,
fieldset=tprec,
target="$mars_target"
EOF

result=`$tools_dir/grib_get -F%.1f -p min,max $mars_target`
[ "$result" = "0.0 0.0" ]

# Clean up
rm -f $mars_target $mars_temp
