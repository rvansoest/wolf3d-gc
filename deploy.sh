#!/bin/sh
# Builds wolf3d.dol and spear.dol and puts them on an SD card in the Swiss layout:
#   ./deploy.sh /path/to/sd   ->  <sd>/apps/wolf3d|spear/default.dol + opening.bnr
# The game files are NOT included: copy your own (*.WL6 / *.WL1, for Spear *.SOD) into the same folder.
set -e
cd "$(dirname "$0")"
./build.sh -j8
if [ -n "$1" ]; then
	for g in wolf3d spear; do
		mkdir -p "$1/apps/$g"
		cp -v $g.dol "$1/apps/$g/default.dol"
		cp -v banners/$g.bnr "$1/apps/$g/opening.bnr"
	done
	sync
else
	echo "Built wolf3d.dol spear.dol; on the SD: apps/<name>/default.dol + opening.bnr (banners/<name>.bnr)"
fi
