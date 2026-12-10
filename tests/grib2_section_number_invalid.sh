#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

. ./include.ctest.sh

label="grib2_section_number_invalid_test"
tempSingle=temp.$label.single.grib
tempMulti=temp.$label.multi.grib
tempBad=temp.$label.bad.grib
tempIn=temp.$label.in.grib
tempOut=temp.$label.out.grib
tempText=temp.$label.txt

# A GRIB2 message with an invalid section number (ECC-782) ended the reading of the file in
# multi-field mode without an error: the messages after it were silently ignored and the tools
# returned 0. It must be reported as an error, and the messages after it must still be read.
sample=$ECCODES_SAMPLES_PATH/GRIB2.tmpl

# Writes one byte to a file at the given offset
write_byte() {
    printf "$(printf '\\%03o' $1)" | dd of=$2 bs=1 seek=$3 conv=notrunc 2>/dev/null
}

totalLength=$( ${tools_dir}/grib_get -p totalLength $sample )
offset4=$( ${tools_dir}/grib_get -p offsetSection4 $sample )
offset7=$( ${tools_dir}/grib_get -p offsetSection7 $sample )
length7=$( ${tools_dir}/grib_get -p section7Length $sample )
end7=$((offset7 + length7))
[ $((end7 + 4)) -eq $totalLength ]

# Message with one field: invalid number of section 4
cp $sample $tempSingle
write_byte 9 $tempSingle $((offset4 + 4))

# Message with two fields (sections 4 to 7 repeated): invalid number of section 4 of the second field
fieldLength=$((end7 - offset4))
newLength=$((totalLength + fieldLength))
head -c $end7 $sample > $tempMulti
tail -c +$((offset4 + 1)) $sample | head -c $fieldLength >> $tempMulti
printf '7777' >> $tempMulti
# Total length: the lower 4 of the 8 bytes at offset 8 (big endian)
write_byte $((newLength >> 24 & 255)) $tempMulti 12
write_byte $((newLength >> 16 & 255)) $tempMulti 13
write_byte $((newLength >> 8 & 255))  $tempMulti 14
write_byte $((newLength & 255))       $tempMulti 15
# It is a valid message with two fields
[ $( ${tools_dir}/grib_get -p edition $tempMulti | wc -l ) -eq 2 ]
write_byte 9 $tempMulti $((end7 + 4))

# Number of fields that can be read from each message
for case in single:0 multi:1; do
    name=${case%:*}
    fields=${case#*:}
    if [ $name = single ]; then
        cp $tempSingle $tempBad
    else
        cp $tempMulti $tempBad
    fi

    # One valid message before the invalid one and two after it (grib_ls and grib_get print
    # nothing at all if the first message of the file cannot be read)
    cat $sample $tempBad $sample $sample > $tempIn
    expected=$((fields + 3))

    for tool in "grib_ls -p edition" "grib_get -p edition" "grib_copy"; do
        rm -f $tempOut
        set +e
        if [ "$tool" = "grib_copy" ]; then
            ${tools_dir}/$tool $tempIn $tempOut > $tempText 2>&1
        else
            ${tools_dir}/$tool $tempIn > $tempText 2>&1
        fi
        status=$?
        set -e
        # An error, not a crash (killed by SIGABRT, SIGBUS, SIGFPE, SIGKILL or SIGSEGV)
        [ $status -ne 0 ]
        case $status in 134|135|136|137|139) exit 1 ;; esac
        grep -q "Invalid section number" $tempText

        # The fields before and the messages after the invalid section are read
        if [ "$tool" = "grib_copy" ]; then
            [ $( ${tools_dir}/grib_count $tempOut ) -eq $expected ]
        else
            [ $( grep -c '^2 *$' $tempText ) -eq $expected ]
        fi
    done
done

rm -f $tempSingle $tempMulti $tempBad $tempIn $tempOut $tempText
