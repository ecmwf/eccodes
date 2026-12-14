#!/bin/sh

# DESCRIPTION: ECC-433: BUFR operator 206YYY

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-433
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
tempDump=$TMPDIR/temp.test.${my_ID}.dump

# BUFR from Pal Sannes
# -----------------------------------------
input=$my_data/A_TUSD90UAAA161200_27612.bin
${tools_dir}/bufr_dump -jf $input >/dev/null  2>&1

#
# This BUFR file was also received from Pal Sannes
# but I had to change the masterTablesVersionNumber to 27.
# The original used 3!
# ------------------------------------------------------
input=$my_data/master27.iuak01_panc_200600.bufr
${tools_dir}/bufr_dump -jf $input >/dev/null  2>&1


# PyBufrKit data. Has ECMWF as centre but uses op 206 before local
# descriptor which WE CAN DECODE! so has to appear in dump
# -------------------------------------------------------------
input=$my_data/b002_95.bufr
${tools_dir}/bufr_dump -jf $input > $tempDump
ref=$my_ref/b002_95.jf.json
diff $ref $tempDump >/dev/null


rm -f $temp $tempDump
