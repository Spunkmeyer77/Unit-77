#!/bin/bash
# Packs a Release build into dist/Diode77-<version>-Linux-x86_64.tar.gz (with an install script)
set -euo pipefail
cd "$(dirname "$0")/.."

VERSION=$(sed -nE 's/^project\(Diode77 VERSION ([0-9.]+)\).*/\1/p' CMakeLists.txt)
ART="build/Diode77_artefacts/Release"
NAME="Diode77-$VERSION-Linux-$(uname -m)"
STAGE="dist/$NAME"

rm -rf "$STAGE" && mkdir -p "$STAGE"
cp -R "$ART/VST3/Diode 77.vst3"   "$STAGE/"
cp -R "$ART/LV2/Diode 77.lv2"     "$STAGE/"
cp    "$ART/Standalone/Diode 77"  "$STAGE/"

cat > "$STAGE/install.sh" <<'EOS'
#!/bin/bash
# Installs Diode 77 for the current user (no root needed).
set -e
cd "$(dirname "$0")"
mkdir -p ~/.vst3 ~/.lv2 ~/.local/bin
rm -rf ~/.vst3/"Diode 77.vst3" ~/.lv2/"Diode 77.lv2"
cp -R "Diode 77.vst3" ~/.vst3/
cp -R "Diode 77.lv2"  ~/.lv2/
cp "Diode 77" ~/.local/bin/Diode77 && chmod +x ~/.local/bin/Diode77
echo "Installed: ~/.vst3/Diode 77.vst3, ~/.lv2/Diode 77.lv2, ~/.local/bin/Diode77"
echo "Rescan plug-ins in your DAW (Bitwig, Reaper, Ardour...)."
EOS

cat > "$STAGE/uninstall.sh" <<'EOS'
#!/bin/bash
rm -rf ~/.vst3/"Diode 77.vst3" ~/.lv2/"Diode 77.lv2" ~/.local/bin/Diode77
echo "Diode 77 removed."
EOS
chmod +x "$STAGE/install.sh" "$STAGE/uninstall.sh"

cat > "$STAGE/README.txt" <<EOS
Diode 77 $VERSION - KPR-77-style programmable rhythm composer - Transistor Labs

Install:    ./install.sh      (VST3 -> ~/.vst3, LV2 -> ~/.lv2, app -> ~/.local/bin/Diode77)
Uninstall:  ./uninstall.sh
Needs: ALSA or JACK, X11, FreeType (standard on desktop distributions).
EOS

tar -C dist -czf "dist/$NAME.tar.gz" "$NAME"
rm -rf "$STAGE"
echo "==> Done: dist/$NAME.tar.gz"
