#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/scm-data
# REQUIRES: network flock
# The usage is replicated in apps/scm_data.cc (C API), apps/scm_data.f90 (Fortran API), the tools below.

. ./include
. ./apps/apps.inc

apps_run_cc scm_data
apps_run_f90 scm_data

# ---------------------------------------------------------
# Application compatibility test for the ECMWF "scm-data"
# repository (https://github.com/ecmwf/scm-data).
#
# It replicates the ecCodes command-line usage of the SCM forcing
# preparation scripts.  All of them go through the "factories"
# dictionary of scripts/scm_command.py, whose *_CL classes call:
#
# scm_data_clim.py:92-93 (clim_check, via SCMCommand_GribLs_CL,
#     scm_command.py:55 $(grib_ls {grib_file}))
#     grib_ls <derive file>          -> output.count("aluvp") decides
#                                       whether to append the climatology
# scm_data_clim.py:79-84 (append_control)
#     cat of the interpolated climatology files onto the derive file
# scm_data_files.py:161-165 (copy_grib_list, via SCMCommand_GribCopy_CL,
#     scm_command.py:141-150)
#     grib_copy -w shortName=<a/b/c> source destination
#     with shortnm_str="/".join(grib_shortnames[key]), the lists of
#     scripts/config/scm_data_oifs_setup.yml:73-88 and
#     scm_data_era5_setup.yml:72-88 (vo, d, t, w, lnsp / stl1..4, swvl1..4)
# scm_data_files.py:190-196 (check_missing)
#     destination is deleted before the copy, then its existence is
#     tested: a filter matching nothing must not create the file
# scm_data_oifs.py:28-36 (find_oifs_dates_times, via SCMCommand_GribGet_CL,
#     scm_command.py:230-241)
#     grib_get -w count=1 -p dataDate <file>   -> result.stdout.strip()
#     is the start date of the OpenIFS run
#
# Aspects of ecCodes relied upon: the default grib_ls listing being plain
# text that a substring search runs over, grib_copy selection with a "/"
# separated list of values for one key, grib_copy creating no output file
# when nothing matches while still exiting 0, grib_get -w count=N -p key
# printing one bare value, and GRIB1 field editing with grib_set.
# ---------------------------------------------------------


label="apps_scm_data_test"
derive=temp.$label.derive.grib
clim=temp.$label.clim.grib
copied=temp.$label.copied.grib
missing=temp.$label.missing.grib

rm -f $derive $clim $copied $missing

# ---- input: an OpenIFS "derive" output, i.e. plain GRIB1 surface fields.
# "aluvp" (the pattern clim_check searches for) is an OpenIFS local shortName
# that the standard tables do not define, so the standard names of the same
# config lists (t, u, v, lnsp) are used for the messages themselves.
sample=regular_ll_sfc_grib1.tmpl
# grib_set applies to every message of its input, so each message is made from
# the sample and the records are concatenated the way append_control does it
for spec in t:20000201 u:20000202 v:20000203 lnsp:20000204 ; do
    sn=${spec%%:*}
    dt=${spec##*:}
    ${tools_dir}/grib_set -s shortName=${sn},level=0,dataDate=${dt},packingType=grid_simple \
        ${samp_dir}/${sample} temp.$label.$sn.grib
    cat temp.$label.$sn.grib >> $derive
    rm -f temp.$label.$sn.grib
done

nmsg=$( ${tools_dir}/grib_get -p count $derive | tail -1 )
if [ "$nmsg" != "4" ] ; then
    echo "FAIL: $label input has $nmsg messages, expected 4"
    exit 1
fi

# ---- clim_check: grib_ls output is searched for a shortName (count>0 means
# "the climatology is already appended"). Absent pattern -> 0.
n_aluvp=$( ${tools_dir}/grib_ls $derive | awk '/aluvp/{c++} END{print c+0}' )
if [ $n_aluvp -ne 0 ] ; then
    echo "FAIL: $label grib_ls finds aluvp $n_aluvp times in a derive-only file"
    exit 1
fi
n_lnsp=$( ${tools_dir}/grib_ls $derive | awk '/lnsp/{c++} END{print c+0}' )
if [ $n_lnsp -ne 1 ] ; then
    echo "FAIL: $label grib_ls finds lnsp $n_lnsp times, expected 1"
    exit 1
fi

# ---- find_oifs_dates_times: grib_get -w count=1 -p dataDate is stripped and
# used as the start date of the run.  count=1 must select the FIRST message.
start_date=$( ${tools_dir}/grib_get -w count=1 -p dataDate $derive )
if [ "$start_date" != "20000201" ] ; then
    echo "FAIL: $label grib_get -w count=1 -p dataDate gave '$start_date', expected 20000201"
    exit 1
fi

# ---- copy_grib_list: grib_copy -w shortName=<a/b/c> keeps the matching
# records only, and writes them into the single destination file.
${tools_dir}/grib_copy -w shortName=t/lnsp $derive $copied
names=$( ${tools_dir}/grib_get -p shortName $copied | tr -d ' \n' )
if [ "$names" != "tlnsp" ] ; then
    echo "FAIL: $label grib_copy -w shortName=t/lnsp produced '$names', expected 'tlnsp'"
    exit 1
fi

# ---- check_missing: the destination is removed before the copy and its
# existence afterwards is what tells the app a variable is missing.  A filter
# matching nothing must exit 0 without creating the file.
rm -f $missing
${tools_dir}/grib_copy -w shortName=aluvp $derive $missing
if [ -e $missing ] ; then
    echo "FAIL: $label grib_copy created '$missing' although 'aluvp' matches nothing"
    exit 1
fi

# ---- append_control + clim_check again: the interpolated climatology is
# concatenated onto the derive file, and the same substring search now says
# "already appended".
${tools_dir}/grib_set -s shortName=lnsp,level=0,dataDate=20000115,packingType=grid_simple \
    ${samp_dir}/${sample} $clim
cat $clim >> $derive
n_lnsp=$( ${tools_dir}/grib_ls $derive | awk '/lnsp/{c++} END{print c+0}' )
if [ $n_lnsp -ne 2 ] ; then
    echo "FAIL: $label grib_ls finds lnsp $n_lnsp times after the append, expected 2"
    exit 1
fi

rm -f $derive $clim $copied $missing
