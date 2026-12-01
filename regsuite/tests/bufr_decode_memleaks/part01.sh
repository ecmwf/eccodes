#!/bin/sh

# DESCRIPTION: BufrDecodeMemLeaks: Check BUFR decode does not leak (part 1 of 8)
# REQUIRES: valgrind network flock

REGSUITE_PART=1
REGSUITE_PARTS=8
. ./bufr_decode_memleaks/bufr_decode_memleaks.inc
