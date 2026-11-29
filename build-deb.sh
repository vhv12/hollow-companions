#!/bin/sh
set -eu
cd "$(dirname "$0")"
project=$(pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
root="$work/package"
ext="$root/usr/share/gnome-shell/extensions/ghost-desktop@nas"
doc="$root/usr/share/doc/hollow-companions"
python3 fedora/export_art.py --theme companions "$work/art"
install -d "$ext/schemas" "$ext/locale/ar/LC_MESSAGES" "$doc" "$root/DEBIAN"
cp -R "$work/art/sprites" "$ext/"
install -m644 "$work/art/sprites.js" fedora/companions/extension.js fedora/companions/metadata.json "$ext/"
install -m644 fedora/extension.js "$ext/deskExtension.js"
install -m644 fedora/ghost/extension.js "$ext/ghostDesk.js"
install -m644 fedora/activity.js "$ext/baseActivity.js"
install -m644 fedora/ghost/activity.js fedora/ghost/arms.js "$ext/"
install -m644 fedora/ghost/schemas/*.xml "$ext/schemas/"
glib-compile-schemas --strict "$ext/schemas"
msgfmt --check -o "$ext/locale/ar/LC_MESSAGES/hollow-companions.mo" fedora/ghost/ar.po
install -Dm755 fedora/miso-desktop "$root/usr/bin/hollow-companions"
install -Dm755 fedora/ghost/input.py "$root/usr/libexec/ghost-desktop-input"
install -Dm644 fedora/companions/ibus.xml "$root/usr/share/ibus/component/ghost-desktop.xml"
install -Dm644 "$work/art/companions-desktop.png" "$root/usr/share/icons/hicolor/256x256/apps/hollow-companions.png"
install -Dm644 fedora/companions/hollow-companions.desktop "$root/usr/share/applications/hollow-companions.desktop"
cat fedora/companions/ATTRIBUTION.txt LICENSE > "$doc/copyright"
sed '1cHollow Companions on GNOME 50' fedora/companions/README.txt > "$doc/README.txt"
version=$(python3 -c 'import json; print(json.load(open("fedora/companions/metadata.json"))["version-name"])')
cat > "$root/DEBIAN/control" <<CONTROL
Package: hollow-companions
Version: $version-1
Architecture: all
Section: gnome
Priority: optional
Maintainer: HK Digital Source <vhv12@users.noreply.github.com>
Depends: gnome-shell (>= 50~), gnome-shell (<< 51~), gnome-shell-common, ibus, python3-gi, gir1.2-ibus-1.0, libnotify-bin, libglib2.0-bin
Homepage: https://github.com/vhv12/hollow-companions
Description: Ghost and Hornet desktop companions for GNOME
 Choose a companion from the right-click menu and watch it type along.
CONTROL
find "$root" -type d -exec chmod 755 {} +
dpkg-deb --root-owner-group --build "$root" "$project/hollow-companions_${version}-1_all.deb"
