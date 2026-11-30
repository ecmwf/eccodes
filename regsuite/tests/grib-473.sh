#!/bin/sh

# DESCRIPTION: GRIB-473 Parameters for MACC-II Usage

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=473
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$my_ID.grib2

KEYS="paramId,shortName,units,name"

testp()
{
   paramID=$1
   expected=$2
   
   # Test with ECMWF sample grib
   $tools_dir/grib_set -s paramId=$paramID $sample1 $temp
   res=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$res" = "$paramID $expected" ]

   $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
   res=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$res" = "$paramID $expected" ]
}

# Not all the 60 or so params are tested here! just a subset
#     paramId shortName units name
testp 217003 "h2o2 kg kg**-1 Hydrogen peroxide"
testp 218023 "tc_ch3cocho kg m**-2 Total column methyl glyoxal"
testp 218056 "tc_noxa kg m**-2 Total column nitrogen oxides Transp"
testp 219042 "e_ch3oh kg m**-2 s**-1 Methanol emissions"
testp 219052 "e_ch3coch3 kg m**-2 s**-1 Acetone emissions"
testp 221001 "dv_go3 m s**-1 Ozone deposition velocity"
testp 221053 "dv_aco2 m s**-1 Acetone product deposition velocity"

# New aerosol params
testp 210243 "vsuaod550 ~ Volcanic sulphate aerosol optical depth at 550 nm"
testp 210244 "vashaod550 ~ Volcanic ash optical depth at 550 nm"
testp 210245 "taedec550 m**-1 Profile of total aerosol dry extinction coefficient"
testp 210246 "taedab550 m**-1 Profile of total aerosol dry absorption coefficient"

# Renamed parameters
testp 210098 "nofrp ~ Number of positive FRP pixels per grid cell"
testp 210119 "mami m Mean height of maximum injection"
testp 210242 "apb m Plume bottom height above surface"

testp 210012 "aermr12 kg kg**-1 SO2 precursor mixing ratio"
testp 210013 "aermr13 kg kg**-1 Volcanic ash aerosol mixing ratio"
testp 210014 "aermr14 kg kg**-1 Volcanic sulphate aerosol mixing ratio"
testp 210015 "aermr15 kg kg**-1 Volcanic SO2 precursor mixing ratio"


# Clean up
rm -f $temp
