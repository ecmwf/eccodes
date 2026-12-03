#!/bin/sh

# DESCRIPTION: GRIB-88 LWDA: Add support to Long Window 4DVar

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GRIB-88
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp_filter=$TMPDIR/temp.$this_test.filter
temp=$TMPDIR/out.$this_test.temp

cat > $temp_filter <<EOF
 # grib filter to 'migrate' grib1 local def 13 to the 'latest'
 if (edition != 1) {
   print "filter can only be applied to GRIB edition 1";
   assert(0);
 }
 if (localDefinitionNumber != 13) {
   print "filter can only be applied to local def 13";
   assert(0);
 }
 set date=20111231;
 set hour=18;
 set step=0;
 set class="rd";
 set type="an";
 set expver="fvir";
 set stream="lwwv";
 set localFlag=localFlagLatestVersion;
 set anoffset=24;
write;
EOF

${tools_dir}/grib_filter -o $temp $temp_filter $my_data/input_ld13.grib1
offset=`${tools_dir}/grib_get -p anoffset $temp`
[ "$offset" = "24" ]

rm -f $temp $temp_filter
