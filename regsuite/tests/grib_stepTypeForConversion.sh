#!/bin/sh

# DESCRIPTION: StepTypeForConversion: Convert grib1 to grib2

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=StepTypeForConversion
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp1=$TMPDIR/temp.1.${my_ID}
temp2=$TMPDIR/temp.2.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

pids="
  8 9 20 44 45 47 49 50 51 52 55 56 57 58 121
  122 142 143 144 145 146 147 149 150 169 175 176 177 178 179 180 181 182
  189 195 196 197 201 202 205 208 209 210 211 212 213 228 239 240
  130232 162100 162101 162102 162103 162104 162105 162106 162107 162108
  162109 162110 162111 162112 162113 172146 172147 172169 172175 172176
  172177 172178 172179 228021 228022 228026 228027 228028 228051 228053
  228129 228130 228216 228226 228227 228251
"

for p in $pids; do
    ${tools_dir}/grib_set -s paramId=$p $sample1 $temp1
    ${tools_dir}/grib_set -s edition=2  $temp1   $temp2
    st=$( ${tools_dir}/grib_get -p stepType $temp2 )
    ok=0
    case $st in
        "min" | "max" | "accum" | "avg") ok=1;;
    esac
    if [ $ok -eq 0 ]; then
        echo "ERROR: $p has stepType = $st"
        exit 1
    fi
done

# Clean up
rm -f $temp1 $temp2
