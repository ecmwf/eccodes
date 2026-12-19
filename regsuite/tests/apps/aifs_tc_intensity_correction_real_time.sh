#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/aifs-tc-intensity-correction-real-time
# REQUIRES: network flock
# The usage is replicated in apps/aifs_tc_intensity_correction_real_time.cc (C API).

. ./include
. ./apps/apps.inc

apps_run_cc aifs_tc_intensity_correction_real_time
