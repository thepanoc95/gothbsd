#!/bin/sh -
#
# Build the kernel version string.  Mirrors sys/pic32/newvers.sh.
#
CV=`cat .compileversion 2>/dev/null || echo 0`
CV=`expr ${CV:-0} + 1`
OV=`cat .oldversion 2>/dev/null || echo`
GITREV=`git rev-list HEAD --count 2>/dev/null`

if [ "x$GITREV" = "x" ]
then
    GITREV="Untracked"
fi

if [ "x$GITREV" != "x$OV" ]
then
    CV=1
fi
echo $CV >.compileversion
echo $GITREV >.oldversion

echo $GITREV ${USER-root} `pwd` `date +'%Y-%m-%d'` `hostname` $CV | \
awk ' {
    version = $1;
    user = $2;
    dir = $3;
    date = $4;
    host = $5;
    cv = $6;
    printf "const char version[] = \"GothBSD 2.11 for ARM/GothBSD (RP2040), revision G%s build %d:\\n", version, cv;
    printf "     Compiled %s by %s@%s:\\n", date, user, host;
    printf "     %s\\n\";\n", dir;
}'
