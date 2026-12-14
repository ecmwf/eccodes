#!/bin/sh

# DESCRIPTION: UERRA mars keys

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=UERRA_mars_keys
this_test=UERRA
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
temp=$TMPDIR/temp.test.${my_ID}

cd $my_data
for file in *.grib2; do
  # Each UERRA file must have one message and no more
  count=`${tools_dir}/grib_count $file`
  [ $count -eq 1 ]

  # Get MARS keys (sorted so order-independent)
  ${tools_dir}/grib_ls -jm $file | grep '^  *"' | sort > $temp
  ref=$my_ref/$file.mars.ref
  diff $ref $temp
done

# Evaporation param
# Related to ECC-466
# -------------------
filt=$TMPDIR/temp.filter.${my_ID}
cat > $filt <<EOF
 if (paramId != 260259) {
   print "Check message [count]: paramId=[paramId]";
   assert(0);
 }
 if ( !(shortName is "eva") ) {
   print "Check message [count]: shortName=[shortName]";
   assert(0);
 }
EOF
${tools_dir}/grib_filter $filt $my_data/UerraEvap/uerra.eva.selection.grib2

# Extra ones from Mladek; March 2019
# To understand what was produced for UERRA one can have a look at
#  https://confluence.ecmwf.int/display/UER/Parameter+availability
#
cd $my_data/EXTRA
for file in *.grib2; do
    ${tools_dir}/grib_ls -jm $file | grep '^  *"' | sort > $temp
    ref=$my_ref/EXTRA/$file.mars.ref
    diff $ref $temp
done


rm -f $temp $filt
