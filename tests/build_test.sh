#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
[ -f launcher/launcher.nds ] || { echo "build_test: build the launcher first"; exit 1; }
LC_ALL=C grep -aq ds-carousel-launcher launcher/launcher.nds || { echo "build_test: launcher.nds has no marker"; exit 1; }
echo "build ok"
