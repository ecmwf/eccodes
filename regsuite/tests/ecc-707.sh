#!/bin/sh

# DESCRIPTION: ECC-707: Key 'date' printed by grib_ls can be different from 'ls.date'

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-707
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

# EFAS Data
cd $my_data
input=msg01.wb.sfo.grib
grib_check_key_equals $input "lsdate_bug" "1"

# grib_ls plain
${tools_dir}/grib_ls $input > $temp
diff $my_ref/msg01.wb.sfo.grib_ls.ref $temp
${tools_dir}/grib_ls -j $input > $temp
grep -q '"date": 20171226' $temp

# MARS keys
${tools_dir}/grib_ls -m $input > $temp
diff $my_ref/msg01.wb.sfo.grib_ls-m.ref $temp

grib_check_key_equals $input ls.date   20171226
grib_check_key_equals $input mars.date 20180101

rm -f $temp
