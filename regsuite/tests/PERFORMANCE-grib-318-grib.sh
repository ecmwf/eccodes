#!/bin/sh

# DESCRIPTION: GRIB-318: grib_nearest_find performance
# DISABLED: runs for a very long time (28000 calls of grib_get -l)

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=318
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


check_definitions_in_install_dir $workspace


# timeout will fail if the test takes longer than N minutes
duration=2m
#timeout $duration ./sub-test-grib-318
time ./sub-test-grib-318
