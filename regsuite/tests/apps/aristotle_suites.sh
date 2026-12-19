#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/aristotle-suites
# REQUIRES: network flock
# The usage is replicated in the tools below.

. ./include
. ./apps/apps.inc

# Repository: ecmwf/aristotle-suites
#
# Replicates the grib_set/grib_copy/grib_count/grib_ls/grib_filter usage of the
# Aristotle EFFIS plotting shell scripts:
#   scripts/Aristotle_ecchart_EFI.ksh                grib_copy -w step=$step ; grib_set -s paramId,date,time,step,level,levtype
#   scripts/Aristotle_ecchart_classified_ranking.ksh grib_set -s paramId=84,...
#   scripts/Aristotle_ecchart_fwi_nc.ksh             grib_set -s paramId=91,...,type=fc
#   scripts/Aristotle_ecchart_vdi_nc.ksh             grib_set -s paramId=93/94,...,type=fc
#   scripts/precip_mars.ksh                          grib_set -s paramId=$id
#   scripts/Aristotle_risico.ksh                     grib_copy tmp grib ; grib_count ; grib_copy -B 'step:l asc' ; grib_ls -m
#   scripts/rolling_mean_nc2grb.sh                   grib_filter with transient+switch(count) ; grib_set -s paramId,level,levtype,type=fc ; grib_copy *.grib3
# These scripts operate on GRIB1 fields produced by mir/Metview that carry the ECMWF
# local section (keys type=fc, expver, levtype, level). We reproduce that with the
# GRIB1 sample plus setLocalDefinition.


label="apps_aristotle_suites_test"
tempBase=temp.$label.base
tempFc=temp.$label.fc

# ---------------------------------------------------------------------------
# Base GRIB1 field with the ECMWF local section, like the mir output the suite
# consumes. Aristotle_ecchart_*.ksh later set levtype=sfc,level=0,type=fc.
# ---------------------------------------------------------------------------
${tools_dir}/grib_set -s setLocalDefinition=1,expver=0001 ${samp_dir}/GRIB1.tmpl $tempBase

# Aristotle_ecchart_fwi_nc.ksh / Aristotle_ecchart_vdi_nc.ksh:
#   grib_set -s paramId=91,date=$fcday,time=0000,step=$step,level=0,levtype=sfc,type=fc tmp.grb out.grib
# Check paramId 91 is stored and the surface level / type=fc local keys round-trip.
${tools_dir}/grib_set -s paramId=91,date=20200505,time=0,step=6,level=0,levtype=sfc,type=fc $tempBase temp.$label.fwi.grib
[ "$(${tools_dir}/grib_get -p paramId temp.$label.fwi.grib)" = "91" ]
# levtype=sfc + level=0 must produce a surface level (Aristotle plots need the sfc grid)
[ "$(${tools_dir}/grib_get -p typeOfLevel temp.$label.fwi.grib)" = "surface" ]
[ "$(${tools_dir}/grib_get -p level temp.$label.fwi.grib)" = "0" ]
# type=fc is an ECMWF local (mars) key the scripts force onto the EFFIS fields
[ "$(${tools_dir}/grib_get -p type temp.$label.fwi.grib)" = "fc" ]
# dataDate=20200505 time=0 -> the base date the ecchart header lines print
[ "$(${tools_dir}/grib_get -p dataDate temp.$label.fwi.grib)" = "20200505" ]
[ "$(${tools_dir}/grib_get -p dataTime temp.$label.fwi.grib)" = "0" ]

# Aristotle_ecchart_classified_ranking.ksh uses paramId=84, vdi uses 93/94.
${tools_dir}/grib_set -s paramId=84 $tempBase temp.$label.rank.grib
[ "$(${tools_dir}/grib_get -p paramId temp.$label.rank.grib)" = "84" ]
${tools_dir}/grib_set -s paramId=93 $tempBase temp.$label.vdi.grib
[ "$(${tools_dir}/grib_get -p paramId temp.$label.vdi.grib)" = "93" ]

# precip_mars.ksh: grib_set -s paramId=$id tmp.grib Aristotle_tp_*.grib  (id=tp)
${tools_dir}/grib_set -s paramId=228 $tempBase temp.$label.tp.grib
[ "$(${tools_dir}/grib_get -p paramId,shortName temp.$label.tp.grib)" = "228 tp" ]

# ---------------------------------------------------------------------------
# Aristotle_ecchart_EFI.ksh: grib_copy -w step=$step to pick one step out of a
# multi-step file, then grib_set to rewrite the date/step.
# Build a 2-step file (step 0 and 6) like the accumulated EFFIS output.
# ---------------------------------------------------------------------------
${tools_dir}/grib_set -s paramId=85,step=0 $tempBase temp.$label.s0.grib
${tools_dir}/grib_set -s paramId=85,step=6 $tempBase temp.$label.s6.grib
cat temp.$label.s0.grib temp.$label.s6.grib > $tempFc
# grib_copy -w step=6 selects only the step-6 field
${tools_dir}/grib_copy -w step=6 $tempFc temp.$label.sel.grib
[ "$(${tools_dir}/grib_count temp.$label.sel.grib)" = "1" ]
[ "$(${tools_dir}/grib_get -p step temp.$label.sel.grib)" = "6" ]

# ---------------------------------------------------------------------------
# Aristotle_risico.ksh: grib_count then per-message grib_set with a [count]
# template, then grib_copy -B 'step:l asc' to concatenate the per-step files in
# step order. The risicos importer relies on grib_count and grib_ls -m output.
# ---------------------------------------------------------------------------
[ "$(${tools_dir}/grib_count $tempFc)" = "2" ]
# grib_copy with the [count] template splits one message per output file
${tools_dir}/grib_copy $tempFc "temp.$label.split[count].grib"
[ -f temp.$label.split1.grib ]
[ -f temp.$label.split2.grib ]
# grib_ls -p prints the values the scripts parse from listing output, one line per message
${tools_dir}/grib_ls -p paramId,step $tempFc > temp.$label.ls.out
grep -q "^85 *0 *$" temp.$label.ls.out
grep -q "^85 *6 *$" temp.$label.ls.out

# grib_copy -B 'step:l asc' reorders the split files by step (0 then 6)
${tools_dir}/grib_copy -B "step:l asc" temp.$label.split2.grib temp.$label.split1.grib temp.$label.ordered.grib
[ "$(${tools_dir}/grib_get -p step temp.$label.ordered.grib | tr '\n' ' ')" = "0 6 " ]

# ---------------------------------------------------------------------------
# rolling_mean_nc2grb.sh: a grib_filter rule that uses a $(transient) constant,
# a $(switch (count)) and per-branch $(set) to spread a rolling sum over the
# steps, then writes every field.  This exercises the rule parser/evaluator.
# ---------------------------------------------------------------------------
cat > temp.$label.rules << EOF
transient newDate = 20200505;
switch (count) {
    case "1" :
         transient newStep = 9;
         set dataDate = newDate;
         set step = newStep;
         set dataTime = 0000;
    default :
         transient newCount = count - 1;
         transient newStep = ( newCount * 3 ) + 9;
         set dataDate = newDate;
         set step = newStep;
         set dataTime = 0000;
    }
write;
EOF
# input has 2 messages: count 1 -> step 9, count 2 (default) -> step (1*3)+9=12
${tools_dir}/grib_filter temp.$label.rules $tempFc -o temp.$label.filt.grib
[ "$(${tools_dir}/grib_count temp.$label.filt.grib)" = "2" ]
[ "$(${tools_dir}/grib_get -p step temp.$label.filt.grib | tr '\n' ' ')" = "9 12 " ]
[ "$(${tools_dir}/grib_get -p dataDate temp.$label.filt.grib | tr '\n' ' ')" = "20200505 20200505 " ]

rm -f temp.$label.* $tempBase $tempFc
