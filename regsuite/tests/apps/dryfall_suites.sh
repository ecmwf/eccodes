#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/dryfall-suites
# REQUIRES: network flock
# The usage is replicated in the tools below.

. ./include
. ./apps/apps.inc

# Repository: ecmwf/dryfall-suites
#
# Replicates the ecCodes tools usage of the dryfall/spisea ecFlow suites:
#   suites/scripts/dryfall/grib_sample.h   grid keys read with grib_get -w count=1 -p ... from the
#                                          input file, then a grib_filter rule set (productDefinition
#                                          TemplateNumber 105/106, ECMWF local section, reference-period
#                                          arrays, mars keys) applied to the exported GRIB2 sample
#                                          (codes_export_resource -s GRIB2 rawsample.grib) to produce
#                                          the SPI/SPEI template sample.grib2
#   suites/scripts/common/ecfire.sms       grib_get -w count=1 -pgeneratingProcessIdentifier; grib_set -s
#                                          generatingProcessIdentifier=...; grib_copy -w param=a/b/c;
#                                          grib_set -s edition=2 -w param=...
#   suites/scripts/common/const_prep.sms   ifs_grid_type=$(grib_get -pisOctahedral lm.grib) -> O/N;
#                                          ifs_fc_resol=$(grib_get -pN lm.grib)
#   suites/scripts/common/cds_mars.sms     grib_ls -m file ; grib_compare -r a.grib b.grib (order-free compare)
# GRIB2 sample-based; the spi/spei paramIds 260658/260659 are ECMWF local concepts
# (definitions/grib2/localConcepts/ecmf/shortName.lte33.def) the suite depends on.


label="apps_dryfall_suites_test"
ifile=${data_dir}/regular_latlon_surface.grib2

# ---------------------------------------------------------------------------
# grib_sample.h: extract the grid definition from the input with
#   Ni=$(grib_get -w count=1 -p Ni $ifile) ... (14 keys in total)
# The suite checks Ni*Nj == numberOfDataPoints, so replicate the extraction
# and the arithmetic.
# ---------------------------------------------------------------------------
Ni=$(${tools_dir}/grib_get -w count=1 -p Ni $ifile)
Nj=$(${tools_dir}/grib_get -w count=1 -p Nj $ifile)
latitudeOfFirstGridPointInDegrees=$(${tools_dir}/grib_get -w count=1 -p latitudeOfFirstGridPointInDegrees $ifile)
longitudeOfFirstGridPointInDegrees=$(${tools_dir}/grib_get -w count=1 -p longitudeOfFirstGridPointInDegrees $ifile)
uvRelativeToGrid=$(${tools_dir}/grib_get -w count=1 -p uvRelativeToGrid $ifile)
latitudeOfLastGridPointInDegrees=$(${tools_dir}/grib_get -w count=1 -p latitudeOfLastGridPointInDegrees $ifile)
longitudeOfLastGridPointInDegrees=$(${tools_dir}/grib_get -w count=1 -p longitudeOfLastGridPointInDegrees $ifile)
iScansNegatively=$(${tools_dir}/grib_get -w count=1 -p iScansNegatively $ifile)
jScansPositively=$(${tools_dir}/grib_get -w count=1 -p jScansPositively $ifile)
jPointsAreConsecutive=$(${tools_dir}/grib_get -w count=1 -p jPointsAreConsecutive $ifile)
numberOfDataPoints=$(${tools_dir}/grib_get -w count=1 -p numberOfDataPoints $ifile)
numberOfValues=$(${tools_dir}/grib_get -w count=1 -p numberOfValues $ifile)
jDirectionIncrementInDegrees=$(${tools_dir}/grib_get -w count=1 -p jDirectionIncrementInDegrees $ifile)
iDirectionIncrementInDegrees=$(${tools_dir}/grib_get -w count=1 -p iDirectionIncrementInDegrees $ifile)
# the extracted grid is coherent (a full-grid field without bitmap)
[ $((Ni * Nj)) -eq $numberOfDataPoints ]
[ "$numberOfValues" = "$numberOfDataPoints" ]
[ "$Ni" = "16" ]
[ "$Nj" = "31" ]

# ---------------------------------------------------------------------------
# grib_sample.h: build rules.filt (here: SPI, stream=hres -> sim_sample_pdtn=105,
# param_id=260658, dist_type=24=gamma, window=3) and apply it to the raw GRIB2
# sample exported with codes_export_resource.
# ---------------------------------------------------------------------------
window=3
sim_sample_pdtn=105
param_id=260658
dist_type=24
${tools_dir}/codes_export_resource -s GRIB2 temp.$label.rawsample.grib
cat > temp.$label.rules.filt << EOF
# derived forecast for em
set productDefinitionTemplateNumber=$sim_sample_pdtn;
set setLocalDefinition=1;
set grib2LocalSectionNumber = 1 ;
set Ni = ${Ni};
set Nj = ${Nj};
set latitudeOfFirstGridPointInDegrees = ${latitudeOfFirstGridPointInDegrees};
set longitudeOfFirstGridPointInDegrees = ${longitudeOfFirstGridPointInDegrees};
set uvRelativeToGrid = ${uvRelativeToGrid};
set latitudeOfLastGridPointInDegrees = ${latitudeOfLastGridPointInDegrees};
set longitudeOfLastGridPointInDegrees = ${longitudeOfLastGridPointInDegrees};
set iScansNegatively = ${iScansNegatively};
set jScansPositively = ${jScansPositively};
set jPointsAreConsecutive = ${jPointsAreConsecutive};
set numberOfDataPoints = ${numberOfDataPoints};
set numberOfValues = ${numberOfValues};
set jDirectionIncrementInDegrees = ${jDirectionIncrementInDegrees};
set iDirectionIncrementInDegrees = ${iDirectionIncrementInDegrees};
set typeOfGeneratingProcess = 2;
set generatingProcessIdentifier = 145 ;
set sampleSizeOfReferencePeriod = $(( 30 * window )) ;
set marsClass = 'ea' ;
set marsStream = 'moda' ;
set marsType = 'fc' ;
set paramId = ${param_id} ;
set numberOfTimeRange=1;
# averaged or accumulated of forecast data ?
set typeOfStatisticalProcessing=102;
set lengthOfTimeRange=0;
# Time unit month
set indicatorOfUnitForForecastTime=3;
set indicatorOfUnitForTimeIncrement=3;
set timeIncrement = ${window};
# forecastTime 3 month
set forecastTime=0;
# reanalysis for climatology ?
set typeOfReferenceDataset=3;
# two time slices - overall years e.g. 30 and 3 monthly mean
set numberOfReferencePeriodTimeRanges=2;
# precipitation is taken from different forecasts
set typeOfTimeIncrement=1;
set typeOfRelationToReferenceDataset=23;
set lengthOfTimeRangeForReferencePeriod = {30,${window}};
set indicatorOfUnitForTimeRangeForReferencePeriod = {4,3} ;
set typeOfStatisticalProcessingForTimeRangeForReferencePeriod = {${dist_type},${dist_type}} ;
set yearOfStartOfReferencePeriod = 1991 ;
set monthOfStartOfReferencePeriod = 3 ;
set dayOfStartOfReferencePeriod = 1 ;
set hourOfStartOfReferencePeriod = 0 ;
set minuteOfStartOfReferencePeriod = 0 ;
set secondOfStartOfReferencePeriod =  0 ;
set yearOfEndOfOverallTimeInterval = 2020 ;
set monthOfEndOfOverallTimeInterval = 5 ;
set dayOfEndOfOverallTimeInterval = 1 ;
set hourOfEndOfOverallTimeInterval = 0 ;
set hoursAfterDataCutoff = 255 ;
set minutesAfterDataCutoff = 255 ;
set year = 2020 ;
set month = 5 ;
set day = 1 ;
set hour = 00 ;
set tablesVersion=33;
write;
EOF
${tools_dir}/grib_filter temp.$label.rules.filt temp.$label.rawsample.grib -o temp.$label.sample.grib2
# the suite uses sample.grib2 as template for the SPI output: the ECMWF local
# concept must still resolve 260658 -> spi and keep PDTN 105 with the
# reference-period arrays written by the filter
[ "$(${tools_dir}/grib_get -p productDefinitionTemplateNumber,shortName,paramId temp.$label.sample.grib2)" = "105 spi 260658" ]
[ "$(${tools_dir}/grib_get -p generatingProcessIdentifier,sampleSizeOfReferencePeriod,Ni,Nj temp.$label.sample.grib2)" = "145 90 16 31" ]
# arrays of the two reference-period time ranges (pdt 4.105/4.106 templates).
# These keys live in the referencePeriodList list(numberOfReferencePeriodTimeRanges);
# grib_get -p returns only their last element there (array size 1), so the stored
# values are verified with a grib_filter print, which lists all elements.
cat > temp.$label.arrays.filt << EOF
print "ltr=[lengthOfTimeRangeForReferencePeriod]";
print "iou=[indicatorOfUnitForTimeRangeForReferencePeriod]";
print "tsp=[typeOfStatisticalProcessingForTimeRangeForReferencePeriod]";
EOF
${tools_dir}/grib_filter temp.$label.arrays.filt temp.$label.sample.grib2 > temp.$label.arrays.out
grep -q "^ltr=30 3$" temp.$label.arrays.out
grep -q "^iou=4 3$" temp.$label.arrays.out
grep -q "^tsp=24 24$" temp.$label.arrays.out
# mars keys of the local section are stored (the suite archives with them)
[ "$(${tools_dir}/grib_get -p marsClass,marsStream,marsType temp.$label.sample.grib2)" = "ea moda fc" ]

# ---------------------------------------------------------------------------
# Same rules but the ensemble member stream (sim_ens.h: sim_sample_pdtn=106,
# edmo adds typeOfEnsembleForecast/perturbationNumber/numberOfForecastsInEnsemble),
# SPEI product (calculate_spei.sms: param_id=260659, dist_type=27=genlogistic).
# ---------------------------------------------------------------------------
sed -e 's/productDefinitionTemplateNumber=105/productDefinitionTemplateNumber=106/' \
    -e 's/paramId = 260658/paramId = 260659/' \
    -e 's/{24,24}/{27,27}/' \
    -e 's/^write;/set typeOfEnsembleForecast=6;\nset perturbationNumber=8;\nset numberOfForecastsInEnsemble=10;\nwrite;/' \
    temp.$label.rules.filt > temp.$label.rules106.filt
${tools_dir}/grib_filter temp.$label.rules106.filt temp.$label.rawsample.grib -o temp.$label.sample106.grib2
[ "$(${tools_dir}/grib_get -p productDefinitionTemplateNumber,shortName,paramId temp.$label.sample106.grib2)" = "106 spei 260659" ]
[ "$(${tools_dir}/grib_get -p typeOfEnsembleForecast,perturbationNumber,numberOfForecastsInEnsemble temp.$label.sample106.grib2)" = "6 8 10" ]

# ---------------------------------------------------------------------------
# ecfire.sms: read generatingProcessIdentifier from the forcing field, stamp the
# GEFF output with it, split parameters with grib_copy -w param=..., convert one
# parameter to edition 2 with grib_set -s edition=2 -w param=... .
# ---------------------------------------------------------------------------
${tools_dir}/grib_set -s setLocalDefinition=1,generatingProcessIdentifier=145 ${samp_dir}/GRIB1.tmpl temp.$label.ecfire.grib
ifs_ver=$(${tools_dir}/grib_get -w count=1 -pgeneratingProcessIdentifier temp.$label.ecfire.grib)
[ "$ifs_ver" = "145" ]
${tools_dir}/grib_set -s generatingProcessIdentifier=${ifs_ver} temp.$label.ecfire.grib temp.$label.ecfire.tmp.grib
[ "$(${tools_dir}/grib_get -p generatingProcessIdentifier temp.$label.ecfire.tmp.grib)" = "145" ]
# a small forcing file like the mars retrieval of ecfire.sms: 2t/tp (GRIB1 x.128),
# the GRIB1 fire-danger field 27.212 and a GRIB2 mark-5 local field 260557
${tools_dir}/grib_set -s paramId=167 temp.$label.ecfire.tmp.grib temp.$label.2t.grib
${tools_dir}/grib_set -s paramId=228 temp.$label.ecfire.tmp.grib temp.$label.tp.grib
${tools_dir}/grib_set -s table2Version=212,indicatorOfParameter=27 temp.$label.ecfire.tmp.grib temp.$label.fire.grib
${tools_dir}/grib_set -s paramId=260557 ${samp_dir}/GRIB2.tmpl temp.$label.mark5.grib
cat temp.$label.2t.grib temp.$label.tp.grib temp.$label.fire.grib temp.$label.mark5.grib > temp.$label.forcings.grib
# ecmwf_distvar='167.128/.../228.128/...' -> grib_copy -w param=...
${tools_dir}/grib_copy -w param=167.128/228.128 temp.$label.forcings.grib temp.$label.sel.grib
[ "$(${tools_dir}/grib_count temp.$label.sel.grib)" = "2" ]
[ "$(${tools_dir}/grib_get -p shortName temp.$label.sel.grib | tr '\n' ' ')" = "2t tp " ]
# mark5_distvar='260557/260558/260559/260560' -> grib_copy -w param=...
${tools_dir}/grib_copy -w param=260557/260558/260559/260560 temp.$label.forcings.grib temp.$label.mark5sel.grib
[ "$(${tools_dir}/grib_count temp.$label.mark5sel.grib)" = "1" ]
[ "$(${tools_dir}/grib_get -p paramId -w count=1 temp.$label.mark5sel.grib)" = "260557" ]
# fwi_distvar='260540/.../260546/27.212' -> grib_copy -w param=...
${tools_dir}/grib_copy -w param=260540/260541/260542/260543/260544/260545/260546/27.212 temp.$label.forcings.grib temp.$label.fwisel.grib
[ "$(${tools_dir}/grib_count temp.$label.fwisel.grib)" = "1" ]
# grib_set -s edition=2 -w param=27.212 tmp.grib $name.grib: only the selected
# field converts, non-matching messages are copied unchanged
${tools_dir}/grib_set -s edition=2 -w param=27.212 temp.$label.forcings.grib temp.$label.mix.grib
[ "$(${tools_dir}/grib_get -p edition temp.$label.mix.grib | tr '\n' ' ')" = "1 1 2 2 " ]
# the converted GRIB1 local fire field keeps its local paramId (shortName stays
# unresolved '~' without the suite's own definitions), the GRIB2 field is untouched
[ "$(${tools_dir}/grib_get -p paramId temp.$label.mix.grib | tr '\n' ' ')" = "167 228 212027 260557 " ]
[ "$(${tools_dir}/grib_get -p shortName -w paramId=212027 temp.$label.mix.grib)" = "~" ]

# ---------------------------------------------------------------------------
# const_prep.sms: determine resolution and grid type of the IFS model
#   ifs_grid_type=$(grib_get -pisOctahedral lm.grib)  -> 1 = octahedral (O) else N
#   ifs_fc_resol=$(grib_get -pN lm.grib)
# ---------------------------------------------------------------------------
lm=${data_dir}/msl.octa.glob.grib1
ifs_grid_type=$(${tools_dir}/grib_get -pisOctahedral $lm)
ifs_fc_resol=$(${tools_dir}/grib_get -pN $lm)
if [ "$ifs_grid_type" = "1" ]; then
    ifs_grid_type=O
else
    ifs_grid_type=N
fi
[ "$ifs_grid_type$ifs_fc_resol" = "O1280" ]
# a non-octahedral reduced Gaussian grid must be labelled N
lm2=${data_dir}/reduced_gaussian_model_level.grib1
ifs_grid_type2=$(${tools_dir}/grib_get -pisOctahedral $lm2)
ifs_fc_resol2=$(${tools_dir}/grib_get -pN $lm2)
[ "$ifs_grid_type2" = "0" ]
[ "$ifs_fc_resol2" = "32" ]

# ---------------------------------------------------------------------------
# cds_mars.sms / fc_mars.sms: check retrieved fields against the archive
#   grib_ls -m file
#   grib_compare -r ECMWF_....grib geff.grib   (messages may be in any order)
# ---------------------------------------------------------------------------
${tools_dir}/grib_set -s step=0 ${samp_dir}/GRIB1.tmpl temp.$label.m0.grib
${tools_dir}/grib_set -s step=6 ${samp_dir}/GRIB1.tmpl temp.$label.m6.grib
cat temp.$label.m0.grib temp.$label.m6.grib > temp.$label.a.grib
cat temp.$label.m6.grib temp.$label.m0.grib > temp.$label.b.grib
${tools_dir}/grib_ls -m temp.$label.a.grib > temp.$label.ls2.out
grep -q "expver" temp.$label.ls2.out
set +e
${tools_dir}/grib_compare temp.$label.a.grib temp.$label.b.grib > /dev/null 2>&1
status=$?
set -e
# without -r the reordered file must be reported as different
[ $status -ne 0 ]
# with -r (order-independent) the two files are identical
${tools_dir}/grib_compare -r temp.$label.a.grib temp.$label.b.grib > /dev/null 2>&1

rm -f temp.$label.*
