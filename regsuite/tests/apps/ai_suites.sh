#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/ai-suites
# REQUIRES: network flock
# The usage is replicated in apps/ai_suites.cc (C API), the tools below.

. ./include
. ./apps/apps.inc

apps_run_cc ai_suites

# ---------------------------------------------------------
# Application compatibility test for the ECMWF "ai-suites"
# repository (https://github.com/ecmwf/ai-suites).
#
# It replicates the ecCodes command-line tool usage of the
# operational AIFS post-processing scripts:
#
# ai_suites/scripts/grib_munger.sh:73
#     grib_set -s class=${OUTPUT_CLASS},stream=${OUTPUT_STREAM},expver=${OUTPUT_EXPVER},type=${TYPE} ...
# ai_suites/scripts/grib_munger.sh:82-83
#     echo 'if (!(shortName is "cp")) { write; }' > remove_cp.filter
#     grib_filter remove_cp.filter $f -o no_cp_${f}
# ai_suites/scripts/aifs_single/grib_munger.sh:26,28,50
#     grib_ls -m -PparamId,shortName,packingType,edition -n time "${ifile}"
#     grib_ls -n statistics "${ifile}"
#     grib_dump -O "${file_base}_after.grib2" (after repacking to ccsds)
# ai_suites/scripts/aifs_single/grib_munger.sh:37,53
#     grib_get -f -p stepType,param,shortName,localTablesVersion,time:s,stepRange,levtype,startStep,
#              endStep,forecastTime,...  | sort | uniq
# ai_suites/scripts/aifs_single/grib_munger.sh:43,208
#     grib_set -w packingType=grid_simple -r -s packingType=grid_ccsds ...
#     grib_set -s class=...,stream=...,expver=...,generatingProcessIdentifier=4 ...
# ai_suites/scripts/aifs_realtime/grib_munger.sh:8
#     grib_set -s generatingProcessIdentifier=${G_PROCESS_CODE},backgroundProcess=${B_PROCESS_CODE} ...
# ai_suites/scripts/aifs_crps/grib2mars.sh:14 (also aifs_single/grib2mars.sh:14)
#     COMPARE="grib_compare"
# ai_suites/scripts/aifs_reforecast/retrieve.sh:60
#     grib_copy -w number=${MEMBER} $PREPARE_DIR/recentered.grib members.grib
#
# Aspects of ecCodes relied upon: grib_set of MARS keys (class, stream,
# expver, type, generatingProcessIdentifier, backgroundProcess) on GRIB2,
# the packingType repacking path grid_simple -> grid_ccsds (requires AEC),
# grib_ls namespaces (mars via -m, time, statistics), grib_get -f -p with
# a colon-suffixed string key (time:s), grib_filter shortName comparison
# rules, grib_copy -w selection on the ensemble "number" key and
# grib_compare metadata vs value-only comparison.
# ---------------------------------------------------------


label="apps_ai_suites_test"
tempMars=temp.$label.mars.grib2
tempProc=temp.$label.proc.grib2
tempOut=temp.$label.out
tempRef=temp.$label.ref
tempLs=temp.$label.ls
tempStat=temp.$label.stat
tempDump=temp.$label.dump
tempCcsds=temp.$label.ccsds.grib2
tempCp=temp.$label.cp.grib2
tempMulti=temp.$label.multi.grib2
tempFilter=temp.$label.filter
tempNocp=temp.$label.nocp.grib2
tempM1=temp.$label.m1.grib2
tempM2=temp.$label.m2.grib2
tempMembers=temp.$label.members.grib2
tempMember=temp.$label.member.grib2

# AIFS output fields are GRIB2 surface fields on a regular lat/lon grid
input=${data_dir}/regular_latlon_surface.grib2

# ---------------------------------------------------------
# 1. grib_munger.sh: grib_set -s class=...,stream=...,expver=...,type=...
#    (real values from configs/forecasts.yaml: OUTPUT_CLASS=ai,
#    OUTPUT_STREAM=oper; expver=0001 in the scripts)
# ---------------------------------------------------------
${tools_dir}/grib_set -s class=ai,stream=oper,expver=0001,type=an $input $tempMars
${tools_dir}/grib_get -p class,stream,expver,type $tempMars > $tempOut
cat > $tempRef <<EOF
ai oper 0001 an
EOF
diff $tempRef $tempOut

# ---------------------------------------------------------
# 2. aifs_realtime/grib_munger.sh:8: grib_set -s generatingProcessIdentifier=...,backgroundProcess=...
#    aifs_single/grib_munger.sh:208 uses generatingProcessIdentifier=4
#    (note: backgroundProcess is only settable on GRIB2 messages)
# ---------------------------------------------------------
${tools_dir}/grib_set -s generatingProcessIdentifier=4,backgroundProcess=0 $input $tempProc
${tools_dir}/grib_get -p generatingProcessIdentifier,backgroundProcess $tempProc > $tempOut
cat > $tempRef <<EOF
4 0
EOF
diff $tempRef $tempOut

# ---------------------------------------------------------
# 3. aifs_single/grib_munger.sh:26: grib_ls -m -PparamId,shortName,packingType,edition -n time
#    the script parses this listing, so the keys must all be present
# ---------------------------------------------------------
${tools_dir}/grib_ls -m -PparamId,shortName,packingType,edition -n time $input > $tempLs
grep -q "^paramId" $tempLs
grep -q "167" $tempLs
grep -q "2t" $tempLs
grep -q "grid_simple" $tempLs
grep -q "1200" $tempLs

# aifs_single/grib_munger.sh:28: grib_ls -n statistics
${tools_dir}/grib_ls -n statistics $input > $tempStat
grep -q "^max" $tempStat

# ---------------------------------------------------------
# 4. aifs_single/grib_munger.sh:37: grib_get -f -p <fields> | sort | uniq
#    (subset of the script's grib_get_fields list, on the same file)
# ---------------------------------------------------------
${tools_dir}/grib_get -f -p stepType,param,shortName,localTablesVersion,time:s,stepRange,levtype,startStep,endStep,forecastTime $input | sort | uniq > $tempOut
cat > $tempRef <<EOF
instant 167 2t 0 1200 0 sfc 0 0 0
EOF
diff $tempRef $tempOut

# ---------------------------------------------------------
# 5. aifs_single/grib_munger.sh:43: grib_set -w packingType=grid_simple -r -s packingType=grid_ccsds
#    then grib_dump -O (:50) and grib_compare (grib2mars.sh:14)
# ---------------------------------------------------------
if [ $HAVE_AEC -eq 1 ]; then
    ${tools_dir}/grib_set -w packingType=grid_simple -r -s packingType=grid_ccsds $input $tempCcsds
    ${tools_dir}/grib_get -p packingType $tempCcsds > $tempOut
    cat > $tempRef <<EOF
grid_ccsds
EOF
    diff $tempRef $tempOut

    # CCSDS packing is lossless: the decoded values must be identical
    ${tools_dir}/grib_compare -c values $input $tempCcsds
    # but the messages differ (packing metadata), which is what
    # grib2mars.sh sees when comparing AIFS output against MARS data
    set +e
    ${tools_dir}/grib_compare $input $tempCcsds > /dev/null 2>&1
    status=$?
    set -e
    [ $status -ne 0 ]

    ${tools_dir}/grib_dump -O $tempCcsds > $tempDump
    grep -q "identifier = GRIB" $tempDump
fi

# ---------------------------------------------------------
# 6. grib_munger.sh:82-83: the remove_cp filter
#    echo 'if (!(shortName is "cp")) { write; }' > remove_cp.filter
#    grib_filter remove_cp.filter $f -o no_cp_${f}
#    input: the field plus a convective precipitation field, as AIFS
#    output files contain both
# ---------------------------------------------------------
${tools_dir}/grib_set -s shortName=cp $input $tempCp
cat $tempCp $input > $tempMulti
echo 'if (!(shortName is "cp")) { write; }' > $tempFilter
${tools_dir}/grib_filter $tempFilter $tempMulti -o $tempNocp
count=$(${tools_dir}/grib_count $tempNocp | sed -e 's/.*://')
[ "$count" = "1" ]
${tools_dir}/grib_get -p shortName $tempNocp > $tempOut
cat > $tempRef <<EOF
2t
EOF
diff $tempRef $tempOut

# ---------------------------------------------------------
# 7. aifs_reforecast/retrieve.sh:60: grib_copy -w number=${MEMBER}
#    on a recentered ensemble file (perturbed members carry the
#    ensemble product definition template, hence the "number" key)
# ---------------------------------------------------------
${tools_dir}/grib_set -s productDefinitionTemplateNumber=1,number=1 $input $tempM1
${tools_dir}/grib_set -s productDefinitionTemplateNumber=1,number=2 $input $tempM2
cat $tempM1 $tempM2 > $tempMembers
${tools_dir}/grib_copy -w number=1 $tempMembers $tempMember
count=$(${tools_dir}/grib_count $tempMember | sed -e 's/.*://')
[ "$count" = "1" ]
${tools_dir}/grib_get -p number $tempMember > $tempOut
cat > $tempRef <<EOF
1
EOF
diff $tempRef $tempOut

rm -f $tempMars $tempProc $tempOut $tempRef $tempLs $tempStat $tempDump \
      $tempCcsds $tempCp $tempMulti $tempFilter $tempNocp $tempM1 $tempM2 \
      $tempMembers $tempMember
