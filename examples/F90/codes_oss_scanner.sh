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

# Fortran calls on crafted messages reported by the Anthropic OSS Scanner.
# The arrays passed are too small for the values: the calls must fail with a status
# (-6: array too small) instead of writing beyond the arrays.

label="examples_f_codes_oss_scanner"
tempIn=temp.$label.in
tempOut=temp.$label.out


# ANT-2026-3W07U2TJ: codes_get_string_array into strings shorter than the values
# ------------------------------------------------------------------------------
printf 'BUFR\000\001^\004\000\000\026\000\000b\000\000\000\000\000\000\000\037\000\007\344\001\001\000\000\000\000\000\021\000\000\001\200\001\017\210\377\001\017\210\000\001\017\000' > $tempIn
printf '\001+\000AAAAAAAAAAAAAAAAAAAABBBBBBBBBBBBBBBBBBBBBBBBB' >> $tempIn
printf 'BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB' >> $tempIn
printf 'BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB' >> $tempIn
printf 'BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB' >> $tempIn
printf 'BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB' >> $tempIn
printf 'BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBCCCCCCCCCC' >> $tempIn
printf 'CCCCCCCCCC7777' >> $tempIn
${examples_dir}/f_codes_oss_scanner string_array $tempIn > $tempOut 2>&1
grep -q "string_array status=-6" $tempOut


# ANT-2026-SB7RL6L3: codes_get into an allocated array smaller than the values
# ----------------------------------------------------------------------------
printf 'BUFR\000\001]\004\000\000\026\000\000b\000\000\000\000\000\000\000\037\000\007\344\001\001\000\000\000\000\000\013\000\000\001\200A\310\004\001\000\0010\000A\004\021' > $tempIn
printf 'A\044\023AD\025Ad\027A\204\031A\244\033A\304\035A\344\037B\004!B\044#BD\045Bd\047B\204)B\244+B\304-B\344/C\0041' >> $tempIn
printf 'C\0443CD5Cd7C\2049C\244;C\304=C\344?D\004AD\044CDDEDdGD\204ID\244KD\304MD\344OE\004Q' >> $tempIn
printf 'E\044SEDUEdWE\204YE\244[E\304]E\344_F\004aF\044cFDeFdgF\204iF\244kF\304mF\344oG\004q' >> $tempIn
printf 'G\044sGDuGdwG\204yG\244{G\304}G\344\177H\004\201H\044\203HD\205Hd\207H\204\211H\244\213H\304\215H\344\217I\004\221' >> $tempIn
printf 'I\044\223ID\225Id\227I\204\231I\244\233I\304\235I\344\237J\004\241J\044\243JD\245Jd\247J\204\251J\244\253J\304\255J\344\257K\004\261' >> $tempIn
printf 'K\044\263KD\265Kd\267K\204\271K\244\273K\304\275K\344\277L\004\301L\044\303LD\305Ld\307L\204\311L\244\313L\304\315L\344\317M\004\321' >> $tempIn
printf 'M\044\323MD\325Md\3277777' >> $tempIn
${examples_dir}/f_codes_oss_scanner real8_array $tempIn > $tempOut 2>&1
grep -q "real8_array status=-6" $tempOut


# Clean up
rm -f $tempIn $tempOut
