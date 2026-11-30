#!/bin/sh

# DESCRIPTION: ECC-939: Table B for masterTablesVersionNumber=2 types are incorrect

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-939
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

tempDir=$TMPDIR/temp.test.${my_ID}.dir
tempLog=temp.test.${my_ID}.log

# Temporary directory
rm -rf "$tempDir"
mkdir $tempDir
cd $tempDir
# echo 'Retrieving from MARS...'
# mars <<EOF 1>/dev/null
# RETRIEVE,
#         class=od,
#         expver=1,
#         date=19971212,
#         obsgroup=con,
#         obstype=1/2/3/4/140/9/11/12/13/14/19/21/22/23,
#         stream=oper, 
#         time=00:00:00/03:00:00/06:00:00/09:00:00/12:00:00/15:00:00/18:00:00/21:00:00,
#         type=ob,
#         target=broken_bufr_1997.bufr
# EOF

infile=$my_data/broken_bufr_1997.bufr
count=`${tools_dir}/bufr_count $infile`
[ $count = 65816 ]

${tools_dir}/bufr_dump -p $infile >/dev/null


# Clean up
cd
rm -fr $tempDir

