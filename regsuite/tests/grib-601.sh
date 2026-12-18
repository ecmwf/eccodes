#!/bin/sh

# DESCRIPTION: GRIB-601 GRIB2: Support the new identification templates in section 1

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=601
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
sample=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$my_ID.grib2
temp2=$TMPDIR/temp2.$my_ID.grib2

$tools_dir/grib_set -s tablesVersion=13,setCalendarId=1,typeOfCalendar=0 $sample $temp
grib_check_key_equals $temp calendarIdPresent 1
grib_check_key_equals $temp section1Length    24
grib_check_key_equals $temp calendarIdentificationTemplateNumber 0
grib_check_key_equals $temp typeOfCalendar    0

$tools_dir/grib_set -s tablesVersion=13,setCalendarId=1,calendarIdentificationTemplateNumber=1 $sample $temp
grib_check_key_equals $temp calendarIdPresent 1
grib_check_key_equals $temp section1Length    25
grib_check_key_equals $temp calendarIdentificationTemplateNumber 1
grib_check_key_equals $temp numberOfTensOfThousandsOfYearsOfOffset MISSING

$tools_dir/grib_set -s tablesVersion=13,setCalendarId=1,calendarIdentificationTemplateNumber=2 $sample $temp
grib_check_key_equals $temp calendarIdPresent 1
grib_check_key_equals $temp section1Length    26
grib_check_key_equals $temp calendarIdentificationTemplateNumber 2
grib_check_key_equals $temp typeOfCalendar    255
grib_check_key_equals $temp numberOfTensOfThousandsOfYearsOfOffset MISSING

# Remove the calendar section
$tools_dir/grib_set -s deleteCalendarId=1 $temp $temp2
grib_check_key_equals $temp2 section1Length    21
grib_check_key_equals $temp2 calendarIdPresent 0


rm -f $temp $temp2
