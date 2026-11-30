#!/bin/sh

# DESCRIPTION: GRIB-657: NCAR short names

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=657
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
# sample2=$samples_dir/GRIB2.tmpl

# Make sure the sample does not have typeOfFirstFixedSurface=1
sample2=$TMPDIR/temp.$this_test.tmpl
$tools_dir/grib_set -s typeOfFirstFixedSurface=255 $samples_dir/GRIB2.tmpl $sample2

temp=$TMPDIR/temp.$this_test.grib

test_shortName()
{
   pid=$1
   sn=$2
   
   $tools_dir/grib_set -s paramId=$pid $sample1 $temp
   grib_check_key_equals $temp shortName $sn

   # Some do not have grib2 reps
   set +e
   $tools_dir/grib_set -s paramId=$pid $sample2 $temp 2>/dev/null
   status=$?
   set -e
   if [ $status -eq 0 ]; then
      # Setting paramId worked. So now check the shortName
      grib_check_key_equals $temp shortName $sn
   fi
}

test_shortName 162053 vima
test_shortName 162054 vit
test_shortName 162055 viwv
test_shortName 162056 vilw
test_shortName 162057 viiw
test_shortName 162058 vioz
test_shortName 162059 vike
test_shortName 162060 vithe
test_shortName 162061 vipie
test_shortName 162062 vipile
test_shortName 162063 vitoe
test_shortName 162064 viec
test_shortName 162065 vimae
test_shortName 162066 viman
test_shortName 162067 vikee
test_shortName 162068 viken
test_shortName 162069 vithee
test_shortName 162070 vithen
test_shortName 162071 viwve
test_shortName 162072 viwvn
test_shortName 162073 vige
test_shortName 162074 vign
test_shortName 162075 vitee
test_shortName 162076 viten
test_shortName 162077 vioze
test_shortName 162078 viozn
test_shortName 162079 vilwd
test_shortName 162080 viiwd
test_shortName 162081 vimad
test_shortName 162082 viked
test_shortName 162083 vithed
test_shortName 162084 vimdf
test_shortName 162085 vigd
test_shortName 162086 vited
test_shortName 162087 viozd
test_shortName 162088 vilwe
test_shortName 162089 vilwn
test_shortName 162090 viiwe
test_shortName 162091 viiwn
test_shortName 162092 vimat
test_shortName 162100 srta
test_shortName 162101 trta
test_shortName 162102 srtca
test_shortName 162103 trtca
test_shortName 162104 umfa
test_shortName 162105 dmfa
test_shortName 162106 udra
test_shortName 162107 ddra
test_shortName 162108 tpfa
test_shortName 162109 tdcha
test_shortName 162110 ttpha
test_shortName 162111 qtpha
test_shortName 162112 utpha
test_shortName 162113 vtpha


###############################
rm -f $temp $sample2
