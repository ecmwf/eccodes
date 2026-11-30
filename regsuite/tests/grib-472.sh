#!/bin/sh

# DESCRIPTION: GRIB-472: Boustrophedonic ordering handling of masked not consistent with gribex

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=472
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp1=$TMPDIR/temp1.$my_ID.txt
temp2=$TMPDIR/temp2.$my_ID.txt
get_filter=$TMPDIR/temp_get.$my_ID.filt
set_filter=$TMPDIR/temp_set.$my_ID.filt
tempGrib=$TMPDIR/temp.$my_ID.grb

export ECCODES_GRIBEX_BOUSTROPHEDONIC=1


cmp_grib_data()
{
   GribFile1=$1
   GribFile2=$2
   ${tools_dir}/grib_get_data -mXXX $GribFile1 > $temp1
   ${tools_dir}/grib_get_data -mXXX $GribFile2 > $temp2
   diff $temp1 $temp2 >/dev/null
}

testm()
{
   basename=$1
   type=$2
   messages=$3
   for m in $messages; do
      # Compare data with the simple packed grib
      simple_grib="${my_data}/SIMPLE/$basename.msg$m.GB"
      boustr_grib="${my_data}/$type/$basename.$type.msg$m.GB"
      cmp_grib_data $simple_grib $boustr_grib
   done
}

#################
# DECODING
#################
testm HATC90_ARPM_250000.e12 NON_LOCAL_2_BOUST   "36 37 38 39 40"
testm HATA90_ARPM_250000.e0  NON_LOCAL_DYN_BOUST "02 28 29"
testm HATB90_ARPM_250000.e6  NON_LOCAL_DYN_BOUST "02 36 37 38 39 40"
testm HATC90_ARPM_250000.e12 NON_LOCAL_DYN_BOUST "02"
testm HATD90_ARPM_250000.e18 NON_LOCAL_DYN_BOUST "36 37 38 39 40"
testm HATA90_ARPM_250000.e0  GEN_EXT_BOUST       "02"


#################
# ENCODING
#################
# Generate a filter which can be used to SET values
cat > $get_filter <<EOF
 print "set values={[values!1%10.10f',']};" ;
 print "write;" ;
EOF

gribs="
NON_LOCAL_DYN_BOUST/HATA90_ARPM_250000.e0.NON_LOCAL_DYN_BOUST.msg02.GB \
NON_LOCAL_DYN_BOUST/HATA90_ARPM_250000.e0.NON_LOCAL_DYN_BOUST.msg28.GB \
NON_LOCAL_DYN_BOUST/HATB90_ARPM_250000.e6.NON_LOCAL_DYN_BOUST.msg38.GB \
NON_LOCAL_2_BOUST/HATC90_ARPM_250000.e12.NON_LOCAL_2_BOUST.msg37.GB \
NON_LOCAL_2_BOUST/HATC90_ARPM_250000.e12.NON_LOCAL_2_BOUST.msg38.GB \
"
for g in $gribs; do
  boustr_grib=${my_data}/$g
  # create a filter with all values; decoding
  ${tools_dir}/grib_filter $get_filter  $boustr_grib > $set_filter
  # Apply the filter to the original grib to create a new grib (encoding)
  ${tools_dir}/grib_filter -o $tempGrib $set_filter $boustr_grib
  
  # Compare the data in the two
  ${tools_dir}/grib_get_data -mXXX  $boustr_grib  > $temp1
  ${tools_dir}/grib_get_data -mXXX  $tempGrib     > $temp2
  diff $temp1 $temp2 >/dev/null
done

rm -f $temp1 $temp2 $tempGrib $get_filter $set_filter

# for m in 36 37 38 39 40; do
#    basename=HATC90_ARPM_250000.e12
#    type=NON_LOCAL_2_BOUST
#    simple_grib="${my_data}/SIMPLE/$basename.msg$m.GB"
#    boustr_grib="${my_data}/$type/$basename.$type.msg$m.GB"
#    cmp_data $simple_grib $boustr_grib
# done
# 
# type=NON_LOCAL_DYN_BOUST
# for m in 02 28 29; do
#    basename=HATA90_ARPM_250000.e0
#    simple_grib="${my_data}/SIMPLE/$basename.msg$m.GB"
#    boustr_grib="${my_data}/$type/$basename.$type.msg$m.GB"
#    cmp_data $simple_grib $boustr_grib
# done
# 
# for m in 02 36 37 38 39 40; do
#    basename=HATB90_ARPM_250000.e6
#    simple_grib="${my_data}/SIMPLE/$basename.msg$m.GB"
#    boustr_grib="${my_data}/$type/$basename.$type.msg$m.GB"
#    cmp_data $simple_grib $boustr_grib
# done
# 
# for m in 02; do
#    basename=HATC90_ARPM_250000.e12
#    simple_grib="${my_data}/SIMPLE/$basename.msg$m.GB"
#    boustr_grib="${my_data}/$type/$basename.$type.msg$m.GB"
#    cmp_data $simple_grib $boustr_grib
# done
# 
# for m in 36 37 38 39 40; do
#    basename=HATD90_ARPM_250000.e18
#    simple_grib="${my_data}/SIMPLE/$basename.msg$m.GB"
#    boustr_grib="${my_data}/$type/$basename.$type.msg$m.GB"
#    cmp_data $simple_grib $boustr_grib
# done
# 
# type=GEN_EXT_BOUST
# for m in 02; do
#    basename=HATA90_ARPM_250000.e0
#    simple_grib="${my_data}/SIMPLE/$basename.msg$m.GB"
#    boustr_grib="${my_data}/$type/$basename.$type.msg$m.GB"
#    cmp_data $simple_grib $boustr_grib
# done
