#!/bin/sh

# DESCRIPTION: ECC-XXXX: Check duplicated shortNames

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-DUPLICATED-SHORTNAMES
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl
is_known=0

#-----------------
is_known_failure()
{
    _sn=$1

    known_list="
    cdct
    tcond
    tmax
    tsec
    "

    is_known=0
    for _k in $known_list; do
        if [ "$_sn" = "$_k" ]; then is_known=1; break; fi
    done
}
#-----------------

#all_shorts=`grep "'.*=" ${defs_dir}/grib2/shortName.def | sed -e 's/ = {//' -e "s:'::g" | sort`

wmo_file=$defs_dir/grib2/shortName.def
# ecmf_file=$defs_dir/grib2/localConcepts/ecmf/shortName.def

warned=0

echo Checking top-level WMO file $wmo_file
dsn=$(grep "^'" $wmo_file | tr -d " {='" | sort | uniq -c | sort -n | awk  '$1 > 1 {print $2}')
dup=0
for a_dsn in $dsn; do
    if [ "$a_dsn" != "~" ]; then
        is_known_failure $a_dsn
        if [ $is_known -eq 1 ]; then
            echo "WARNING: Check the duplicated shortName '$a_dsn' (This is a known case)"
            warned=1
        else
            echo
            echo "ERROR: Duplicated '$a_dsn'"
            echo
            dup=1
        fi
    fi
done

if [ $dup -eq 1 ]; then
    exit 1
fi
if [ "$warned" != "0" ]; then
    echo "No errors but do check those warnings"
fi

# Clean up
rm -f $temp

