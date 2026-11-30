#!/bin/sh
# MACC parameters, GRIB-70
# DISABLED: disabled in the original regression suite

# Always source the include script
. ./include

##########################################################
#########################################################



this_test=MACC
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sampleECMF=$samples_dir/GRIB2.tmpl

temp1=$TMPDIR/macc.ecmf.grib2
temp2=$TMPDIR/macc.otra.grib2
sampleOTRA=$TMPDIR/GRIB2.otra.tmpl

testp()
{
	pid=$1
	shortName=$2
	name=$3
	units=$4
	expected="$name $units $pid $shortName"

	# ---------------------------------------------------------
	# Create new MACC params from non-ecmwf sample
	# ---------------------------------------------------------
	$tools_dir/grib_set -s paramId=$pid $sampleOTRA $temp2
	result=`$tools_dir/grib_get -p name,units,paramId,shortName $temp2`
	[ "$result" = "$expected" ]
	$tools_dir/grib_set -s shortName=$shortName $sampleOTRA $temp2
	result=`$tools_dir/grib_get -p name,units,paramId,shortName $temp2`
	[ "$result" = "$expected" ]
	# WMO check on discipline of the newly created gribs
	result=`$tools_dir/grib_get -p discipline $temp2`
	[ "$result" = "0" ]
	if [ $pid -gt 210060 ]; then
		$tools_dir/grib_get -p constituentType $temp2 > /dev/null
	else
		$tools_dir/grib_get -p aerosolType $temp2     > /dev/null
	fi

	# ---------------------------------------------------------
	# Create new MACC params from ECMWF sample
	# ---------------------------------------------------------
	$tools_dir/grib_set -s paramId=$pid $sampleECMF $temp1
	result=`$tools_dir/grib_get -p name,units,paramId,shortName $temp1`
	[ "$result" = "$expected" ]
	$tools_dir/grib_set -s shortName=$shortName $sampleECMF $temp1
	result=`$tools_dir/grib_get -p name,units,paramId,shortName $temp1`
	[ "$result" = "$expected" ]
	
	# WMO check on discipline of the newly created gribs
	result=`$tools_dir/grib_get -p discipline $temp1`
	[ "$result" = "0" ]
	
	if [ $pid -gt 210060 ]; then
		$tools_dir/grib_get -p constituentType $temp1 > /dev/null
	else
		$tools_dir/grib_get -p aerosolType $temp1     > /dev/null
	fi
	
	# -----------------------------------------------------
	# Decode old grib files created with old grib api
	# version using local concepts only (using non-WMO defs)
	# -----------------------------------------------------
	oldgrib=$my_data/macc.pid_$pid.grib2
	result=`$tools_dir/grib_get -p name,units,paramId,shortName $oldgrib`
	[ "$result" = "$expected" ]
	
	# Check on discipline for local ecmf params
	result=`$tools_dir/grib_get -p discipline $oldgrib`
	[ "$result" = "192" ]

}

# Create a sample using another centre (non-ecmf)
$tools_dir/grib_set -s centre=250 $sampleECMF $sampleOTRA

#     paramID  shortName  name                                             units
testp 210004   aermr04    "Dust Aerosol (0.03 - 0.55 um) Mixing Ratio"      "kg kg**-1"
testp 210005   aermr05    "Dust Aerosol (0.55 - 0.9 um) Mixing Ratio"       "kg kg**-1"
testp 210006   aermr06    "Dust Aerosol (0.9 - 20 um) Mixing Ratio"         "kg kg**-1"
testp 210001   aermr01    "Sea Salt Aerosol (0.03 - 0.5 um) Mixing Ratio"   "kg kg**-1"
testp 210002   aermr02    "Sea Salt Aerosol (0.5 - 5 um) Mixing Ratio"      "kg kg**-1"
testp 210003   aermr03    "Sea Salt Aerosol (5 - 20 um) Mixing Ratio"       "kg kg**-1"
testp 210007   aermr07    "Hydrophobic Organic Matter Aerosol Mixing Ratio" "kg kg**-1"
testp 210008   aermr08    "Hydrophilic Organic Matter Aerosol Mixing Ratio" "kg kg**-1"
testp 210009   aermr09    "Hydrophobic Black Carbon Aerosol Mixing Ratio"   "kg kg**-1"
testp 210010   aermr10    "Hydrophilic Black Carbon Aerosol Mixing Ratio"   "kg kg**-1"
testp 210011   aermr11    "Sulphate Aerosol Mixing Ratio"                   "kg kg**-1"
testp 210061   co2        "Carbon Dioxide"                                  "kg kg**-1"
testp 210062   ch4        "Methane"                                         "kg kg**-1"
testp 210122   so2        "Sulphur dioxide"                                 "kg kg**-1"
testp 210123   co         "Carbon monoxide"                                 "kg kg**-1"
testp 210124   hcho       "Formaldehyde"                                    "kg kg**-1"
testp 210129   nox        "Nitrogen Oxides"                                 "kg kg**-1"
testp 210203   go3        "GEMS Ozone"                                      "kg kg**-1"

rm -f $temp1 $temp2 $sampleOTRA
