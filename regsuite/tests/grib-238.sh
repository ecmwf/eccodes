#!/bin/sh

# DESCRIPTION: GRIB-238: Grib iterator on rotated latlon representation

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=238
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$this_test.txt

inputs="z.grb my.wind.grb"
for afile in $inputs; do
    f=$my_data/$afile
    num_msgs=`${tools_dir}/grib_count $f`
    [ "$num_msgs" = "1" ]

    grib_check_key_equals $f "gridType" "rotated_ll"

    ${tools_dir}/grib_get_data -F%f $f > $temp
    diff $my_ref/$afile.ref $temp >/dev/null

    # Nearest functionality disabled on rotated grids!
    set +e
    ${tools_dir}/grib_ls -l 0,0 $f >/dev/null 2>&1
    status=$?
    set -e
    [ $status != 0 ]

done

# Check on latitudes and longitudes
echo 'print "[latitudes!1%.2f]";' | ${tools_dir}/grib_filter - $my_data/z.grb > $temp

maxLat=`cat $temp | sort -g    | awk '/./{line=$0} END{print line}'`
minLat=`cat $temp | sort -g -r | awk '/./{line=$0} END{print line}'`
[ "$maxLat" = "65.17 " ]
[ "$minLat" = "44.15 " ]

echo 'print "[longitudes!1%.2f]";' | ${tools_dir}/grib_filter - $my_data/z.grb > $temp

maxLon=`cat $temp | sort -g    | awk '/./{line=$0} END{print line}'`
minLon=`cat $temp | sort -g -r | awk '/./{line=$0} END{print line}'`
[ "$maxLon" = "23.92" ]
[ "$minLon" = "-13.25 " ]

# Clean up
rm -f $temp
