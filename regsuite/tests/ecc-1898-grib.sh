#!/bin/sh

# DESCRIPTION: ECC-1898: GRIB: Key 'levelist' persists despite being taken out of the mars namespace

. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1898
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}.json
tempGrib=$TMPDIR/temp.test.${my_ID}.grib
tempErrs=$TMPDIR/temp.test.${my_ID}.errs

if [ ! -d "$defs_dir" ]; then
    regsuite_skip "No definitions dir found (perhaps MEMFS)"
fi

# Check combinations
# For now only do type=an or fc
# -----------------------------
i=0
for edition in 1 2; do
  sample=$samples_dir/reduced_gg_pl_32_grib${edition}.tmpl
  for cfg in $defs_dir/mars/grib.*.*.def; do
    b=$(basename $cfg)
    # Each file should be of the form grib.$stream.$type.def
    stream=$(echo $b | awk -F. '{print $2}')
    type=$(echo $b | awk -F. '{print $3}')
    if [ $stream != "xwda" ]; then
      if [ $type = "fc" -o $type = "an" ]; then
        ${tools_dir}/grib_set -s stream=$stream,type=$type ${sample} $tempGrib
        ${tools_dir}/grib_ls -jm $tempGrib > $temp 2>$tempErrs
        #${tools_dir}/grib_ls -jm $tempGrib > ${my_ref}/grib${edition}/$b.json # update json reference files
        if [ -f "${my_ref}/grib${edition}/$b.json" ]; then
          diff ${my_ref}/grib${edition}/$b.json $temp
        fi
        i=$((i + 1))
      fi
    fi
  done
done
echo "Checked $i files"

# Clean up
rm -f $temp $tempGrib $tempErrs
