#!/bin/sh

# DESCRIPTION: S2S-37: Full test sample data from S2S for regression testing


# Note from Richard Mladek (March 2024)
# --------------------------------------
# Have a look at /perm/marm/sd/S2S-37/out/eccodes/
#
# re S2S test data..
# It took ages and most of today before lovely Easter. I have tried to pick up rather manually looking into
# webmars at each origin the most recent data for enfo and enfh. Then from those most recent full retrievals
# I tried to create as small as possible new ones for you but still retrieving all params for one step,
# hindcast or realtime date etc. That s2s is really tricky because mixing inst and avg steps, some params are only with
# cf/step0, hindcasts might be onthefly or fixed etc, and all that impacts that worflow..
#

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=S2S_SET
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID.txt

cd ${my_data}

for f in *.grib2 ;do
  # Replace the grib2 extension with gls
  r=$(echo $f | sed -e 's/.grib2/.gls/')
  ref=$my_ref/$r

  ${tools_dir}/grib_ls -Pcount -m $f > $temp
  diff $ref $temp
done

rm -f $temp
