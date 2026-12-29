#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Make the website (overview, the editor with its installer) from the last build, and optionally serve it.
#   tools/site.sh [VERSION] [--serve]     -> build/site   (VERSION: default the firmware's, firmware/src/ui.c;
#   build/tugboat-VERSION.fwsc if it is there, else build/tugboat.fwsc; a suffix, 26.1-beta1, marks the site as a beta)
set -e
cd "$(dirname "$0")/.."
PY=python3
VER=$(sed -n 's/^#define FELUCCA_VERSION "TUGBOAT \([^"]*\)".*/\1/p' firmware/src/ui.c)
SERVE=0
for a in "$@"; do
    case "$a" in --serve) SERVE=1 ;; *) VER="$a" ;; esac
done
PKG="build/tugboat-$VER.fwsc"
[ -f "$PKG" ] || PKG=build/tugboat.fwsc
[ -f "$PKG" ] || { echo "site.sh: no $PKG (run ./build.sh first)"; exit 1; }
case "$VER" in *-*) BETA=--beta ;; *) BETA= ;; esac
rm -rf build/site
"$PY" tools/gen_film.py                          # the firmware's screens for the overview's 3D FM-1
"$PY" tools/gen_play.py || [ $? = 3 ]             # the firmware as WebAssembly, for the editor's demo
sh tools/get_bootloader.sh || [ $? = 3 ]          # its bootloader, for the same
"$PY" web/make_site.py "$PKG" "$VER" build/site $BETA
# the manual (web/manual: Astro Starlight, needs Node 22.23+); a site to publish must have it, a local one may go without
if command -v npm >/dev/null; then
    export ASTRO_TELEMETRY_DISABLED=1
    ( cd web/manual && { [ -d node_modules ] || npm ci --no-fund --no-audit; } && npm run build ) >build/manual.log 2>&1 \
        || { tail -20 build/manual.log; echo "site.sh: the manual did not build (build/manual.log)"; exit 1; }
    rm -rf build/site/manual && cp -R build/manual build/site/manual
else
    echo "site.sh: no Node.js, so no manual on this site"
fi
touch build/site/.nojekyll
if [ "$SERVE" = 1 ]; then
    rm -rf build/serve && mkdir -p build/serve && ln -s ../site build/serve/tugboat-fm1     # (the manual knows its address)
    echo "site: http://localhost:8767/tugboat-fm1/  (Web MIDI needs localhost or https; Ctrl+C stops)"
    exec "$PY" -m http.server 8767 --bind 127.0.0.1 --directory build/serve
fi
