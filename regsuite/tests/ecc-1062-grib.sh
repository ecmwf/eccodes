#!/bin/sh

# DESCRIPTION: ECC-1062: GRIB2: New paramIds for the Malaria model

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1062
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

KEYS="shortName,units,name"

g2_wmo()
{
    paramID=$1
    expected=$2

    $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    # Ensure we do not use the ECMWF local codes. Change centre
    $tools_dir/grib_set -s centre=255,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    grib_check_key_equals $temp discipline 20
    cat=`$tools_dir/grib_get -p parameterCategory $temp`
    [ $cat -eq 1 -o $cat -eq 2 ]
}

#########################
# GRIB2 representation
#########################
#      paramId "shortName units name"
g2_wmo 261003 "mal_cases_frac Fraction Fraction of Malaria cases"
g2_wmo 261004 "mal_prot_ratio Fraction Malaria circumsporozoite protein ratio"
g2_wmo 261005 "mal_innoc_rate Bites per day per person Plasmodium falciparum entomological inoculation rate"
g2_wmo 261006 "mal_hbite_rate Bites per day per person Human bite rate by anopheles vectors"
g2_wmo 261007 "mal_immun_ratio Fraction Malaria immunity ratio"
g2_wmo 261008 "mal_infect_ratio Fraction Falciparum parasite ratio"
g2_wmo 261009 "mal_infect_d10_ratio Fraction Detectable falciparum parasite ratio (after day 10)"
g2_wmo 261010 "mal_host_ratio Fraction Anopheles vector to host ratio"
g2_wmo 261011 "mal_vect_dens Number m**-2 Anopheles vector density"
g2_wmo 261012 "mal_hab_frac Fraction Fraction of malarial vector reproductive habitat"
g2_wmo 261013 "pop_dens Person m**-2 Population density"


rm -f $temp
