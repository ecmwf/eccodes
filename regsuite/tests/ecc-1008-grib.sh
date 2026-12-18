#!/bin/sh

# DESCRIPTION: ECC-1008: ParamIDs 210247-210249 become 0 if you set STREAM=ELDA

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1008
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample=$samples_dir/reduced_gg_pl_200_grib2.tmpl

# First try the original case
# -----------------------------
input=$my_data/pid210247.grib2
${tools_dir}/grib_set -s stream=elda $input $temp
grib_check_key_equals $temp paramId 210247


# Now try several params/streams
# ------------------------------
streams="enda elda ewla"
pids="210247 210248 210249
      215205 215210 215189 215190
      215203 215204"

for _p in $pids; do
    #echo "Doing PID $_p"
    for _s in $streams; do
        #echo "Doing stream $_s"
        ${tools_dir}/grib_set -s paramId=$_p,stream=$_s $sample $temp
        # When we switch to these streams, an ensemble PDTN must be chosen i.e. has perturbationNumber
        grib_check_key_equals $temp "perturbationNumber,paramId" "0 $_p"

        # All the parameters are types of AEROSOL
        pdtn=`${tools_dir}/grib_get -p productDefinitionTemplateNumber $temp`
        [ "$pdtn" = "45" -o "$pdtn" = "49" ]
    done
done


rm -f $temp
