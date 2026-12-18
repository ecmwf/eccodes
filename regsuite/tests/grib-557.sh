#!/bin/sh

# DESCRIPTION: GRIB-557 Extension of CMA local table to support radionuclides

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=557
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

input=${my_data}/conc_Am-241.ID_328.msg02.small.grib
grib_check_key_equals $input isotopeIdentificationNumber 328
