#!/bin/sh
#
# Test the lpmove command.
#
# Copyright © 2026 by OpenPrinting.
#
# Licensed under Apache License v2.0.  See the file "LICENSE" for more
# information.
#

echo "Move Setup Test"
echo ""
echo "    lpadmin -p Test_Move -E -v file:///dev/null -u deny:nobody"
$runcups $VALGRIND ../systemv/lpadmin -p Test_Move -E -v file:///dev/null -u deny:nobody 2>&1
if test $? != 0; then
	echo "    FAILED"
	exit 1
else
	echo "    PASSED"
fi
echo ""

echo "Move Job To Denied Printer Test"
echo ""
echo "    lp -U nobody -d Test1 -o job-hold-until=indefinite testfile.jpg"
jobid=`$runcups $VALGRIND ../systemv/lp -U nobody -d Test1 -o job-hold-until=indefinite ../examples/testfile.jpg | sed -n 's/^request id is \([^ ]*\) .*/\1/p'`
echo "    CUPS_USER=nobody lpmove $jobid Test_Move"
CUPS_USER=nobody $runcups $VALGRIND ../systemv/lpmove $jobid Test_Move 2>&1
if test $? = 0 -o "x$jobid" = x -o "x`$runcups $VALGRIND ../systemv/lpstat -o Test_Move`" != x; then
	echo "    FAILED"
	$runcups ../systemv/cancel -a 2>&1
	exit 1
else
	echo "    PASSED"
fi
echo ""

echo "Move Job For Another User Test"
echo ""
echo "    lpmove $jobid Test_Move"
$runcups $VALGRIND ../systemv/lpmove $jobid Test_Move 2>&1
if test $? != 0 -o "x`$runcups $VALGRIND ../systemv/lpstat -o Test_Move`" = x; then
	echo "    FAILED"
	exit 1
else
	echo "    PASSED"
fi
echo ""

echo "Move Cleanup Test"
echo ""
echo "    lpadmin -x Test_Move"
$runcups $VALGRIND ../systemv/lpadmin -x Test_Move 2>&1
if test $? != 0; then
	echo "    FAILED"
	exit 1
else
	echo "    PASSED"
fi
echo ""
