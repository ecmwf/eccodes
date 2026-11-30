#!/bin/sh

# DESCRIPTION: BufrDecodeMemLeaks: Check BUFR decode does not leak (part 2 of 8)
# REQUIRES: valgrind network flock

REGSUITE_PART=2
REGSUITE_PARTS=8
. ./bufr_decode_memleaks/bufr_decode_memleaks.inc
