#!/bin/sh

# DESCRIPTION: GRIB-552 New parameters for table 230: variable resolution systems

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=552
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
temp=$TMPDIR/temp.$my_ID.grib1

KEYS="paramId,shortName,units,name"

test_g1()
{
   paramID=$1
   expected=$2
   
   # Test with ECMWF sample grib
   $tools_dir/grib_set -s paramId=$paramID $sample1 $temp
   res=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$res" = "$paramID $expected" ]
}

#        paramId  shortName units name
test_g1  230020   "parcsvar J m**-2 Clear sky surface photosynthetically active radiation (variable resolution)"
test_g1  230050   "lspfvar s Large-scale precipitation fraction (variable resolution)"
test_g1  230213   "vimdvar kg m**-2 Vertically integrated moisture divergence (variable resolution)"
test_g1  230239   "csfvar m of water equivalent Convective snowfall (variable resolution)"
test_g1  230240   "lsfvar m of water equivalent Large-scale snowfall (variable resolution)"
test_g1  230080   "aco2neevar kg m**-2 Accumulated Carbon Dioxide Net Ecosystem Exchange (variable resolution)"
test_g1  230081   "aco2gppvar kg m**-2 Accumulated Carbon Dioxide Gross Primary Production (variable resolution)"
test_g1  230082   "aco2recvar kg m**-2 Accumulated Carbon Dioxide Ecosystem Respiration (variable resolution)"
test_g1  230129   "ssrdcvar J m**-2 Surface solar radiation downward clear-sky (variable resolution)"
test_g1  230130   "strdcvar J m**-2 Surface thermal radiation downward clear-sky (variable resolution)"
test_g1  230251   "pevvar m Potential evaporation (variable resolution)"

# Clean up
rm -f $temp
