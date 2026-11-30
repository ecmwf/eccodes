#!/bin/sh

# DESCRIPTION: GRIB-427 Missing grib api parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=427
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$my_ID.grib2
sample2=$TMPDIR/sample.$my_ID.grib2

KEYS="paramId,shortName,name,units"

testp()
{
   paramID=$1
   expected_shortName=$2
   expected_name=$3
   expected_units=$4
   
   # First test with ECMWF sample grib
   $tools_dir/grib_set -s paramId=$paramID $sample $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$paramID $expected_shortName $expected_name $expected_units" ]
   
   # Test with another centre
   $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$paramID $expected_shortName $expected_name $expected_units" ]
   
}

$tools_dir/grib_set -s centre=250 $sample $sample2

#     paramID  shortName   name                                              units
testp 260530   "~"        "Scaled radiance"                                  Numeric
testp 260531   "~"        "Scaled albedo"                                    Numeric
testp 260532   "~"        "Scaled brightness temperature"                    Numeric
testp 260533   "~"        "Scaled precipitable water"                        Numeric
testp 260534   "~"        "Scaled lifted index"                              Numeric
testp 260535   "~"        "Scaled cloud top pressure"                        Numeric
testp 260536   "~"        "Scaled skin temperature"                          Numeric
testp 260537   "~"        "Cloud mask"                                       "(Code table 4.217)"
testp 260538   "~"        "Pixel scene type"                                 "(Code table 4.218)"
testp 260539   "~"        "Fire detection indicator"                         "(Code table 4.223)"

testp 260550   "~"        "Cloudy radiance (with respect to wave number)"    "W m**-1 sr**-1"
testp 260551   "~"        "Clear-sky radiance (with respect to wave number)" "W m**-1 sr**-1"
testp 260552   "~"        "Wind speed"                                       "m s**-1"
testp 260553   "~"        "Aerosol optical thickness at 0.635 um"            dimensionless
testp 260554   "~"        "Aerosol optical thickness at 0.810 um"            dimensionless
testp 260555   "~"        "Aerosol optical thickness at 1.640 um"            dimensionless
testp 260556   "~"        "Angstrom coefficient"                             dimensionless


# Clean up
rm -f $temp $sample2
