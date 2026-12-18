#!/bin/sh

# DESCRIPTION: MARS retrieve of monthly means for various datasets ERA20C
# REQUIRES: mars
# Only retrieve single parameter for each stream, type, levtype case:
#   BEWARE not sampling both sh and gg
# Paul Berrisford - NCAS-Climate/ECMWF
# Original: /scratch/er/erq/sample_files/mretgapi_test_em


# This script only retrieves one parameter for each stream, type, levtype combination,
# so you don't sample all fields eg no spectral data is retrieved.
# This script does a grib_ls and then does a diff of that output with a reference file.


# Always source the include script
. ./include


my_ID=ERA20C_MonthlyMeans
this_test=$my_ID
my_data=${data_dir}/ERA_TEST/${this_test}
my_ref=${ref_dir}/ERA_TEST/${this_test}
MARSFILE=$TMPDIR/temp.marsfile.${my_ID}
MARSLOG=$TMPDIR/temp.mars.${my_ID}.log

WORKDIR=$TMPDIR/${my_ID}
rm -rf $WORKDIR
mkdir -p $WORKDIR

CLASS=em
EXPVER=1847   ### 0001, 1847, 1605
MNTH=edmm
MODA=edmo
WNTH=ewmm
WODA=ewmo
YYYYMM=190101
DATE=${YYYYMM}01
TIME=0/3/6/9/12/15/18/21
STEP=3
NUMBER=0

GLS="${tools_dir}/grib_ls -B 'mars.time:l,mars.step:l asc' -P mars.date,mars.time,mars.step -n time"

OUTDIR=$WORKDIR/${CLASS}_$EXPVER
[ -d $OUTDIR ] || mkdir -p $OUTDIR

#REFDIR=$OUTDIR/reference
#[ -d $REFDIR ] || mkdir -p $REFDIR
REFDIR=${my_ref}/${CLASS}_$EXPVER

rm -f $OUTDIR/${EXPVER}*.gls

# Model levels - fc, mnth
#################################################
echo "$CLASS: Model levels"
FILP=${EXPVER}_fcml_${MNTH}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=fc,
stream=$MNTH,
expver=$EXPVER,
number=$NUMBER,
levtype=ml,
level=91,
param=133,
date=$DATE,
time=$TIME,
step=0,
target="$FILO"
EOF

mars $MARSFILE > $MARSLOG
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Model levels - fc, moda
#################################################
FILP=${EXPVER}_fcml_${MODA}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=fc,
stream=$MODA,
expver=$EXPVER,
number=$NUMBER,
levtype=ml,
level=91,
param=133,
date=$DATE,
time=00,
step=0,
target="$FILO"
EOF

mars $MARSFILE > $MARSLOG
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Model levels - ac, mnth
#################################################
FILP=${EXPVER}_acml_${MNTH}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=fc,
stream=$MNTH,
expver=$EXPVER,
number=$NUMBER,
levtype=ml,
level=1,
param=162100,
date=$DATE,
time=$TIME,
step=$STEP,
target="$FILO"
EOF

mars $MARSFILE > $MARSLOG
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Model levels - ac, moda
#################################################
FILP=${EXPVER}_acml_${MODA}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=fc,
stream=$MODA,
expver=$EXPVER,
number=$NUMBER,
levtype=ml,
level=1,
param=162100,
date=$DATE,
time=00,
step=0,
target="$FILO"
EOF

mars $MARSFILE > $MARSLOG
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Pressure levels - fc, mnth
#################################################
echo "$CLASS: Pressure levels"
FILP=${EXPVER}_fcpl_${MNTH}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=fc,
stream=$MNTH,
expver=$EXPVER,
number=$NUMBER,
levtype=pl,
level=1000,
param=133,
date=$DATE,
time=$TIME,
step=0,
target="$FILO"
EOF

mars $MARSFILE > $MARSLOG
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Pressure levels - fc, moda
#################################################
FILP=${EXPVER}_fcpl_${MODA}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=fc,
stream=$MODA,
expver=$EXPVER,
number=$NUMBER,
levtype=pl,
level=1000,
param=133,
date=$DATE,
time=00,
step=0,
target="$FILO"
EOF

mars $MARSFILE > $MARSLOG
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Surface - fc, mnth
#################################################
echo "$CLASS: Surface"
FILP=${EXPVER}_fcsf_${MNTH}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=fc,
stream=$MNTH,
expver=$EXPVER,
number=$NUMBER,
levtype=sfc,
param=167,
date=$DATE,
time=$TIME,
step=0,
target="$FILO"
EOF

mars $MARSFILE > $MARSLOG
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Surface - fc, moda
#################################################
FILP=${EXPVER}_fcsf_${MODA}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=fc,
stream=$MODA,
expver=$EXPVER,
number=$NUMBER,
levtype=sfc,
param=167,
date=$DATE,
time=00,
step=0,
target="$FILO"
EOF

mars $MARSFILE > $MARSLOG
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Surface - ac, mnth
#################################################
FILP=${EXPVER}_acsf_${MNTH}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=fc,
stream=$MNTH,
expver=$EXPVER,
number=$NUMBER,
levtype=sfc,
param=228,
date=$DATE,
time=$TIME,
step=$STEP,
target="$FILO"
EOF

mars $MARSFILE > $MARSLOG
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Surface - ac, moda
#################################################
FILP=${EXPVER}_acsf_${MODA}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=fc,
stream=$MODA,
expver=$EXPVER,
number=$NUMBER,
levtype=sfc,
param=228,
date=$DATE,
time=00,
step=0,
target="$FILO"
EOF

mars $MARSFILE >  $MARSLOG
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Potential temperature levels - fc, mnth
#################################################
echo "$CLASS: Potential temperature levels"
FILP=${EXPVER}_fcpt_${MNTH}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=fc,
stream=$MNTH,
expver=$EXPVER,
number=$NUMBER,
levtype=pt,
level=300,
param=133,
date=$DATE,
time=$TIME,
step=0,
target="$FILO"
EOF

mars $MARSFILE > $MARSLOG
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Potential temperature levels - fc, moda
#################################################
FILP=${EXPVER}_fcpt_${MODA}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=fc,
stream=$MODA,
expver=$EXPVER,
number=$NUMBER,
levtype=pt,
level=300,
param=133,
date=$DATE,
time=00,
step=0,
target="$FILO"
EOF

mars $MARSFILE >  $MARSLOG
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Potential vorticity levels - fc, mnth
#################################################
echo "$CLASS: Potential vorticity levels"
FILP=${EXPVER}_fcpv_${MNTH}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=fc,
stream=$MNTH,
expver=$EXPVER,
number=$NUMBER,
levtype=pv,
level=2000,
param=54,
date=$DATE,
time=$TIME,
step=0,
target="$FILO"
EOF

mars $MARSFILE >  $MARSLOG
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Potential vorticity levels - fc, moda
#################################################
FILP=${EXPVER}_fcpv_${MODA}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=fc,
stream=$MODA,
expver=$EXPVER,
number=$NUMBER,
levtype=pv,
level=2000,
param=54,
date=$DATE,
time=00,
step=0,
target="$FILO"
EOF

mars $MARSFILE > $MARSLOG
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Waves - fc, mnth
#################################################
echo "$CLASS: Waves"
FILP=${EXPVER}_fcwv_${WNTH}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=fc,
stream=$WNTH,
expver=$EXPVER,
number=$NUMBER,
levtype=sfc,
param=140232,
date=$DATE,
time=$TIME,
step=0,
target="$FILO"
EOF

mars $MARSFILE > $MARSLOG
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Waves - fc, moda
#################################################
FILP=${EXPVER}_fcwv_${WODA}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=fc,
stream=$WODA,
expver=$EXPVER,
number=$NUMBER,
levtype=sfc,
param=140232,
date=$DATE,
time=00,
step=0,
target="$FILO"
EOF

mars $MARSFILE > $MARSLOG
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Vertical integrals - fc, mnth
#################################################
echo "$CLASS: Vertical integrals"
FILP=${EXPVER}_fcvi_${MNTH}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=fc,
stream=$MNTH,
expver=$EXPVER,
number=$NUMBER,
levtype=sfc,
param=162063,
date=$DATE,
time=$TIME,
step=0,
target="$FILO"
EOF

mars $MARSFILE > $MARSLOG
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Vertical integrals - fc, moda
#################################################
FILP=${EXPVER}_fcvi_${MODA}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=fc,
stream=$MODA,
expver=$EXPVER,
number=$NUMBER,
levtype=sfc,
param=162063,
date=$DATE,
time=00,
step=0,
target="$FILO"
EOF

mars $MARSFILE > $MARSLOG
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR


#######
rm -rf $WORKDIR
rm -f $MARSLOG
