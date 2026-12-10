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

# Multi-field messages decoded from memory by several threads
# and from two buffers read alternately
${test_dir}/grib_multi_from_message_threads ${data_dir}/multi.grib2 4
${test_dir}/grib_multi_from_message_threads ${data_dir}/multi_created.grib2 4
${test_dir}/grib_multi_from_message_threads $ECCODES_SAMPLES_PATH/GRIB2.tmpl 4
