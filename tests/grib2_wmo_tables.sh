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

# Consistency checks for the integration of a new version of the WMO GRIB2 code tables
# (definitions/grib2/tables/<tablesVersionLatest>), compared with the previous version.
# See ECC-2277 (version 37) for an example of such an integration.
#
# HowTo: integrate a new WMO GRIB2 tables version (example: new N=38, previous P=37)
# -------------------------------------------------------------------------------
# WMO publishes new versions in May and November: https://wis.wmo.int/machine-readable-codes/
# Do NOT copy the generated tables as they are: ecCodes has many intended differences
# (wording, local entries, "# N Reserved" comments, C14 content...). Apply only the WMO changes.
#
#   W=/tmp/wmo && mkdir -p $W && cd $W
#   U=https://wis.wmo.int/machine-readable-codes
#   curl -sfLO $U/GRIB2/v37.zip && curl -sfLO $U/GRIB2/v38.zip && curl -sfLO $U/CCT/v2026-12-01.zip
#   for z in *.zip; do python3 -m zipfile -e $z .; done
#   for v in 37 38; do      # generate the raw WMO tables of both versions
#       (cd GRIB2-$v/txt && perl $REPO/definitions/csv_2_tsv.pl CodeFlag.txt)
#       mkdir -p wmo$v && (cd wmo$v && perl $REPO/definitions/create_grib2_codetables.pl < ../GRIB2-$v/txt/CodeFlag.txt.tsv)
#   done
#   diff -ruN wmo37 wmo38 > wmo.patch                  # all WMO changes: review every hunk
#   cp -r $REPO/definitions/grib2/tables/37 $REPO/definitions/grib2/tables/38
#   (cd $REPO/definitions/grib2/tables/38 && patch -p1 --no-backup-if-mismatch < $W/wmo.patch)
#
# Then by hand:
#   - New lines: "N N Reserved" -> "# N Reserved"; remove non-ASCII characters (en dash, curly
#     quotes, Greek letters, U+202F), HTML entities (except &Sigma;/&Delta;
#     in C14 40000/40001), double and trailing spaces.
#   - tables/1.0.table (WMO's version is outdated): 38 = "Version implemented on DD Month YYYY",
#     39 = "Pre-operational to be implemented by next amendment", "# 40-254 Future versions";
#     copy it to tables/38/1.0.table.
#   - C14: python3 $REPO/definitions/parse_C14.py CCT-*/xml/C14.xml -> body of 38/4.230.table
#     and 38/4.233.table (identical apart from the title line).
#   - grib2/boot.def: tablesVersionLatest = 38 (and tablesVersionLatestOfficial = 38 if official).
#   - Run this test, grib2_version, grib2_templates and the full ctest.
#
# Follow-up work:
#   - Templates: every new code in 3.1/4.0/5.0 needs a template.X.N.def (from the DGOV
#     feature/FT<year>-<n> branches, e.g. feature/ft2026-2 for version 38).
#   - Concepts: new PDTs in paramtypeConcept.def (statistical ones also in timespanConcept.def).
#   - New parameters in 4.2.*.table: paramId/shortName/name/units if needed by ECMWF.
#   - Report mistakes in the published tables to WMO (e.g. outdated Code table 1.0).

label="grib2_wmo_tables_test"
if [ ! -d "$ECCODES_DEFINITION_PATH" ]; then
    echo "Test $0 disabled. No definitions directory"
    exit 0
fi

# A Windows checkout can have CR LF line endings, which this test reports as errors
if [ $ECCODES_ON_WINDOWS -eq 1 ]; then
    echo "$0: This test is currently disabled on Windows"
    exit 0
fi

tempText=temp.$label.txt
sample2=$ECCODES_SAMPLES_PATH/GRIB2.tmpl
grib2_dir="$ECCODES_DEFINITION_PATH/grib2"
tables_dir="$grib2_dir/tables"
templates_dir="$grib2_dir/templates"

latest=`${tools_dir}/grib_get -p tablesVersionLatest $sample2`
official=`${tools_dir}/grib_get -p tablesVersionLatestOfficial $sample2`
prev=$((latest - 1))
latest_dir="$tables_dir/$latest"
prev_dir="$tables_dir/$prev"

# Keep the log short: the checks below loop over all table files
set +x

num_errors=0
error()
{
    echo "ERROR: $*"
    num_errors=$((num_errors + 1))
}

# Print the meaning (3rd column onwards) of a code in a table file
meaning_of()
{
    awk -v c="$2" '$0 !~ /^#/ && $1 == c { $1 = ""; $2 = ""; sub(/^ +/, ""); print; exit }' "$1"
}

# Print the numeric codes of a table file that are real entries (no Missing/Reserved)
numeric_codes_of()
{
    awk '$0 !~ /^#/ && $1 ~ /^[0-9]+$/ && $3 != "Missing" && $3 != "Reserved" { print $1 }' "$1"
}

echo "tablesVersionLatest=$latest tablesVersionLatestOfficial=$official"

# ---------------------------------------------------------------------------
# 1. Directories and boot.def keys
# ---------------------------------------------------------------------------
[ -d "$latest_dir" ] || error "Directory $latest_dir does not exist"
[ -d "$prev_dir" ]   || error "Directory $prev_dir does not exist"
if [ $num_errors -ne 0 ]; then
    exit 1
fi
if [ "$official" != "$latest" ] && [ "$official" != "$prev" ]; then
    error "boot.def: tablesVersionLatestOfficial=$official must be $latest or $prev (tablesVersionLatest=$latest)"
fi

# ---------------------------------------------------------------------------
# 2. Code table 1.0 (GRIB master tables version number)
#    WMO's CodeFlag.txt is not reliable for this table, so it is maintained by hand.
# ---------------------------------------------------------------------------
if ! cmp -s "$tables_dir/1.0.table" "$latest_dir/1.0.table"; then
    error "$tables_dir/1.0.table and $latest_dir/1.0.table differ"
fi
t10="$tables_dir/1.0.table"
preop="Pre-operational to be implemented by next amendment"
m_prev=`meaning_of $t10 $prev`
m_latest=`meaning_of $t10 $latest`
m_next=`meaning_of $t10 $((latest + 1))`
implemented_re='^Version implemented on [0-9][0-9]* [A-Z][a-z]* [0-9][0-9][0-9][0-9]$'

echo "$m_prev" | grep -q "$implemented_re" || error "1.0.table: entry $prev is '$m_prev', expected 'Version implemented on DD Month YYYY'"
if [ "$official" = "$latest" ]; then
    echo "$m_latest" | grep -q "$implemented_re" || error "1.0.table: entry $latest is '$m_latest', expected 'Version implemented on DD Month YYYY'"
    [ "$m_next" = "$preop" ] || error "1.0.table: entry $((latest + 1)) is '$m_next', expected '$preop'"
    future="$((latest + 2))-254 Future versions"
else
    [ "$m_latest" = "$preop" ] || error "1.0.table: entry $latest is '$m_latest', expected '$preop'"
    [ -z "$m_next" ] || error "1.0.table: unexpected entry $((latest + 1)) '$m_next'"
    future="$((latest + 1))-254 Future versions"
fi
grep -q "^# $future\$" $t10 || error "1.0.table: missing line '# $future'"

# ---------------------------------------------------------------------------
# 3. Nothing from the previous version is lost
#    (files not published by WMO, e.g. 4.192.table, and local entries,
#     e.g. second order packing in 5.0.table, must be copied by hand)
# ---------------------------------------------------------------------------
for f in `cd $prev_dir && ls -- *.table`; do
    if [ ! -f "$latest_dir/$f" ]; then
        error "$f exists in version $prev but not in version $latest"
        continue
    fi
    # Codes defined in the previous version (not Reserved/Missing) must still be defined
    awk -v f="$f" '
        $0 ~ /^#/ || NF < 2 { next }
        NR == FNR { if ($3 != "Reserved" && $3 != "Missing") old[$1] = $0; next }
        { new[$1] = 1 }
        END { for (c in old) if (!(c in new)) printf "ERROR: %s: code %s removed (was: %s)\n", f, c, old[c] }
    ' "$prev_dir/$f" "$latest_dir/$f" > $tempText
    if [ -s $tempText ]; then
        cat $tempText
        num_errors=$((num_errors + `wc -l < $tempText`))
    fi
done

# ---------------------------------------------------------------------------
# 4. Format of all tables of the latest version
#    - no TAB, CR or trailing white space
#    - entries have the form "code abbreviation meaning...", with a numeric code
#      (catches WMO placeholders like "  (See Common Code table C-14)" in 4.230/4.233)
#    - no duplicate entries (flag tables have several entries per bit: "bit value meaning")
#    - no non-ASCII characters (WMO texts contain e.g. en dashes, narrow no-break
#      spaces, Greek letters), except accented Latin letters in proper names
#    - no HTML entities (WMO's C14.xml contains e.g. &alpha;), except &Sigma; and &Delta;,
#      which WMO uses in the formulas of C14 codes 40000 and 40001 (kept as published)
# ---------------------------------------------------------------------------
LC_ALL=C awk '
    FNR == 1 { delete seen }
    {
        line = $0
        if (line ~ /\t/)          printf "ERROR: %s:%d: TAB character\n", FILENAME, FNR
        if (line ~ /\r/)          printf "ERROR: %s:%d: CR character\n", FILENAME, FNR
        if (line ~ /[ ]$/)        printf "ERROR: %s:%d: trailing white space\n", FILENAME, FNR
        s = line
        # Accented Latin letters U+00C0-U+00FF (except U+00D7 and U+00F7), e.g. in 4.333.table
        gsub(/\303[\200-\226\230-\266\270-\277]/, "", s)
        if (s ~ /[\200-\377]/)    printf "ERROR: %s:%d: non-ASCII character: %s\n", FILENAME, FNR, line
        s = line
        gsub(/&(Sigma|Delta);/, "", s)
        if (s ~ /&[A-Za-z]+;/)    printf "ERROR: %s:%d: HTML entity: %s\n", FILENAME, FNR, line
        if (line ~ /^#/ || line ~ /^[ ]*$/) next
        if (line !~ /^[0-9]/)     printf "ERROR: %s:%d: entry does not start with a code: %s\n", FILENAME, FNR, line
        if (NF < 3)               printf "ERROR: %s:%d: expected \"code abbreviation meaning\": %s\n", FILENAME, FNR, line
        key = $1 " " $2
        if (key in seen)          printf "ERROR: %s:%d: duplicate entry %s\n", FILENAME, FNR, key
        seen[key] = 1
    }
' $latest_dir/*.table > $tempText
if [ -s $tempText ]; then
    cat $tempText
    num_errors=$((num_errors + `wc -l < $tempText`))
fi

# ---------------------------------------------------------------------------
# 5. Code tables 4.230 and 4.233 both come from Common Code Table C14:
#    they must be identical except for the title line
# ---------------------------------------------------------------------------
sed 1d $latest_dir/4.230.table > $tempText.230
sed 1d $latest_dir/4.233.table > $tempText.233
if ! cmp -s $tempText.230 $tempText.233; then
    diff $tempText.230 $tempText.233 || true
    error "4.230.table and 4.233.table differ (apart from the title line)"
fi
rm -f $tempText.230 $tempText.233

# ---------------------------------------------------------------------------
# 6. Every grid, product and data representation template listed in the code tables
#    must have a definition file (templates come from the DGOV feature/FT<year>-<n> branches)
# ---------------------------------------------------------------------------
check_templates()
{
    table=$1
    prefix=$2
    for c in `numeric_codes_of $latest_dir/$table`; do
        [ -f "$templates_dir/$prefix.$c.def" ] || error "Code table $table lists $c, but $prefix.$c.def does not exist"
    done
}
# WMO lists single reserved codes as entries ("52 52 Reserved"); in the template tables they
# must be comments ("# 52 Reserved"), as they have no template
for table in 3.1.table 4.0.table 5.0.table; do
    for c in `awk '$0 !~ /^#/ && $3 == "Reserved" { print $1 }' $latest_dir/$table`; do
        error "$table: write the reserved code $c as a comment: '# $c Reserved'"
    done
done
check_templates 3.1.table template.3
check_templates 4.0.table template.4
check_templates 5.0.table template.5
check_templates 5.0.table template.7

# Every product definition template must have a paramtype
for c in `numeric_codes_of $latest_dir/4.0.table`; do
    grep -q "productDefinitionTemplateNumber=$c;" $grib2_dir/paramtypeConcept.def || \
        error "paramtypeConcept.def has no entry for productDefinitionTemplateNumber=$c"
done

# ---------------------------------------------------------------------------
# 7. Every code table referenced by the GRIB2 definitions must exist in the latest version
#    (ECC-2277 forgot the new 4.254.table, used by template.4.satellite_extended.def)
# ---------------------------------------------------------------------------
for t in `grep -rhoE "codetable\[[0-9]+\][^;]*\('[^'[]+\.table'[[:space:]]*,[[:space:]]*masterDir" $grib2_dir | \
          sed "s/.*('\([^']*\)'.*/\1/" | sort -u`; do
    [ -f "$latest_dir/$t" ] || error "$t is used in the definitions, but $latest_dir/$t does not exist"
done

# ---------------------------------------------------------------------------
# 8. Every code table referenced in the tables, e.g. "(Code table 4.256)", must exist
#    (create_grib2_codetables.pl used to drop tables with a subtitle, e.g. 4.256 in version 38)
# ---------------------------------------------------------------------------
for t in `cat $latest_dir/*.table | grep -oE '\(Code table [0-9][0-9.]*[0-9]\)' | \
          sed 's/(Code table \(.*\))/\1/' | sort -u`; do
    [ -f "$latest_dir/$t.table" ] || error "Code table $t is referenced in the tables, but $t.table does not exist"
done

rm -f $tempText

if [ $num_errors -ne 0 ]; then
    echo "$0: $num_errors error(s) in GRIB2 tables version $latest"
    exit 1
fi
echo "$0: GRIB2 tables version $latest OK"
