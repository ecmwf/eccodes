#!/bin/sh

# Always source the include script
. ./include

# DESCRIPTION: TIGGE GRIB tests

this_test=tigge
# Point to where the data is to be found and the reference files
my_data=${data_dir}/Tigge
my_ref=${ref_dir}/Tigge

temp=$TMPDIR/temp.grib_ls.out.$$
temp2=$TMPDIR/temp.tigge.$$
rm -f $temp

cd ${my_data}
# Check MARS keys are OK
${tools_dir}/grib_get -p origin,date,time,levtype,number,step,param,expver,class,model,type,stream Tigge-Global.grib2 > $temp
diff ${my_ref}/Tigge-Global.grib2.grib_get $temp > /dev/null

${tools_dir}/grib_get -p date,time:s,origin:s,step,levtype,levelist,number,param,expver,class,model,type,stream Tigge-LAM.grib2 > $temp
diff ${my_ref}/Tigge-LAM.grib2.grib_get $temp > /dev/null

# Check the TIGGE LAM suite names
testigge()
{
   id=$1
   exp=$2
   ${tools_dir}/grib_set -s suiteName=$id Tigge-LAM.grib2 $temp
   result=`${tools_dir}/grib_get -p tiggeSuiteID:s $temp`
   [ "$result" = "$exp" ]
}

testigge 1   "mogreps-mo-eua"
testigge 2   "sreps-aemet-eua"
testigge 3   "srnwppeps-dwd-eua"
testigge 4   "cosmoleps-arpasimc-eu"
testigge 6   "aladinlaef-zamg-eu"
testigge 7   "cosmodeeps-dwd-eu"
testigge 9   "glameps-hirlamcons-eu"
testigge 10  "aromeeps-mf-eu"
testigge 11  "hirlam-dmi-eu"
testigge 12  "aladinhuneps-omsz-eu"
testigge 13  "pearp-mf-eu"

rm -f $temp

# Check conversion from grib1 with local def 28 (COSMO LEPS) to grib2: GRIB-207
tmpGrib2=$TMPDIR/temp.tigge.$$.grib2
rm -f $tmpGrib2
${tools_dir}/grib_set -s edition=2,productDefinitionTemplateNumber=1,productionStatusOfProcessedData=4,type=pf 850.z.grib1 $tmpGrib2
set `${tools_dir}/grib_get -p perturbationNumber,numberOfForecastsInEnsemble $tmpGrib2`
# After 'set', $1 is the perturbationNumber and $2 is numberOfForecastsInEnsemble
[ "$1" = "1" ]
[ "$2" = "16" ]
rm -f $tmpGrib2

# Now using grib_filter: GRIB-216
tmpConvFilt=$TMPDIR/conv.tigge.$$.filter
cat > $tmpConvFilt <<EOF
set edition=2;
set productDefinitionTemplateNumber=1;
set productionStatusOfProcessedData=4;
set type='pf';
write;
EOF
${tools_dir}/grib_filter -o $tmpGrib2 $tmpConvFilt 850.z.grib1
[ -f "$tmpGrib2" ]


# Check setting the typeOfProcessedData changes the mars keys correctly
inp=Tigge-Global.grib2


BLANK="unknown"  #was "default"
# See ECC-1428:  Tigge_S2S_Uerra__marsKeys branch

# 4 and 5 == TIGGE
# 6 and 7 == S2S
for ps in 4 5 6 7; do
  ${tools_dir}/grib_set -s productionStatusOfProcessedData=$ps $inp $temp

  ${tools_dir}/grib_set -s typeOfProcessedData=0 $temp $temp2
  grib_check_key_equals $temp2 marsType,marsStream "$BLANK oper"

  ${tools_dir}/grib_set -s typeOfProcessedData=1 $temp $temp2
  grib_check_key_equals $temp2 marsType,marsStream "$BLANK $BLANK"

  ${tools_dir}/grib_set -s typeOfProcessedData=2 $temp $temp2
  grib_check_key_equals $temp2 marsType,marsStream "fc oper"

  ${tools_dir}/grib_set -s typeOfProcessedData=3 $temp $temp2
  grib_check_key_equals $temp2 marsType,marsStream "cf enfo"

  ${tools_dir}/grib_set -s typeOfProcessedData=4 $temp $temp2
  grib_check_key_equals $temp2 marsType,marsStream "pf enfo"

  ${tools_dir}/grib_set -s typeOfProcessedData=5 $temp $temp2
  grib_check_key_equals $temp2 marsType,marsStream "$BLANK $BLANK"
  ${tools_dir}/grib_set -s typeOfProcessedData=6 $temp $temp2
  grib_check_key_equals $temp2 marsType,marsStream "$BLANK $BLANK"
  ${tools_dir}/grib_set -s typeOfProcessedData=7 $temp $temp2
  grib_check_key_equals $temp2 marsType,marsStream "$BLANK $BLANK"

  ${tools_dir}/grib_set -s typeOfProcessedData=8 $temp $temp2
  grib_check_key_equals $temp2 marsType,marsStream "$BLANK enfo"

done

rm -f $tmpGrib2 $tmpConvFilt $temp $temp2
