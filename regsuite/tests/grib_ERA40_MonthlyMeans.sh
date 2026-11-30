#!/bin/sh

# DESCRIPTION: MARS retrieve of monthly means for various datasets ERA40
# REQUIRES: mars
# Only retrieve single parameter for each stream, type, levtype case: BEWARE not sampling both sh and gg
# Paul Berrisford - NCAS-Climate/ECMWF
# Original: /scratch/er/erq/sample_files/mretgapi_test_e4

# Always source the include script
. ./include


my_ID=ERA40_MonthlyMeans
this_test=$my_ID
my_data=${data_dir}/ERA_TEST/${this_test}
my_ref=${ref_dir}/ERA_TEST/${this_test}

MARSFILE=$TMPDIR/marsfile.${my_ID}
WORKDIR=$TMPDIR/${my_ID}
rm -rf $WORKDIR
mkdir -p $WORKDIR

CLASS=e4
EXPVER=0001
MNTH=mnth
MODA=moda
MSDC=msdc
MSDA=msda
MDFA=mdfa
YYYYMM=197901
DATE=${YYYYMM}01
TIME=0/6/12/18
TIMF=0/6/12/18
STEP=6
STEPS=3/6
STEPA=0-6/0-12/12-24/24-36
NUMBER=0

GLS="${tools_dir}/grib_ls -B 'mars.time:l,mars.step:l asc' -P mars.date,mars.time,mars.step -n time"

OUTDIR=$WORKDIR/${CLASS}_$EXPVER
[ -d $OUTDIR ] || mkdir -p $OUTDIR

#REFDIR=$OUTDIR/reference
#[ -d $REFDIR ] || mkdir -p $REFDIR
REFDIR=${my_ref}/${CLASS}_$EXPVER

rm -f $OUTDIR/${EXPVER}*.gls

# Model levels - an, mnth
#################################################
echo "$CLASS: Model levels"
FILP=${EXPVER}_anml_${MNTH}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=an,
stream=$MNTH,
expver=$EXPVER,
number=$NUMBER,
levtype=ml,
level=60,
param=133,
date=$DATE,
time=$TIME,
step=0,
target="$FILO"
EOF

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Model levels - an, moda
FILP=${EXPVER}_anml_${MODA}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=an,
stream=$MODA,
expver=$EXPVER,
number=$NUMBER,
levtype=ml,
level=60,
param=133,
date=$DATE,
time=00,
step=0,
target="$FILO"
EOF

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Model levels - an, msdc
FILP=${EXPVER}_anml_${MSDC}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=an,
stream=$MSDC,
expver=$EXPVER,
number=$NUMBER,
levtype=ml,
level=60,
param=162208,
date=$DATE,
time=$TIME,
step=0,
target="$FILO"
EOF

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Model levels - an, msda
FILP=${EXPVER}_anml_${MSDA}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=an,
stream=$MSDA,
expver=$EXPVER,
number=$NUMBER,
levtype=ml,
level=60,
param=162208,
date=$DATE,
time=00,
step=0,
target="$FILO"
EOF

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Model levels - fc, mnth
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
level=60,
param=133,
date=$DATE,
time=$TIMF,
step=$STEP,
target="$FILO"
EOF

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Model levels - fc, moda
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
level=60,
param=133,
date=$DATE,
time=00,
step=0,
target="$FILO"
EOF

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Pressure levels - an, mnth
#################################################
echo "$CLASS: Pressure levels"
FILP=${EXPVER}_anpl_${MNTH}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=an,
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

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Pressure levels - an, moda
FILP=${EXPVER}_anpl_${MODA}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=an,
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

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Pressure levels - fc, mnth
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
time=$TIMF,
step=$STEP,
target="$FILO"
EOF

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Pressure levels - fc, moda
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

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Surface - an, mnth
#################################################
echo "$CLASS: Surface"
FILP=${EXPVER}_ansf_${MNTH}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=an,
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

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Surface - an, moda
FILP=${EXPVER}_ansf_${MODA}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=an,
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

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Surface - an, msdc
FILP=${EXPVER}_ansf_${MSDC}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=an,
stream=$MSDC,
expver=$EXPVER,
number=$NUMBER,
levtype=sfc,
param=162227,
date=$DATE,
time=$TIME,
step=0,
target="$FILO"
EOF

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Surface - an, msda
FILP=${EXPVER}_ansf_${MSDA}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=an,
stream=$MSDA,
expver=$EXPVER,
number=$NUMBER,
levtype=sfc,
param=162227,
date=$DATE,
time=00,
step=0,
target="$FILO"
EOF

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Surface - fc, mnth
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
time=$TIMF,
step=$STEPS,
target="$FILO"
EOF

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Surface - fc, moda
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

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Surface - ac, mnth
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
param=142,
date=$DATE,
time=$TIMF,
step=$STEPS,
target="$FILO"
EOF

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Surface - ac, moda
FILP=${EXPVER}_acsf_${MODA}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=fc,
stream=moda,
expver=$EXPVER,
number=$NUMBER,
levtype=sfc,
param=142,
date=$DATE,
time=00,
step=0,
target="$FILO"
EOF

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Surface - ac, mdfa
FILP=${EXPVER}_acsf_${MDFA}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=fc,
stream=mdfa,
expver=$EXPVER,
number=$NUMBER,
levtype=sfc,
param=142,
date=$DATE,
time=00,
step=$STEPA,
target="$FILO"
EOF

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Potential temperature levels - an, mnth
##########################################
echo "$CLASS: Potential temperature levels"
FILP=${EXPVER}_anpt_${MNTH}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=an,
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

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Potential temperature levels - an, moda
FILP=${EXPVER}_anpt_${MODA}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=an,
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

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Potential vorticity levels - an, mnth
#################################################
echo "$CLASS: Potential vorticity levels"
FILP=${EXPVER}_anpv_${MNTH}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=an,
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

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Potential vorticity levels - an, moda
FILP=${EXPVER}_anpv_${MODA}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=an,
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

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Vertical integrals - an, mnth
##########################################
echo "$CLASS: Vertical integrals"
FILP=${EXPVER}_anvi_${MNTH}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=an,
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

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR

# Vertical integrals - an, moda
FILP=${EXPVER}_anvi_${MODA}_$YYYYMM
FILO=$OUTDIR/$FILP
if [ ! -f $FILO ];then
cat > $MARSFILE << EOF
retrieve,
class=$CLASS,
type=an,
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

mars $MARSFILE >/dev/null
rm -f $MARSFILE
fi

eval $GLS $FILO > ${FILO}.gls 2>/dev/null
[ -f $REFDIR/${FILP}.gls ] || cp ${FILO}.gls $REFDIR
diff ${FILO}.gls $REFDIR



#######
rm -rf $WORKDIR
