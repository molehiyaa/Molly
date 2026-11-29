#!/usr/bin/env bash
# Builds a double-clickable installer from dist/bundles
set -euo pipefail
D="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
if [ -f "$D/CMakeLists.txt" ]; then ROOT="$D"; else ROOT="$(dirname "$D")"; fi
B="$ROOT/dist/bundles"; T="$ROOT/dist/.pkgtmp"; OUT="$ROOT/dist/Molly-Installer.pkg"
rm -rf "$T" "$OUT"; mkdir -p "$T"

mk() { # id bundle install-location
  local id="$1" bundle="$2" loc="$3"
  mkdir -p "$T/root_$id"; cp -R "$B/$bundle" "$T/root_$id/"
  pkgbuild --analyze --root "$T/root_$id" "$T/$id.plist" >/dev/null
  /usr/libexec/PlistBuddy -c "Set :0:BundleIsRelocatable false" "$T/$id.plist" || true
  pkgbuild --root "$T/root_$id" --component-plist "$T/$id.plist" \
           --identifier "com.mollyaudio.molly.$id" --version 1.0.0 \
           --install-location "$loc" "$T/$id.pkg" >/dev/null
}
mk vst3 Molly.vst3      "/Library/Audio/Plug-Ins/VST3"
mk au   Molly.component "/Library/Audio/Plug-Ins/Components"
mk app  Molly.app       "/Applications"

productbuild --package "$T/vst3.pkg" --package "$T/au.pkg" --package "$T/app.pkg" "$OUT"
rm -rf "$T"
echo "Installer: $OUT"
