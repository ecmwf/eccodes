#!/bin/sh

# DESCRIPTION: GRIB-885: GRIB2 EFAS parameters should use WMO codes

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=885
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$my_ID.grib
tempSample=$TMPDIR/temp.sample.$my_ID.grib

$tools_dir/grib_set -s centre=250 $sample2 $tempSample

KEYS="shortName,units,name"

g2_test()
{
    paramID=$1
    sample=$2
    expected=$3
    
    $tools_dir/grib_set -s paramId=$paramID $sample $temp
    k=`$tools_dir/grib_get -p $KEYS $temp`
    [ "$k" = "$expected" ]
    disc=`$tools_dir/grib_get -p discipline $temp`
    [ "$disc" != "192" ]
}

g2_wmo()
{
   paramID=$1
   expected=$2

   # Test with ECMWF grib2 sample
   g2_test $paramID $sample2 "$expected"

   # Test with generic grib2 sample
   g2_test $paramID $tempSample "$expected"
}


#########################
# shortName   units   name
g2_wmo 240011 "chcross m**2 Cross sectional area of flow in channel"
g2_wmo 240012 "chside m**3 s**-1 m**-1 Side flow into river channel"
g2_wmo 240013 "dis m**3 s**-1 Discharge from rivers or streams"
g2_wmo 240014 "rivsto m**3 River storage of water"
g2_wmo 240015 "fldsto m**3 Floodplain storage of water"
# g2_wmo 240016 "fldfrc (0 - 1) Water fraction"
g2_wmo 240017 "dslr Integer Days since last observation"
g2_wmo 240018 "frost K Frost index"

g2_wmo 240020 "woss kg m**-2 Depth of water on soil surface"
g2_wmo 240021 "tpups kg m**-2 Upstream accumulated precipitation"
g2_wmo 240022 "smups kg m**-2 Upstream accumulated snow melt"
g2_wmo 240026 "sd_elev kg m**-2 Snow depth at elevation bands"

g2_wmo 240028 "gwus kg m**-2 Groundwater upper storage"
g2_wmo 240029 "gwls kg m**-2 Groundwater lower storage"


# Clean up
rm -f $temp
rm -f $tempSample

