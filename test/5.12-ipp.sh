#!/bin/sh
#
# Test the IPP backend with a busy printer.
#
# Copyright © 2026 by OpenPrinting.
#
# Licensed under Apache License v2.0.  See the file "LICENSE" for more
# information.
#

port=`expr $IPP_PORT + 1`
uri="ipp://localhost:$port/ipp/print"

echo "IPP Backend Busy Test"
echo ""

mkdir "$BASE/ippeveprinter"
$runcups $VALGRIND ../tools/ippeveprinter -d "$BASE/ippeveprinter" -r off -n localhost -p $port -f application/pdf Test >/dev/null 2>&1 &
ippeveprinter=$!

tries=0
until $runcups ../tools/ipptool -q $uri ../examples/get-printer-attributes.test 2>/dev/null; do
	tries=`expr $tries + 1`
	if test $tries = 30; then
		echo "    FAILED (unable to start ippeveprinter)"
		kill $ippeveprinter
		exit 1
	fi
	sleep 1
done

# ippeveprinter accepts one job at a time, so a job without a document keeps it
# busy...
cat >"$BASE/create-job.test" <<EOF
{
	OPERATION Create-Job
	GROUP operation-attributes-tag
	ATTR charset attributes-charset utf-8
	ATTR language attributes-natural-language en
	ATTR uri printer-uri \$uri
	STATUS successful-ok
}
EOF
$runcups ../tools/ipptool -t $uri "$BASE/create-job.test"

# File descriptor 4 is the side-channel, status 7 is CUPS_BACKEND_RETRY_CURRENT
echo "    ipp 1 user title 1 \"\""
echo "%PDF-1.4" | CONTENT_TYPE=application/pdf DEVICE_URI="$uri?snmp=off" $runcups $VALGRIND ../backend/ipp 1 user title 1 "" 2>&1 3>/dev/null 4</dev/null
status=$?

kill $ippeveprinter

if test $status != 7; then
	echo "    FAILED (exit status $status, expected 7)"
	exit 1
else
	echo "    PASSED"
fi
echo ""
