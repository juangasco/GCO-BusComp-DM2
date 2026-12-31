#!/bin/bash
# Crea el .deb y el .tar.gz (con install.sh) para Linux.
# Uso: build_linux.sh <version> <carpeta con VST3 y CLAP> <carpeta de salida>
set -euo pipefail
VER="$1"; SRC="$2"; OUT="$3"; mkdir -p "$OUT"
# --- .deb ---
D=$(mktemp -d)/gco-buscomp-dm; mkdir -p "$D/DEBIAN" "$D/usr/lib/vst3" "$D/usr/lib/clap"
cp -R "$SRC/VST3/"*  "$D/usr/lib/vst3/"
cp    "$SRC/CLAP/"*.clap "$D/usr/lib/clap/"
cat > "$D/DEBIAN/control" <<CTL
Package: gco-buscomp-dm
Version: $VER
Section: sound
Priority: optional
Architecture: amd64
Maintainer: GCO Studios
Description: GCO BusComp DM - compresor de bus (VST3 y CLAP)
CTL
dpkg-deb --build --root-owner-group "$D" "$OUT/GCO-BusComp-DM-Linux.deb"
# --- tar.gz con instalador por usuario ---
T=$(mktemp -d)/GCO-BusComp-DM-Linux; mkdir -p "$T"
cp -R "$SRC/VST3" "$SRC/CLAP" "$T/"
cat > "$T/install.sh" <<'SH'
#!/bin/bash
# Instala en tu usuario (~/.vst3 y ~/.clap). No pide root.
set -e
cd "$(dirname "$0")"
mkdir -p ~/.vst3 ~/.clap
cp -R VST3/* ~/.vst3/
cp CLAP/*.clap ~/.clap/
echo "Listo: instalado en ~/.vst3 y ~/.clap. Reinicia tu DAW y vuelve a escanear plugins."
SH
chmod +x "$T/install.sh"
tar -C "$(dirname "$T")" -czf "$OUT/GCO-BusComp-DM-Linux.tar.gz" GCO-BusComp-DM-Linux
