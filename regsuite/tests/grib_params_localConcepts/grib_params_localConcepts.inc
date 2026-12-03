#!/bin/sh
# Test body, run in parts by the scripts part*.sh in this directory

# DESCRIPTION: localConcepts grib1 and grib2

# Always source the include script
. ./include

set +e
this_test=params_localConcepts
temp=$TMPDIR/temp.$this_test.grib
tempLog=$TMPDIR/temp.$this_test.log

tests_running_sequentially=0
if ( set -u; echo "$TESTS_RUNNING_IN_PARALLEL" ) &> /dev/null; then
   echo "Tests are running in parallel"
else
   tests_running_sequentially=1
fi

# Global
is_known=0

echo "Using definitions dir = ${defs_dir}"

#-----------------
is_known_failure()
{
    _pid=$1
    _edition=$2
    _centre=$3

    known_list=""
    # if [ $_edition -eq 2 -a $_centre = "ecmf" ]; then known_list="141 143 140234 140236"; fi

    is_known=0
    for _p in $known_list; do
        if [ "$pid" = "$_p" ]; then is_known=1; break; fi
    done
}


# Test local concepts
###########################################################
known_grib2_ecmf="141 143"

failed=0
warned=0
#centres="ecmf egrr enmi ekmi lowm"
centres="ecmf egrr"
echo "Test local concepts for $centres ..." | tee -a $tempLog
# for ed in 1 2; do
for ed in 2; do
   for centre in $centres; do
      sample=$samples_dir/GRIB${ed}.tmpl
      centreSample=$TMPDIR/temp.$this_test.$centre.grib

      paramIdFile=${defs_dir}/grib${ed}/localConcepts/${centre}/paramId.def
      if [ ! -f ${paramIdFile} ]; then
         #echo "Missing local concepts? ${paramIdFile} !!!"
         continue
      fi
      $tools_dir/grib_set -s centre=$centre $sample $centreSample
      # Exclude 212XXX and 216XXX: All Experimental products
      params=`grep "'.*=" ${paramIdFile} | sed -e 's/ = {//' -e "s:'::g" -e '/^21[26].../d'`
      count=`echo "$params" | wc -l`
      echo "Checking $centre ($count parameters) for grib edition $ed ..." | tee -a $tempLog
      current=0
      for pid in $(regsuite_part $params); do
         #echo "ParamID $pid"
         current=`expr $current + 1`
         percent=`expr $current \* 100 / $count`
         if [ $tests_running_sequentially -eq 1 ]; then
             echo -ne "##### localConcepts (${percent}%)\r"
         fi
         $tools_dir/grib_set -s paramId=$pid $centreSample $temp 2> /dev/null
         if [ $? -eq 0 ]; then
            set `$tools_dir/grib_get -M -p paramId $temp`
            if [ "$1" != "$pid" ]; then
               if [ "$1" = "0" ]; then
                  failed=1
                  echo "ERROR: $centre paramId test grib${ed}: Check $pid (result is $1)" | tee -a  $tempLog
               fi
               is_known_failure $pid $ed $centre
               if [ $is_known -eq 1 ]; then
                  echo "WARNING: $centre paramId test grib${ed}: Check $pid (result is $1) (This is a known case)" | tee -a  $tempLog
                  warned=1
               else
                  failed=1
                  echo "ERROR: $centre paramId test grib${ed}: Check $pid (result is $1)" | tee -a  $tempLog
               fi
            fi
         #else
         #   echo "WARNING: grib_set did not work! paramId=$pid"
         fi
      done
      rm -f $centreSample
   done
done

echo "Check DGOV issues:"
echo "   https://jira.ecmwf.int/browse/DGOV-227"
echo
echo
#############
if [ "$failed" != "0" ]; then
    exit 1
fi
if [ "$warned" != "0" ]; then
    echo "No errors but do check the warnings" | tee -a  $tempLog
fi

# echo "No errors but do check the warnings" | tee -a  $tempLog

rm -f $temp $centreSample
