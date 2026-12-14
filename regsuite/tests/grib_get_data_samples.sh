#!/bin/sh
# DESCRIPTION: grib_get_data on all samples

# Always source the include script
. ./include

# GRIB-224
# Point to where the data is to be found and the reference files
this_test=Samples
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

cd ${samples_dir}
run_test=1
for sample in *.tmpl; do
    case "$sample" in
      *rotated*)  run_test=0;;
      *1024*)     run_test=0;;
      *2000*)     run_test=0;;
      BUFR*)      run_test=0;;
      diag.tmpl)  run_test=0;;
      BUFR*)      run_test=0;;
      hdf5.tmpl)  run_test=0;;
      budg.tmpl)  run_test=0;;
      wrap.tmpl)  run_test=0;;
      *)          run_test=1;;
    esac
    if [ $run_test -eq 1 ]; then
      #echo Doing grib_get_data on $sample ...
      ${tools_dir}/grib_get_data $sample > /dev/null
    fi
done
