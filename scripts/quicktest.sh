#!/bin/bash
# Tests rapides de fonctionnement (petites tailles)
set -e
D=$(cd "$(dirname "$0")/.." && pwd)/bin
mkdir -p /tmp/tp5test && cd /tmp/tp5test
$D/testRand
$D/splitting save 3 10 > ref.txt
$D/splitting restore 3 10 > rest.txt
cat ref.txt
diff ref.txt rest.txt && echo "splitting : IDENTIQUE"
time $D/sim3DSphere --stream 1 10000000
mkdir -p st && $D/genStatus 3 30000000 st
$D/sim3DSphere --stream 2 10000000
$D/sim3DSphere st/Status02 10000000
time $D/sim3DNeutron --seq 2 1000000 st
$D/sim3DNeutron st/Status02 1000000
