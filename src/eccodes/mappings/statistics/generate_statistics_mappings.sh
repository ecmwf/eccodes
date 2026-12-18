#!/bin/sh
# SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0
#
# Generate the param tables used by StatisticsMappings.cc.
#
# Reads ecCodes GRIB2 paramId definition files (e.g. definitions/grib2/paramId.def). Records the
# typeOfStatisticalProcessing of every paramId (none means instantaneous, Instant) and groups the
# paramIds whose GRIB2 keys are identical except for typeOfStatisticalProcessing (variants).
# Entries with discipline 192 are skipped: they are the ECMWF local encoding of GRIB1 params in GRIB2
# (parameterCategory is the GRIB1 table, parameterNumber the GRIB1 parameter), and only params that exist
# in GRIB2 are mapped.
#
# With a warning:
#   - paramIds whose typeOfStatisticalProcessing is not one of slot_codes below (e.g. [102,x]) are
#     recorded as statistical without a type (kNoType) and in no group;
#   - paramIds whose entries disagree on typeOfStatisticalProcessing are left out;
#   - ambiguous groups (several paramIds for one typeOfStatisticalProcessing, or a paramId in more
#     than one group) are left out; their paramIds stay in kParams without a group. Groups found more
#     than once with the same paramIds (definitions in several files) are kept once.
#
# The output, to be included in StatisticsMappings.cc after the definitions of ParamEntry, kNoGroup
# and kNoType, defines:
#   kSlotCodes: the typeOfStatisticalProcessing code of each slot (slot_codes below);
#   ParamGroup: the paramId of each variant of one group, by slot, or 0 if the group has no such variant;
#   kGroups:    one ParamGroup per group of at least two variants, in order of their smallest paramId;
#   kParams:    one ParamEntry {paramId, group index or kNoGroup, slot or kNoType} per paramId,
#               sorted by paramId.
#
# Usage: generate_statistics_mappings.sh OUTPUT DEFINITION_FILE [DEFINITION_FILE ...]
#
# Only POSIX sh, awk, sort and cut are used.

set -e

name=generate_statistics_mappings.sh

# Codes of the enumerators of eccodes::mappings::TypeOfStatisticalProcessing, one slot each, Instant (255)
# last. Keep in step with the enum in StatisticsMappings.h; StatisticsMappings.cc checks this at compile time.
slot_codes="0 1 2 3 6 100 101 255"

if [ $# -lt 2 ]; then
    echo "usage: $name OUTPUT DEFINITION_FILE [DEFINITION_FILE ...]" >&2
    exit 1
fi

output=$1
shift

for file in "$@"; do
    if [ ! -r "$file" ]; then
        echo "$name: error: cannot read '$file'" >&2
        exit 1
    fi
done

rows=$output.rows.tmp
groups=$output.groups.tmp
types=$output.types.tmp
trap 'rm -f "$rows" "$groups" "$types"' EXIT

# Writes to $rows one line per group: "<smallest paramId><TAB><paramId of each slot, 0 if missing>",
# and to $types one line per paramId: "<paramId> <slot or kNoType>".
awk -v name="$name" -v slot_codes="$slot_codes" -v types="$types" '
function trim(s) {
    sub(/^[ \t\r\n]+/, "", s)
    sub(/[ \t\r\n]+$/, "", s)
    return s
}

function warn(message) {
    print name ": warning: " message | "cat 1>&2"
}

# Record the entry of one paramId, whose body is the text between the braces.
function entry(param, body,    n, parts, i, eq, key, value, keys, nkeys, j, tmp, group, tosp) {
    tosp = "255"
    nkeys = 0
    n = split(body, parts, ";")
    for (i = 1; i <= n; i++) {
        eq = index(parts[i], "=")
        if (eq == 0) continue
        key = trim(substr(parts[i], 1, eq - 1))
        value = trim(substr(parts[i], eq + 1))
        if (key == "typeOfStatisticalProcessing") {
            tosp = value
            continue
        }
        if (key == "discipline" && value == "192") return  # a GRIB1 param in GRIB2, see above
        keys[++nkeys] = key "=" value
    }
    if (!(param in typeOf)) {
        typeOf[param] = tosp
    } else if (typeOf[param] != tosp) {
        conflicting[param] = conflicting[param] " " tosp
    }

    if (!(tosp in enumerator)) {
        if (!(param in untyped)) {
            untyped[param] = 1
            if (!(tosp in untypedParams)) untypedCodes[++nuntypedCodes] = tosp
            untypedParams[tosp] = (tosp in untypedParams) ? untypedParams[tosp] " " param : param
        }
        return
    }

    # Sort the keys (insertion sort; entries have only a few keys) to get a canonical group name.
    for (i = 2; i <= nkeys; i++) {
        tmp = keys[i]
        for (j = i - 1; j >= 1 && keys[j] > tmp; j--) keys[j + 1] = keys[j]
        keys[j + 1] = tmp
    }
    group = ""
    for (i = 1; i <= nkeys; i++) group = group keys[i] ";"

    if (!(group in known)) {
        known[group] = 1
        groups[++ngroups] = group
    }
    if ((group, tosp, param) in seen) return  # same paramId defined identically in several files
    seen[group, tosp, param] = 1
    if (!((group, tosp) in count)) variants[group]++
    count[group, tosp]++
    params[group, tosp] = ((group, tosp) in params) ? params[group, tosp] " " param : param
}

BEGIN {
    ncodes = split(slot_codes, codes, " ")
    for (i = 1; i <= ncodes; i++) enumerator[codes[i]] = i - 1
    inside = 0
}

# Inside an entry: collect its lines (this rule comes first, so it skips the opening line).
inside {
    body = body "\n" $0
}

# Opening line of an entry: the quoted paramId followed by "= {"
!inside && /^[ \t]*\047[0-9]+\047[ \t]*=[ \t]*\{/ {
    param = $0
    sub(/^[ \t]*\047/, "", param)
    sub(/\047.*$/, "", param)
    body = substr($0, index($0, "{") + 1)
    inside = 1
}

# Closing brace: record the entry.
inside && index(body, "}") > 0 {
    entry(param, substr(body, 1, index(body, "}") - 1))
    inside = 0
}

END {
    for (i = 1; i <= nuntypedCodes; i++) {
        warn("typeOfStatisticalProcessing " untypedCodes[i] " is not in TypeOfStatisticalProcessing; " \
             "recording as statistical without a type: " untypedParams[untypedCodes[i]])
    }
    for (param in typeOf) {
        if (param in conflicting) {
            warn("leaving out paramId " param ", whose entries disagree on typeOfStatisticalProcessing: " \
                 typeOf[param] conflicting[param])
            continue
        }
        print param, ((typeOf[param] in enumerator) ? enumerator[typeOf[param]] : "kNoType") > types
    }

    # Skip groups with several paramIds for one typeOfStatisticalProcessing.
    for (g = 1; g <= ngroups; g++) {
        group = groups[g]
        if (variants[group] < 2) continue
        ambiguous = ""
        for (c = 1; c <= ncodes; c++) {
            if (count[group, codes[c]] > 1) ambiguous = ambiguous " " codes[c] ":[" params[group, codes[c]] "]"
        }
        if (ambiguous != "") {
            warn("skipping group with several paramIds for one typeOfStatisticalProcessing:" ambiguous)
            continue
        }
        # The same paramIds can be grouped twice when they are defined in several files with different
        # keys (e.g. WMO and local chemical definitions): keep such identical groups once.
        slots = ""
        for (c = 1; c <= ncodes; c++) slots = slots " " (((group, codes[c]) in params) ? params[group, codes[c]] : 0)
        slots = substr(slots, 2)
        if (slots in distinct) continue
        distinct[slots] = 1
        usable[++nusable] = slots
        n = split(slots, members, " ")
        for (i = 1; i <= n; i++) if (members[i] != 0) groupsOf[members[i]]++
    }

    # Skip groups sharing a paramId with another group, and print the others.
    for (u = 1; u <= nusable; u++) {
        slots = usable[u]
        shared = ""
        smallest = ""
        n = split(slots, members, " ")
        for (i = 1; i <= n; i++) {
            param = members[i]
            if (param == 0) continue
            if (groupsOf[param] > 1 || (param in conflicting)) shared = shared " " param
            if (smallest == "" || param + 0 < smallest + 0) smallest = param
        }
        if (shared != "") {
            warn("skipping group whose paramIds" shared " also belong to another group or disagree on their type")
            continue
        }
        print smallest "\t" slots
    }
}
' "$@" > "$rows"

if [ ! -s "$rows" ]; then
    echo "$name: error: no variant groups found in $*" >&2
    exit 1
fi

# Group index = line number - 1, in order of the smallest paramId of each group.
sort -n "$rows" | cut -f2- > "$groups"

{
    echo "// Generated by $name, do not edit."
    echo "// Source files:"
    for file in "$@"; do
        echo "//   ${file#*/definitions/}"
    done
    echo "// clang-format off"
    echo
    echo "// typeOfStatisticalProcessing code of each slot."
    echo "constexpr long kSlotCodes[] = {$(echo $slot_codes | sed 's/ /, /g')};"
    echo
    echo "// paramId of each variant, by slot; 0 if the group has no such variant."
    echo "using ParamGroup = std::array<std::int32_t, std::size(kSlotCodes)>;"
    echo
    echo "constexpr ParamGroup kGroups[] = {"
    awk '{ line = $1; for (i = 2; i <= NF; i++) line = line ", " $i; print "    {{" line "}}," }' "$groups"
    echo "};"
    echo
    echo "// {paramId, index in kGroups or kNoGroup, slot or kNoType}, sorted by paramId."
    echo "constexpr ParamEntry kParams[] = {"
    awk 'NR == FNR { for (i = 1; i <= NF; i++) if ($i != 0) group[$i] = FNR - 1; next }
         { print $1, (($1 in group) ? group[$1] : "kNoGroup"), $2 }' "$groups" "$types" |
        sort -n |
        awk '{ print "    {" $1 ", " $2 ", " $3 "}," }'
    echo "};"
    echo
    echo "// clang-format on"
} > "$output"
