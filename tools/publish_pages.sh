#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Publish build/site (tools/site.sh) to GitHub Pages: the branch gh-pages of origin, replaced each time.
#   tools/publish_pages.sh
set -e
cd "$(dirname "$0")/.."
[ -f build/site/index.html ] || { echo "publish_pages.sh: no build/site (run tools/site.sh first)"; exit 1; }
[ -f build/site/manual/index.html ] || { echo "publish_pages.sh: the site has no manual (Node.js missing when tools/site.sh ran?)"; exit 1; }
REMOTE=$(git remote get-url origin)
REV=$(git rev-parse --short HEAD)
TMP=$(mktemp -d)
cp -R build/site/. "$TMP/"
cd "$TMP"
git init -q -b gh-pages
git add -A
git -c user.name="$(git -C "$OLDPWD" config user.name)" -c user.email="$(git -C "$OLDPWD" config user.email)" \
    commit -q -m "Site from $REV"
git push -q -f "$REMOTE" gh-pages
cd - >/dev/null
rm -rf "$TMP"
SLUG=$(echo "$REMOTE" | sed -E 's#(git@github.com:|https://github.com/)##; s#\.git$##')
echo "published: https://$(echo "${SLUG%%/*}" | tr 'A-Z' 'a-z').github.io/${SLUG#*/}/"
