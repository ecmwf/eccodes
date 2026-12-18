#!/bin/sh

# DESCRIPTION: GRIB-422 The MARS STEP key is incorrectly defined for stream=EDMM/EDMO and type=FC

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GRIB-422
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.422.grib2
edmm_bad_file=${my_data}/edmm.bad.grib2
edmm_good_file=${my_data}/edmm.good.grib2

# Check backward compatibility with expver 1605
# Results should be the same for 'bad' data whose class is 'em'
$tools_dir/grib_ls -jm $edmm_bad_file | grep '^  *"' | sort > $temp
diff $my_ref/edmm.bad.ref $temp


#res=`$tools_dir/grib_get -m $edmm_bad_file`
#[ "$res" = "g 0000 1605 em fc edmm ml 1 0 3 19990201 162108" ]

# Now check the correctly encoded grib file. Note class is NOT em!
# expver = 1731
$tools_dir/grib_ls -jm $edmm_good_file | grep '^  *"' | sort > $temp
diff $my_ref/edmm.good.ref $temp

#res=`$tools_dir/grib_get -m $edmm_good_file`
#[ "$res" = "g 0600 1731 e2 fc edmm ml 1 0 12 19990201 129" ]

# Clean up
rm -f $temp
