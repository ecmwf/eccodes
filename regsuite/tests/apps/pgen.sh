#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/pgen
# REQUIRES: network flock
# The usage is replicated in apps/pgen.cc (C API), the tools below.

. ./include
. ./apps/apps.inc

apps_run_cc pgen

# ---------------------------------------------------------------------------
# Repository: pgen (https://github.com/ecmwf/pgen)
#
# pgen also drives ecCodes through the command line tools for its GTS products:
#
#   scripts/collect-ttaaii.py
#     - subprocess.check_output(['grib_ls', '-T', 'T', path]).decode().split('\n')
#       and it keeps out[2:-4] as the data rows: grib_ls must print exactly two
#       leading lines (file name, then column titles) and four trailing lines
#       (per-file total, blank line, grand total, trailing empty string)
#     - it splits every row on whitespace and builds
#       dict(T2=a[0][1], A1=a[1][0], A2=a[1][1], ii=a[2], CCCC=a[3]): the -T T columns
#       must stay TT, AA, II, CCCC, YY, GG, gg, BBB, identifier, in that order
#     - subprocess.check_output(['grib_ls', '-p' + ','.join(KEYS), path]) with
#       KEYS = shortName, step, level, latitudeOfFirst/LastGridPointInDegrees,
#       longitudeOfFirst/LastGridPointInDegrees: -p must print only the requested
#       keys, in the requested order (header and values are zipped positionally)
#   share/pgen/gts-scan.py (usage documented in its docstring and key list)
#     - "grib_filter -g -T T filter" with the rule "write '[TT][AA][II]_[CCCC].gts';",
#       i.e. GTS input decoding (-T T), copying of the GTS header (-g) and output file
#       names built from the TT/AA/II/CCCC keys
#     - it then reads shortName, step, level, dataType, derivedForecast,
#       perturbationNumber, i/jDirectionIncrementInDegrees and the four grid corner
#       keys out of each message, and it *relies* on the absent ones (dataType,
#       derivedForecast, perturbationNumber here) raising instead of returning a value
#
# Input: ${data_dir}/gts.grib, 4 GTS-headered messages (HP/XK/98, HV/XK/85, HU/XK/85,
# HH/XK/50, all centre ECMG) on the 0.5 degree global regular lat-lon grid.
# ---------------------------------------------------------------------------


label="apps_pgen_test"
tempOut=temp.${label}.out
tempRef=temp.${label}.ref
tempRules=temp.${label}.rules
tempGts=${data_dir}/gts.grib

# ---------------------------------------------------------------------------
# collect-ttaaii.py: the grib_ls -T T output layout (out[2:-4] must be the rows)
# ---------------------------------------------------------------------------
${tools_dir}/grib_ls -T T ${tempGts} > ${tempOut}

# 4 messages + 2 leading + 4 trailing lines
lines=$(wc -l < ${tempOut} | tr -d ' ')
[ ${lines} -eq 9 ]

# the column titles indexed positionally by the script
sed -n 2p ${tempOut} | awk '{ if ($1 != "TT" || $2 != "AA" || $3 != "II" || $4 != "CCCC" || \
                               $5 != "YY" || $6 != "GG" || $7 != "gg" || $8 != "BBB" || \
                               $9 != "identifier") exit 1 }'

# the first data row: a[0]="HP" a[1]="XK" a[2]="98" a[3]="ECMG"
sed -n 3p ${tempOut} | awk '{ if ($1 != "HP" || $2 != "XK" || $3 != "98" || $4 != "ECMG") exit 1 }'

# all four TTAAii / CCCC combinations, in message order
sed -n 3,6p ${tempOut} | awk '{ printf "%s%s%s %s %s%s%s\n", $1, $2, $3, $4, $5, $6, $7 }' > ${tempOut}.ttaii
cat > ${tempRef}.ttaii <<'EOF'
HPXK98 ECMG 290000
HVXK85 ECMG 290000
HUXK85 ECMG 290000
HHXK50 ECMG 290000
EOF
diff ${tempOut}.ttaii ${tempRef}.ttaii

# ---------------------------------------------------------------------------
# collect-ttaaii.py: grib_ls -p<keys> prints exactly the requested keys, in order
# ---------------------------------------------------------------------------
KEYS='shortName,step,level,latitudeOfFirstGridPointInDegrees,latitudeOfLastGridPointInDegrees,longitudeOfFirstGridPointInDegrees,longitudeOfLastGridPointInDegrees'
${tools_dir}/grib_ls -p${KEYS} ${tempGts} > ${tempOut}

sed -n 2p ${tempOut} | awk '{ if ($1 != "shortName" || $2 != "step" || $3 != "level" || \
                               $4 != "latitudeOfFirstGridPointInDegrees" || \
                               $7 != "longitudeOfLastGridPointInDegrees") exit 1 }'

# the parameter identity and the global 0.5 degree grid read back the same way
sed -n 3,6p ${tempOut} | awk '{ printf "%s %s %s %s %s %s %s\n", $1, $2, $3, $4, $5, $6, $7 }' > ${tempOut}.params
cat > ${tempRef}.params <<'EOF'
msl 72 0 90 -90 0 -0.5
v 72 850 90 -90 0 -0.5
u 72 850 90 -90 0 -0.5
gh 72 500 90 -90 0 -0.5
EOF
diff ${tempOut}.params ${tempRef}.params

# ---------------------------------------------------------------------------
# gts-scan.py: grib_filter -g -T T with a write rule whose name comes from the GTS keys.
# A temp.$label prefix is added to the template so that the files can be removed again.
# ---------------------------------------------------------------------------
cat > ${tempRules} <<'EOF'
write 'temp.apps_pgen_test.[TT][AA][II]_[CCCC].gts';
EOF

${tools_dir}/grib_filter -g -T T ${tempRules} ${tempGts}

for ttaii in HPXK98 HVXK85 HUXK85 HHXK50 ; do
    f=temp.${label}.${ttaii}_ECMG.gts
    [ -f ${f} ]
    # -g must have kept the GTS header: the file re-reads with the same TTAAii and CCCC
    ${tools_dir}/grib_ls -T T ${f} | sed -n 3p | awk -v n="${ttaii}" \
        '{ if ($1 $2 $3 != n || $4 != "ECMG") exit 1 }'
    # the GRIB payload survived too, and the gts-scan.py keys are still readable
    ${tools_dir}/grib_get -p step,iDirectionIncrementInDegrees,jDirectionIncrementInDegrees ${f} | \
        awk '{ if ($1 != "72" || $2 != "0.5" || $3 != "0.5") exit 1 }'
    rm -f ${f}
done

# gts-scan.py reads dataType, derivedForecast and perturbationNumber through a
# try/except: they must be reported as absent, not silently return a value
for key in dataType derivedForecast perturbationNumber ; do
    set +e
    ${tools_dir}/grib_get -p ${key} ${tempGts} > /dev/null 2>&1
    status=$?
    set -e
    [ ${status} -ne 0 ]
done

# while the keys that do exist must give one value per message
${tools_dir}/grib_get -p level ${tempGts} > ${tempOut}
cat > ${tempRef}.level <<'EOF'
0
850
850
500
EOF
diff ${tempOut} ${tempRef}.level

rm -f ${tempOut} ${tempOut}.ttaii ${tempOut}.params ${tempRef}.ttaii ${tempRef}.params ${tempRef}.level ${tempRules}
