#!/bin/sh

# DESCRIPTION: GRIB2: Finalise the development of Ocean modelling

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1342
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

KEYS="shortName,units,name"

g2_wmo()
{
    paramID=$1
    stepType=$2
    expected=$3
    
    if [ $stepType = "average" ]; then
        $tools_dir/grib_set -s centre=255,stepType=avg,paramId=$paramID $sample2 $temp
    else
        $tools_dir/grib_set -s centre=255,paramId=$paramID $sample2 $temp
    fi
    values=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$expected" = "$values" ]

    result=`$tools_dir/grib_get -p discipline $temp`
    [ "$result" = "10" ]
    
    result=`$tools_dir/grib_get -p levtype $temp`
    [ "$result" = "o2d" -o "$result" = "o3d" ]
}

#      paramId 'shortName units name'
# g2_wmo 262000 instant 'sithick m Sea ice thickness'

g2_wmo 262001 instant 'siconc Fraction Sea ice area fraction'
g2_wmo 262003 instant 'siue m s**-1 Eastward sea ice velocity'
g2_wmo 262004 instant 'sivn m s**-1 Northward sea ice velocity'
g2_wmo 262005 instant 'sialb Fraction Sea ice albedo'
g2_wmo 262006 instant 'sitemptop K Sea ice surface temperature'
g2_wmo 262007 instant 'sigrowth m s**-1 Sea ice growth'
# g2_wmo 262100 instant 'sos g kg**-1 Sea surface practical salinity'
g2_wmo 262101 instant 'tos K Sea surface temperature'
g2_wmo 262102 instant 't14d m Depth of 14 C isotherm'
g2_wmo 262103 instant 't17d m Depth of 17 C isotherm'
g2_wmo 262104 instant 't20d m Depth of 20 C isotherm'
g2_wmo 262105 instant 't26d m Depth of 26 C isotherm'
g2_wmo 262106 instant 't28d m Depth of 28 C isotherm'
g2_wmo 262107 instant 'stfbarot m**3 s**-1 Barotropic stream function'
# g2_wmo 262108 instant 'hfds W m**-2 Surface downward heat flux'
# g2_wmo 262109 instant 'tauvon N m**-2 Northward surface stress'
# g2_wmo 262110 instant 'tauuoe N m**-2 Eastward surface stress'
g2_wmo 262111 instant 'tauvo N m**-2 Y-component of surface stress'
g2_wmo 262112 instant 'tauuo N m**-2 X-component of surface stress'
g2_wmo 262113 instant 'mlotst010 m Ocean mixed layer depth defined by sigma theta 0.01 kg m-3'
g2_wmo 262114 instant 'mlotst030 m Ocean mixed layer depth defined by sigma theta 0.03 kg m-3'
g2_wmo 262115 instant 'mlotst125 m Ocean mixed layer depth defined by sigma theta 0.125 kg m-3'
g2_wmo 262116 instant 'mlott02 m Ocean mixed layer depth defined by temperature 0.2 C'
g2_wmo 262117 instant 'mlott05 m Ocean mixed layer depth defined by temperature 0.5 C'

g2_wmo 262118 instant 'sc300m g kg**-1 Average sea water practical salinity in the upper 300 m'
g2_wmo 262119 instant 'sc700m g kg**-1 Average sea water practical salinity in the upper 700 m'
g2_wmo 262120 instant 'scbtm g kg**-1 Total column average sea water practical salinity'

g2_wmo 262121 instant 'hc300m J m**-2 Vertically-integrated heat content in the upper 300 m'
g2_wmo 262122 instant 'hc700m J m**-2 Vertically-integrated heat content in the upper 700 m'
g2_wmo 262123 instant 'hcbtm J m**-2 Total column of heat content'
# g2_wmo 262124 instant 'zos m Sea surface height'
g2_wmo 262125 instant 'stheig m Steric change in sea surface height'
g2_wmo 262126 instant 'hstheig m Halosteric change in sea surface height'
g2_wmo 262127 instant 'tstheig m Thermosteric change in sea surface height'
g2_wmo 262128 instant 'thcline m Thermocline depth'

g2_wmo 262500 instant 'so g kg**-1 Sea water practical salinity'

g2_wmo 262501 instant 'thetao K Sea water potential temperature'
g2_wmo 262502 instant 'sigmat kg m**-3 Sea water sigma theta'
g2_wmo 262503 instant 'voy m s**-1 Y-component of sea water velocity'
g2_wmo 262504 instant 'uox m s**-1 X-component of sea water velocity'
g2_wmo 262505 instant 'von m s**-1 Northward sea water velocity'
g2_wmo 262506 instant 'uoe m s**-1 Eastward sea water velocity'
g2_wmo 262507 instant 'wo m s**-1 Upward sea water velocity'
# g2_wmo 263000 average 'avg_sithick m Time-mean sea ice thickness'
g2_wmo 263001 average 'avg_siconc Fraction Time-mean sea ice area fraction'
g2_wmo 263003 average 'avg_siue m s**-1 Time-mean eastward sea ice velocity'
g2_wmo 263004 average 'avg_sivn m s**-1 Time-mean northward sea ice velocity'
g2_wmo 263005 average 'avg_sialb Fraction Time-mean sea ice albedo'
g2_wmo 263006 average 'avg_sitemptop K Time-mean sea ice surface temperature'
g2_wmo 263007 average 'avg_sigrowth m s**-1 Time-mean sea ice growth'

# g2_wmo 263100 average 'avg_sos g kg**-1 Time-mean sea surface practical salinity'

g2_wmo 263101 average 'avg_tos K Time-mean sea surface temperature'
g2_wmo 263102 average 'avg_t14d m Time-mean depth of 14 C isotherm'
g2_wmo 263103 average 'avg_t17d m Time-mean depth of 17 C isotherm'
g2_wmo 263104 average 'avg_t20d m Time-mean depth of 20 C isotherm'
g2_wmo 263105 average 'avg_t26d m Time-mean depth of 26 C isotherm'
g2_wmo 263106 average 'avg_t28d m Time-mean depth of 28 C isotherm'
g2_wmo 263107 average 'avg_stfbarot m**3 s**-1 Time-mean barotropic stream function'
# g2_wmo 263108 average 'avg_hfds W m**-2 Time-mean surface downward heat flux'
# g2_wmo 263109 average 'avg_tauvon N m**-2 Time-mean northward surface stress'
# g2_wmo 263110 average 'avg_tauuoe N m**-2 Time-mean eastward surface stress'
g2_wmo 263111 average 'avg_tauvo N m**-2 Time mean Y-component of surface stress'
g2_wmo 263112 average 'avg_tauuo N m**-2 Time-mean X-component of surface stress'
g2_wmo 263113 average 'avg_mlotst010 m Time-mean ocean mixed layer depth defined by sigma theta 0.01 kg m-3'
g2_wmo 263114 average 'avg_mlotst030 m Time-mean ocean mixed layer depth defined by sigma theta 0.03 kg m-3'
g2_wmo 263115 average 'avg_mlotst125 m Time-mean ocean mixed layer depth defined by sigma theta 0.125 kg m-3'
g2_wmo 263116 average 'avg_mlott02 m Time-mean ocean mixed layer depth defined by temperature 0.2 C'
g2_wmo 263117 average 'avg_mlott05 m Time-mean ocean mixed layer depth defined by temperature 0.5 C'

g2_wmo 263118 average 'avg_sc300m g kg**-1 Time-mean average sea water practical salinity in the upper 300 m'
g2_wmo 263119 average 'avg_sc700m g kg**-1 Time-mean average sea water practical salinity in the upper 700 m'
g2_wmo 263120 average 'avg_scbtm g kg**-1 Time-mean total column average sea water practical salinity'

g2_wmo 263121 average 'avg_hc300m J m**-2 Time-mean vertically-integrated heat content in the upper 300 m'
g2_wmo 263122 average 'avg_hc700m J m**-2 Time-mean vertically-integrated heat content in the upper 700 m'
g2_wmo 263123 average 'avg_hcbtm J m**-2 Time-mean total column heat content'
# g2_wmo 263124 average 'avg_zos m Time-mean sea surface height'
g2_wmo 263125 average 'avg_stheig m Time-mean steric change in sea surface height'
g2_wmo 263126 average 'avg_hstheig m Time-mean halosteric change in sea surface height'
g2_wmo 263127 average 'avg_tstheig m Time-mean thermosteric change in sea surface height'
g2_wmo 263128 average 'avg_thcline m Time-mean thermocline depth'

g2_wmo 263500 average 'avg_so g kg**-1 Time-mean sea water practical salinity'

g2_wmo 263501 average 'avg_thetao K Time-mean sea water potential temperature'
g2_wmo 263502 average 'avg_sigmat kg m**-3 Time-mean sea water sigma theta'
g2_wmo 263503 average 'avg_voy m s**-1 Time-mean Y-component of sea water velocity'
g2_wmo 263504 average 'avg_uox m s**-1 Time-mean X-component of sea water velocity'
g2_wmo 263505 average 'avg_von m s**-1 Time-mean northward sea water velocity'
g2_wmo 263506 average 'avg_uoe m s**-1 Time-mean eastward sea water velocity'
g2_wmo 263507 average 'avg_wo m s**-1 Time-mean upward sea water velocity'


rm -f $temp
