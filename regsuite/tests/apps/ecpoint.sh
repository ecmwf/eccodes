#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/ecPoint
# REQUIRES: network flock
# The usage is replicated in the tools below.

. ./include
. ./apps/apps.inc

# ---------------------------------------------------------
# Repository: https://github.com/ecmwf/ecPoint
# Replicates:
#   - ecPoint/ecPoint.mv:139,144: Metview macro shell("grib_copy " & FileIN & " " & FileOUT)
#     -> grib_copy copying all messages of a GRIB into a new file.
#   - ecPoint/Predict.mv:94-96 (and identical blocks for cp, wspd700, cape, sr24h):
#     Metview grib_set_string(tp[i+1],["type","pf"]),
#     grib_set_double(tp[i+1],["perturbationNumber",i,"step",StepF]),
#     grib_set_long(tp[i+1],["paramId",MyPredicts[1]])
#   - ecPoint/EnsPtRain_GridRain_WT.mv:140: grib_set(sampleSA,["class","od",
#     "stream","enfo","type","pf","number",CodeEM,"expver",1,"paramId",...,
#     "level",...,"levtype",...,"dataDate",BaseDate,"dataTime",BaseTime,"stepRange",Step])
#   - ecPoint/PtRainPerc_MergeSA.mv:85: grib_set_long(...,["paramId",PP_Code,
#     "numberOfForecastsInEnsemble",NumPerc,"perturbationNumber",i])
#   - ecPoint/EnsPtRain_GridRain_WT.mv:56-59: grib_get(pred[1],["dataDate"/"dataTime"/
#     "stepRange"/"number"]) to read the base date/time/step/member back.
# Aspects of ecCodes: grib_copy (all messages), setting the ensemble/product
#   metadata keys of a GRIB2 field (type=pf creates EPS product definition
#   template), reading them back with grib_get.
# ---------------------------------------------------------

# Predict.mv:94-96 (and the identical cp/wspd700/cape/sr24h blocks):
# Metview grib_set_string/grib_set_double/grib_set_long on ["type","pf"],
# ["perturbationNumber",i,"step",StepF], ["paramId",MyPredicts[1]]
# PtRainPerc_MergeSA.mv:85: grib_set_long(...,["paramId",PP_Code,
#   "numberOfForecastsInEnsemble",NumPerc,"perturbationNumber",i])
# EnsPtRain_GridRain_WT.mv:140: grib_set(sampleSA,["class","od","stream","enfo",
#   "type","pf","number",CodeEM,"expver",1,"paramId",...,"level",...,
#   "dataDate",BaseDate,"dataTime",BaseTime,"stepRange",Step])
#
# ecCodes behaviour being protected: the EPS metadata keys (type=pf ->
# productDefinitionTemplateNumber 1 on GRIB2) can be set with grib_set and
# read back with grib_get ("levtype" is read-only here; the fields stay on
# the sfc level type, which the macros also require).


label="apps_ecpoint_test"
tempIn=temp.${label}.in.grib
tempOut=temp.${label}.out.grib
tempSet=temp.${label}.set.grib
tempSet2=temp.${label}.set2.grib
tempSfc=temp.${label}.sfc.grib
tempGet=temp.${label}.get.txt
tempRef=temp.${label}.ref.txt

input=${data_dir}/regular_latlon_surface.grib2

# ecPoint.mv:139: grib_copy of the input file (all messages)
${tools_dir}/grib_copy $input $tempOut

# Ensure the copied file still contains the field (Metview then reads it back)
${tools_dir}/grib_get -p shortName -w shortName=2t $tempOut > $tempGet
cat > $tempRef <<EOF
2t
EOF
diff $tempRef $tempGet

# The pp parameters the macros produce are surface fields; make the carrier a
# surface field first (EnsPtRain_GridRain_WT.mv:140 sets level/levtype)
${tools_dir}/grib_set -s "typeOfLevel=surface,level=0" $tempOut $tempSfc

# GRIB2 input: type=pf is product definition template 1, which must be applied
# before the ensemble keys (number, perturbationNumber) become settable
${tools_dir}/grib_set -s "productDefinitionTemplateNumber=1,class=od,stream=enfo,type=pf,paramId=228" $tempSfc $tempSet
${tools_dir}/grib_set -s "number=3,perturbationNumber=3,expver=1,step=12,stepRange=12,dataDate=20240101,dataTime=1200,numberOfForecastsInEnsemble=51" $tempSet $tempSet2

# EnsPtRain_GridRain_WT.mv:56-59 and PtRainPerc_MergeSA.mv:85: read the keys back
${tools_dir}/grib_get -p class,stream,type,number,expver,paramId,level,levtype,stepRange,dataDate,dataTime,numberOfForecastsInEnsemble $tempSet2 > $tempGet
cat > $tempRef <<EOF
od enfo pf 3 0001 228 0 sfc 12 20240101 1200 51
EOF
diff $tempRef $tempGet

rm -f $tempIn $tempOut $tempSet $tempSet2 $tempSfc $tempGet $tempRef
