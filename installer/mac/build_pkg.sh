#!/bin/bash
# Crea el instalador .pkg de Mac. Uso: build_pkg.sh <version> <carpeta con VST3 CLAP AU AAX> <salida.pkg>
set -euo pipefail
VER="$1"; SRC="$2"; OUT="$3"
W=$(mktemp -d); P="$W/packages"; mkdir -p "$P"
mk() { # id nombre carpeta_origen destino
  local root="$W/root_$1"; mkdir -p "$root$4"
  cp -R "$SRC/$3"/* "$root$4/"
  pkgbuild --root "$root" --identifier "com.gcostudios.buscompdm.$1" --version "$VER" --install-location / "$P/$1.pkg"
}
mk vst3 VST3 VST3 "/Library/Audio/Plug-Ins/VST3"
mk au   AU   AU   "/Library/Audio/Plug-Ins/Components"
mk clap CLAP CLAP "/Library/Audio/Plug-Ins/CLAP"
mk aax  AAX  AAX  "/Library/Application Support/Avid/Audio/Plug-Ins"
cat > "$W/dist.xml" <<XML
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
  <title>GCO BusComp DM</title>
  <options customize="always" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <domains enable_anywhere="false" enable_localSystem="true"/>
  <choices-outline>
    <line choice="vst3"/><line choice="au"/><line choice="clap"/><line choice="aax"/>
  </choices-outline>
  <choice id="vst3" title="VST3" description="Reaper, Ableton, Cubase, Studio One, FL Studio..." start_selected="true"><pkg-ref id="com.gcostudios.buscompdm.vst3"/></choice>
  <choice id="au"   title="Audio Unit (AU)" description="Logic Pro, GarageBand y otros DAW de Mac" start_selected="true"><pkg-ref id="com.gcostudios.buscompdm.au"/></choice>
  <choice id="clap" title="CLAP" description="Bitwig, Reaper, Studio One..." start_selected="true"><pkg-ref id="com.gcostudios.buscompdm.clap"/></choice>
  <choice id="aax"  title="AAX (Pro Tools)" description="Sin firmar: solo funciona en Pro Tools Developer" start_selected="false"><pkg-ref id="com.gcostudios.buscompdm.aax"/></choice>
  <pkg-ref id="com.gcostudios.buscompdm.vst3" version="$VER">vst3.pkg</pkg-ref>
  <pkg-ref id="com.gcostudios.buscompdm.au"   version="$VER">au.pkg</pkg-ref>
  <pkg-ref id="com.gcostudios.buscompdm.clap" version="$VER">clap.pkg</pkg-ref>
  <pkg-ref id="com.gcostudios.buscompdm.aax"  version="$VER">aax.pkg</pkg-ref>
</installer-gui-script>
XML
productbuild --distribution "$W/dist.xml" --package-path "$P" "$OUT"
