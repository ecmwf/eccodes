#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

. ./include.ctest.sh

# ---------------------------------------------------------------------
# A missing definition file does not end the process: from then on the
# library returns errors, and nothing which was made without the file
# ---------------------------------------------------------------------

label="codes_missing_definitions_test"
tempDir=${label}.temp.dir
tempOut=temp.$label.txt

rm -rf $tempDir
mkdir -p $tempDir
cd $tempDir

defs=$proj_dir/definitions
message=$proj_dir/samples/GRIB2.tmpl

# The definitions for a case are a folder with the files which differ. It is searched before the
# complete definitions (see check). No links are used: they do not work on every platform

# A folder in which one file has other contents
overlay_with() {
    mkdir -p $(dirname $1/$2)
    printf '%b\n' "$3" >$1/$2
}

# A folder in which the templates that include a file ask for one which does not exist: as if the file
# had been removed
overlay_without_include() {
    for includer in $(cd $defs && grep -l "$2" grib2/templates/*.def); do
        mkdir -p $(dirname $1/$includer)
        sed "s:$2:not_there.def:" $defs/$includer >$1/$includer
    done
    [ -n "$includer" ]
}

# A copy of the definitions of GRIB in which a file is missing altogether. Nothing else is searched
copy_without() {
    mkdir $1
    for entry in $defs/*; do
        [ $(basename $entry) = bufr ] || cp -R $entry $1/
    done
    [ -f $1/$2 ]
    rm $1/$2
    touch $1/complete
}

include_missing='include "not_there.def";'
include_missing_in_list='include "not_there.def"' # a ';' is a syntax error in a concept or hash array
syntax_error='this is not ( a definition;'

# boot.def includes a file which does not exist, or cannot be parsed
mkdir bad_boot
echo "$include_missing" >bad_boot/boot.def
overlay_with syntax_boot boot.def "$syntax_error"

# boot.def is found, but cannot be read. Not where the permissions do not count: as root, on Windows
mkdir unreadable_boot
cp $defs/boot.def unreadable_boot/boot.def
chmod 000 unreadable_boot/boot.def
boot_is_unreadable=1
if cat unreadable_boot/boot.def >/dev/null 2>&1; then
    boot_is_unreadable=0
fi

# Names which are not looked up in the definitions path
overlay_with dot_include boot.def 'include "./not_there.def";'
overlay_with dotdot_include boot.def 'include "../not_there.def";'
overlay_with absolute_include boot.def 'include "/no/such/folder/not_there.def";'
overlay_with dot_include_template grib2/templates/template.4.horizontal.def 'include "./not_there.def";'

# Included by the template 4.0 of the sample. boot.def can be loaded
overlay_without_include missing_include grib2/templates/template.4.horizontal.def

# Included by the template 4.8, not by the template of the sample
overlay_without_include missing_include_of_other grib2/templates/template.4.statistical.def

# Files which are missing altogether are not errors of this kind: a template still gives a (partial)
# handle, a concept is not used, a section cannot be made
copy_without missing_template grib2/templates/template.4.0.def
copy_without missing_concept grib2/typeOfLevelConcept.def
copy_without missing_section2 grib2/section.2.def

# A template file with a syntax error: this still gives a (partial) handle too
overlay_with syntax_template grib2/templates/template.4.0.def "$syntax_error"

# Concept files which include a file that does not exist, or cannot be parsed
concept="'partial' = { discipline = 0; parameterCategory = 0; parameterNumber = 0; }
'other' = { discipline = 255; scaleFactorOfFirstFixedSurface = [1, 2, 3]; }"
overlay_with broken_concept grib2/typeOfLevelConcept.def "$concept\n$include_missing_in_list"
overlay_with syntax_concept grib2/typeOfLevelConcept.def "$concept\n$syntax_error"
# shortName is only needed when it is asked for
overlay_with broken_short_name grib2/shortName.def "$concept\n$include_missing_in_list"
overlay_with broken_short_name grib2/shortName.lte33.def "$concept\n$include_missing_in_list"

if [ $HAVE_PRODUCT_BUFR -eq 1 ]; then
    # The BUFR sequences (a hash array) of the tables of the sample. Without the local sequences,
    # nothing is cached and each use parses the file again
    version=$(${tools_dir}/bufr_get -p masterTablesVersionNumber $proj_dir/samples/BUFR4.tmpl)
    sequences=bufr/tables/0/wmo/$version/sequence.def
    overlay_with broken_hash_array $sequences "$(cat $defs/$sequences)\n$include_missing_in_list"
    overlay_with syntax_hash_array $sequences "$(cat $defs/$sequences)\n$syntax_error"
    # These two are complete: a copy of what the sample needs, without the local sequences
    for hash_array_copy in broken_hash_array syntax_hash_array; do
        for entry in $defs/*; do
            [ -d $entry ] || cp $entry $hash_array_copy/
        done
        cp -R $defs/common $hash_array_copy/
        for entry in $defs/bufr/*; do
            [ $(basename $entry) = tables ] || cp -R $entry $hash_array_copy/bufr/
        done
        for table in element.table codetables; do
            cp -R $defs/bufr/tables/0/wmo/$version/$table $hash_array_copy/bufr/tables/0/wmo/$version/
        done
        mkdir -p $hash_array_copy/bufr/tables/0/local/0/98/0
        cp $defs/bufr/tables/0/local/0/98/0/element.table $hash_array_copy/bufr/tables/0/local/0/98/0/
        touch $hash_array_copy/complete
    done
fi

# The local definitions of centre 85 and of ECMWF include a file which does not exist
overlay_with broken_local grib2/local.85.def "$include_missing"
overlay_with broken_local_ecmwf grib2/local.98.def "$include_missing"

# The templates which the keys eps, is_chemical, is_aerosol and localDefinitionNumber switch to
for template in 1 40 50; do
    overlay_with broken_setters grib2/templates/template.4.$template.def "$include_missing"
done

# The second order packings
overlay_with broken_second_order grib1/data.grid_second_order.def "$include_missing"
overlay_with broken_second_order grib2/templates/template.5.50001.def "$include_missing"
overlay_with broken_second_order grib2/templates/template.5.50002.def "$include_missing"

# Samples folders in which one sample needs the template 4.8: codes_grib_util_set_spec loads
# regular_ll_pl_gribN for the message it makes, and GRIBN to check the precision of the angles
${tools_dir}/grib_set -s productDefinitionTemplateNumber=8 $message template_4_8.grib
mkdir broken_output_sample broken_angle_sample
cp template_4_8.grib broken_output_sample/regular_ll_pl_grib2.tmpl
cp $proj_dir/samples/regular_ll_pl_grib[12].tmpl broken_angle_sample/
cp template_4_8.grib broken_angle_sample/GRIB1.tmpl
cp template_4_8.grib broken_angle_sample/GRIB2.tmpl

failures=0

# Arguments: null|handle|syntax definitions mode [log] [samples]
check() {
    expected=$1
    definitions=$2
    shift 2
    # A folder with the files which differ is searched before the complete definitions
    search=$definitions
    if [ -d $definitions ] && [ $definitions != $defs ] && [ ! -f $definitions/complete ]; then
        search=$definitions:$defs
    fi
    set +e
    $EXEC ${test_dir}/codes_missing_definitions $1 $expected $search $message ${2:-} ${3:-} >$tempOut 2>&1
    status=$?
    set -e
    if [ $status -eq 0 ]; then
        echo "PASS: $expected $definitions $*"
    else
        echo "FAIL: $expected $definitions $* (exit code $status)"
        grep -E "Result:|Check failed|assertion|valgrind|==[0-9]+==" $tempOut | head -20
        failures=$((failures + 1))
    fi
}

set +x
modes="file file_any file_headers_only file_gts file_multi file_multi_field message message_copy
       partial_message partial_message_copy multi_message multi_message_multi multi_message_multi_field
       stream grib_samples samples"

for mode in $modes; do
    check null $PWD/does_not_exist $mode
    check null $PWD/does_not_exist $mode log
    check null $PWD/bad_boot $mode
    check null $PWD/bad_boot $mode log
    check null $PWD/missing_include $mode
    check null $PWD/missing_include $mode log

    # Controls: nothing changes
    check handle $defs $mode
    check handle $PWD/missing_template $mode
done

if [ $boot_is_unreadable -eq 1 ]; then
    for mode in file message grib_samples; do
        check null $PWD/unreadable_boot $mode
        check null $PWD/unreadable_boot $mode log
    done
fi

for mode in file message grib_samples; do
    for definitions in dot_include dotdot_include absolute_include dot_include_template; do
        check null $PWD/$definitions $mode
        check null $PWD/$definitions $mode log
    done
done

# A syntax error is not a missing definition: nothing changes
for mode in file file_multi message message_copy multi_message stream grib_samples; do
    check syntax $PWD/syntax_boot $mode
    check syntax $PWD/syntax_boot $mode log
    check handle $PWD/syntax_template $mode
done

# A second sample of the same name is not used instead of one which needs a missing file
for mode in grib_samples samples; do
    check null $PWD/missing_include_of_other $mode $PWD/broken_angle_sample:$proj_dir/samples
    check handle $defs $mode $PWD/broken_angle_sample:$proj_dir/samples
done

check null $PWD/missing_include_of_other template_change
check null $PWD/missing_include_of_other template_change log
check handle $defs template_change

# Keys whose setters set other keys
for key in eps is_chemical is_aerosol localDefinitionNumber; do
    check null $PWD/broken_setters set:$key
    check null $PWD/broken_setters set:$key log
    check handle $defs set:$key
done
check null $PWD/broken_local_ecmwf set:setLocalDefinition
check null $PWD/broken_local_ecmwf set:setLocalDefinition log
check handle $defs set:setLocalDefinition
check syntax $PWD/missing_section2 set:setLocalDefinition

for key in eps is_chemical is_aerosol; do
    check null $PWD/broken_setters spec:$key
    check handle $defs spec:$key
done
check null $PWD/broken_local_ecmwf spec:setLocalDefinition
check handle $defs spec:setLocalDefinition

# Concepts and hash arrays
check null $PWD/broken_concept concept:typeOfLevel
check null $PWD/broken_concept concept:typeOfLevel log
check null $PWD/broken_short_name concept:shortName
check null $PWD/broken_short_name concept:shortName log
check syntax $PWD/syntax_concept concept:typeOfLevel
check syntax $PWD/syntax_concept concept:typeOfLevel log
check syntax $PWD/missing_concept concept:typeOfLevel
check handle $defs concept:shortName
for mode in index_of_concept fieldset_of_concept; do
    check null $PWD/broken_concept $mode
    check handle $defs $mode
done
if [ $HAVE_PRODUCT_BUFR -eq 1 ]; then
    check null $PWD/broken_hash_array hash_array
    check null $PWD/broken_hash_array hash_array log
    check syntax $PWD/syntax_hash_array hash_array
    check handle $defs hash_array
fi

# The utilities which make a handle from other handles
check null $PWD/broken_local sections_copy
check null $PWD/broken_local sections_copy log
check handle $defs sections_copy
for mode in sections_copy_changed set_spec_changed headers_only_changed; do
    check null $PWD/missing_include_of_other $mode
    check null $PWD/missing_include_of_other $mode log
    check handle $defs $mode
done
check null $PWD/missing_include_of_other set_spec $PWD/broken_output_sample
for mode in set_spec set_spec_grib1; do
    check null $PWD/missing_include_of_other $mode $PWD/broken_angle_sample
    check null $PWD/missing_include_of_other $mode log $PWD/broken_angle_sample
    check handle $defs $mode
done
for mode in second_order second_order_grib1; do
    check null $PWD/broken_second_order $mode
    check null $PWD/broken_second_order $mode log
    check handle $defs $mode
done

# Once a file was missing, everything fails; and there is no crash on the way
if [ $HAVE_PRODUCT_BUFR -eq 1 ]; then
    check null $PWD/broken_local_ecmwf after_first_error
fi
if [ $HAVE_GEOGRAPHY -eq 1 ]; then
    check null $PWD/broken_local_ecmwf threads
fi
check null $PWD/broken_local_ecmwf reentrant_log

# The other callbacks of the user: what they call is checked too
if [ $HAVE_PRODUCT_BUFR -eq 1 ]; then
    for mode in reentrant_stream reentrant_print reentrant_assert; do
        check null $PWD/broken_local_ecmwf $mode
    done
fi

# The missing file is met while an index, and while a fieldset, is made
check null $PWD/broken_short_name fieldset_index
check null $PWD/bad_boot fieldset_of_concept

# The functions which return nothing and take no handle
for definitions in does_not_exist bad_boot missing_include; do
    check null $PWD/$definitions void_functions
done
check handle $defs void_functions

# A logging procedure which dumps the action tree
for definitions in bad_boot missing_include; do
    check null $PWD/$definitions dump_from_log
done
check handle $defs dump_from_log

# The tools end with a message and an error. With a time limit: they must not go on for ever
limit=
if command -v timeout >/dev/null 2>&1; then
    limit="timeout 120"
fi

# Arguments: definitions tool arguments...
check_tool() {
    definitions=$1
    tool=$2
    shift 2
    set +e
    ECCODES_DEFINITION_PATH=$PWD/$definitions:$def_dir $limit ${tools_dir}/$tool "$@" >$tempOut 2>&1
    status=$?
    set -e
    # Not 0, not the time limit, not the end of the process by a signal (abort, segmentation fault)
    if [ $status -ne 0 ] && [ $status -ne 124 ] && [ $status -ne 134 ] && [ $status -ne 139 ] &&
        grep -q -E "not_there|Definitions files not found" $tempOut; then
        echo "PASS: $definitions $tool $*"
    else
        echo "FAIL: $definitions $tool $* (exit code $status)"
        tail -3 $tempOut | cut -c1-200
        failures=$((failures + 1))
    fi
}

overlay_with tools_boot grib2/boot.def "$include_missing"
cat $message $message >two.grib
echo 'print "[typeOfLevel]";' >rules
for definitions in tools_boot broken_concept; do
    check_tool $definitions grib_ls two.grib
    check_tool $definitions grib_get -p typeOfLevel two.grib
    check_tool $definitions grib_dump two.grib
    check_tool $definitions grib_filter rules two.grib
    check_tool $definitions grib_compare two.grib two.grib
    check_tool $definitions grib_index_build -k typeOfLevel -o out.idx two.grib
done
check_tool tools_boot grib_copy two.grib out.grib
check_tool tools_boot grib_set -s centre=98 two.grib out.grib
check_tool tools_boot grib_get_data two.grib
check_tool tools_boot grib_ls -B typeOfLevel two.grib

# The file is found missing while the last message is skipped: the end of the input is not a success
check_tool broken_short_name grib_ls -w shortName=zz $message
check_tool broken_short_name grib_ls -w shortName=zz two.grib

# Indexes which were made with complete definitions
${tools_dir}/grib_index_build -k typeOfLevel -o good.idx two.grib >/dev/null
for definitions in tools_boot missing_include; do
    check_tool $definitions grib_compare good.idx good.idx
done

# Second order packing needs a field which is not constant
# Not `seq -s,`: on macOS it ends with a comma
numbers=$(awk 'BEGIN { for (i = 1; i < 496; ++i) printf "%d,", i; print 496 }')
echo "set values={$numbers}; write;" >vary.rules
${tools_dir}/grib_filter -o varied.grib vary.rules two.grib
check_tool broken_second_order grib_set -r -s packingType=grid_second_order varied.grib out.grib
if [ $HAVE_PRODUCT_BUFR -eq 1 ]; then
    bufr=$proj_dir/samples/BUFR4.tmpl
    check_tool bad_boot bufr_ls $bufr
    check_tool bad_boot bufr_dump -p $bufr
    check_tool bad_boot bufr_get -p edition $bufr
    check_tool bad_boot bufr_copy $bufr out.bufr
    check_tool bad_boot bufr_set -s edition=4 $bufr out.bufr
    check_tool bad_boot bufr_compare $bufr $bufr
    check_tool bad_boot codes_bufr_filter rules $bufr
    check_tool bad_boot bufr_index_build -o out.bidx $bufr
fi
set -x

echo "Number of failures: $failures"
[ $failures -eq 0 ]

# Clean up
cd ..
rm -rf $tempDir
