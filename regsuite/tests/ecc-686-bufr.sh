#!/bin/sh

# DESCRIPTION: ECC-686: BUFR: Changing the subtype in the local section has effect on other keys

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-686
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempBufr=$TMPDIR/temp.output.${my_ID}
tempFilter=$TMPDIR/temp.filt.${my_ID}

cat > $tempFilter <<EOF
 if (satelliteID==785) {
   #print " Setting oldSubtype 255 and newSubtype 257 for msg [count]";
   #print " BEFORE: numObs=[localNumberOfObservations] satID=[satelliteID]";
   transient old_localNumberOfObservations = localNumberOfObservations;
   transient old_satelliteID = satelliteID;
   set oldSubtype=255;
   set newSubtype=257;
   #print " AFTER: numObs=[localNumberOfObservations] satID=[satelliteID]";
   set satelliteID = old_satelliteID;
   set localNumberOfObservations = old_localNumberOfObservations;
   #print " RESTORE: numObs=[localNumberOfObservations] satID=[satelliteID]";
   assert(localNumberOfObservations==32);
   assert(satelliteID==785);
 }
 write;
EOF

input=$my_data/msg640.b
${tools_dir}/bufr_filter -o $tempBufr $tempFilter $input
res=`${tools_dir}/bufr_get -p oldSubtype,newSubtype,rdbSubtype,localNumberOfObservations,satelliteID $tempBufr`
[ "$res" = "255 257 257 32 785" ]

rm -f $tempFilter
rm -f $tempBufr
