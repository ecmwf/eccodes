#!/bin/sh

# DESCRIPTION: GRIB-315 GRIB-API addition of WMO GRIB Edition2 MasterTableVersionNumber10

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GRIB-315
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/x.$this_test.grib2
filt=$TMPDIR/$this_test.filter
tmpout1=$TMPDIR/temp1.$this_test.out
tmpout2=$TMPDIR/temp2.$this_test.out
sample=$samples_dir/GRIB2.tmpl

##########################################
# Transverse Mercator
##########################################
$tools_dir/grib_set -s gridDefinitionTemplateNumber=12 $sample $temp
result=`$tools_dir/grib_get -p gridType $temp`
[ "$result" = "transverse_mercator" ]

$tools_dir/grib_ls -p LaR,LoR,XR,YR $temp >/dev/null


##########################################
# General Unstructured Grid
##########################################
$tools_dir/grib_set -s gridDefinitionTemplateNumber=101 $sample $temp
result=`$tools_dir/grib_get -p gridType $temp`
[ "$result" = "unstructured_grid" ]

$tools_dir/grib_ls -p numberOfGridUsed,uuidOfHGrid:s,numberOfGridInReference $temp > $tmpout1

# Also test GRIB-387
$tools_dir/grib_ls -p numberOfGridUsed,uuidOfHGrid,numberOfGridInReference $temp   > $tmpout2
diff $tmpout1 $tmpout2


###########################################
# Generalized vertical height coordinates
##########################################
vgrid_level=$my_data/vgrid/level.grb
# Upgrade grib2 tablesVersion to 10 so we pick up the new code tables
$tools_dir/grib_set -s tablesVersion=10 $vgrid_level $temp
result=`$tools_dir/grib_get -wcount=1 -p typeOfFirstFixedSurface,nlev,numberOfVGridUsed $temp`
[ "$result" = "150 3 31" ]
result=`$tools_dir/grib_get -wcount=1 -p typeOfLevel $temp`
[ "$result" = "generalVertical" ]

# There aint no PV here!
result=`$tools_dir/grib_get -wcount=1 -p PVPresent $temp`
[ "$result" = "0" ]

# NV has to be 6 according to WMO spec
result=`$tools_dir/grib_get -wcount=1 -p NV $temp`
[ "$result" = "6" ]


# Snow layers
$tools_dir/grib_set -s typeOfLevel=snow $sample $temp
result=`$tools_dir/grib_get -p typeOfFirstFixedSurface,typeOfSecondFixedSurface $temp`
[ "$result" = "114 255" ]
$tools_dir/grib_set -s typeOfLevel=snowLayer $sample $temp
result=`$tools_dir/grib_get -p typeOfFirstFixedSurface,typeOfSecondFixedSurface $temp`
[ "$result" = "114 114" ]

# Do grib1 migration test
# Should not need to do
#   set NV=6;
#   set typeOfFirstFixedSurface=150;
# setting typeOfLevel does it automatically.
#
cat >$filt <<EOF
set edition=2;
set typeOfLevel="generalVertical";
set nlev=41.0;
set numberOfVGridUsed=13.0;
write;
EOF
input=$my_data/hhl.small.grb1
$tools_dir/grib_filter -o $temp $filt $input
result=`$tools_dir/grib_get -p typeOfFirstFixedSurface,NV,nlev,numberOfVGridUsed $temp`
[ "$result" = "150 6 41 13" ]

# Now with grib_set
$tools_dir/grib_set -s edition=2,genVertHeightCoords=1,typeOfFirstFixedSurface=150,NV=6,nlev=41.0 $input $temp
result=`$tools_dir/grib_get -p typeOfFirstFixedSurface,NV,nlev $temp`
[ "$result" = "150 6 41" ]

$tools_dir/grib_set -s edition=2,genVertHeightCoords=1,typeOfLevel=generalVertical,nlev=41.0 $input $temp
result=`$tools_dir/grib_get -p typeOfFirstFixedSurface,NV,nlev $temp`
[ "$result" = "150 6 41" ]

# Now filter to test changing PDTN as well as type of level
cat >$filt <<EOF
set productDefinitionTemplateNumber=11;
set typeOfLevel="generalVertical";
set nlev=666;
write;
EOF
input=$sample
$tools_dir/grib_filter -o $temp $filt $input
result=`$tools_dir/grib_get -p productDefinitionTemplateNumber,typeOfFirstFixedSurface,NV,nlev $temp`
[ "$result" = "11 150 6 666" ]

rm -f $temp $filt
rm -f $tmpout1 $tmpout2
