#!/bin/sh
set -e
rm -rf build pkg_root loderunner-1.0-1-x86_64.hpkg
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build -j$(nproc)

mkdir -p pkg_root/apps/LodeRunner/resources pkg_root/data/deskbar/menu/Applications
cp build/LodeRunner pkg_root/apps/LodeRunner/
cp -r assets pkg_root/apps/LodeRunner/
cp -r resources/*.json pkg_root/apps/LodeRunner/resources/ 2>/dev/null || true
ln -s /boot/system/apps/LodeRunner/LodeRunner pkg_root/data/deskbar/menu/Applications/LodeRunner

cat << 'PKG' > pkg_root/.PackageInfo
name			loderunner
version			1.0-1
architecture	x86_64
summary			"A remake of the classic 80s puzzle game Lode Runner"
description		"Lode Runner 2020 ported natively to Haiku using SDL2."
packager		"mieszko-kowalsky <mieszko-kowalsky@https://github.com>"
vendor			"Haiku Project"
licenses {
	"MIT"
}
copyrights {
	"2020-2026 Margitai Peter Mate / Haiku port by mieszko-kowalsky"
}
provides {
	loderunner = 1.0-1
	app:LodeRunner = 1.0-1
}
requires {
	haiku
	libsdl2
	libogg
	libvorbis
}
PKG

package create -C pkg_root loderunner-1.0-1-x86_64.hpkg
rm -rf pkg_root
echo "Gotowe! Utworzono paczke: loderunner-1.0-1-x86_64.hpkg"
