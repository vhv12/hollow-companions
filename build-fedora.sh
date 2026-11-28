#!/bin/sh
set -eu

cd "$(dirname "$0")"
project=$(pwd)
theme=${1:-companions}
case "$theme" in
    miso) spec=fedora/miso-desktop.spec ;;
    hornet) spec=fedora/hornet/hornet-desktop.spec ;;
    companions) spec=fedora/companions/hollow-companions.spec ;;
    ghost) spec=fedora/ghost/ghost-desktop.spec ;;
    *) printf 'Usage: %s [miso|ghost|hornet|companions]\n' "$0" >&2; exit 2 ;;
esac

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

source=$(rpmspec -q --srpm --qf '%{name}-%{version}' "$spec")
mkdir -p "$work/$source/fedora/schemas" "$work/$source/fedora/po" "$work/$source/art" "$work/rpm/SOURCES"
cp build-fedora.sh LICENSE "$work/$source/"
cp art/draw.py "$work/$source/art/"
cp fedora/*.js fedora/*.py fedora/*.json fedora/*.desktop fedora/*.spec \
    fedora/README.txt fedora/miso-desktop "$work/$source/fedora/"
cp fedora/schemas/*.xml "$work/$source/fedora/schemas/"
cp fedora/po/*.po "$work/$source/fedora/po/"
if [ "$theme" = companions ]; then
    cp art/draw_ghost.py "$work/$source/art/"
    cp -R fedora/companions fedora/ghost fedora/hornet "$work/$source/fedora/"
elif [ "$theme" != miso ]; then
    cp "art/draw_$theme.py" "$work/$source/art/"
    cp -R "fedora/$theme" "$work/$source/fedora/"
fi
if [ "$theme" = hornet ]; then
    cp art/draw_ghost.py "$work/$source/art/"
    cp -R fedora/ghost "$work/$source/fedora/"
fi
tar -C "$work" -czf "$work/rpm/SOURCES/$source.tar.gz" "$source"

rpmbuild -bb --define "_topdir $work/rpm" --define "_tmppath $work" "$project/$spec"
for package in "$work/rpm/RPMS/noarch/"*.rpm; do
    cp "$package" "$project/"
    printf 'Built %s\n' "$project/${package##*/}"
done
