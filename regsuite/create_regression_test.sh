#!/bin/sh
# Prints a template for a new regression test, e.g.
#   set -o noclobber; ./create_regression_test.sh ECC-1234 > tests/ecc-1234-grib.sh

if [ $# -eq 0 ]; then
    echo "Usage:"
    echo "       set -o noclobber; $0 ECC-XXXX > tests/ecc-xxxx-grib.sh"
    echo "       set -o noclobber; $0 ECC-XXXX > tests/ecc-xxxx-bufr.sh"
    echo
    exit 1
fi

TEST_ID=""
if [ $# -eq 1 ]; then
   TEST_ID="$1"
fi


cat <<EOF
#!/bin/sh

# DESCRIPTION: $TEST_ID: Insert summary from JIRA
# Declare needed tools/features with a line "# REQUIRES: ..." (see regsuite/README.md)

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=$TEST_ID
this_test=\$my_ID
my_data=\${data_dir}/\${this_test}
my_ref=\${ref_dir}/\${this_test}

temp=\$TMPDIR/temp.test.\${my_ID}
sample1=\$samples_dir/GRIB1.tmpl
sample2=\$samples_dir/GRIB2.tmpl

#...
#input=\$my_data/xxxx
#grib_check_key_equals \$input k1,k2 "v1 v2"
#\${tools_dir}/grib_compare 
#\${tools_dir}/grib_get
#\${tools_dir}/grib_set
#...

# Clean up
rm -f \$temp
EOF

echo >&2
echo "Remember to chmod 755 the new test" >&2
echo >&2
