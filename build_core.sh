#!/usr/bin/env bash
# Universal (arm64 + x86_64) build -> dist/bundles, ad-hoc signed, plus shareable zips.
set -euo pipefail
D="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
if [ -f "$D/CMakeLists.txt" ]; then ROOT="$D"; else ROOT="$(dirname "$D")"; fi
CMAKE="${CMAKE_BIN:-cmake}"

"$CMAKE" -S "$ROOT" -B "$ROOT/build" -DCMAKE_BUILD_TYPE=Release
"$CMAKE" --build "$ROOT/build" --config Release --parallel "$(sysctl -n hw.ncpu)"

OUT="$ROOT/dist/bundles"
rm -rf "$OUT"; mkdir -p "$OUT"
for name in Molly.vst3 Molly.component Molly.app; do
  src="$(find "$ROOT/build" -type d -name "$name" -path "*_artefacts*" -not -path "*/Contents/*" | head -n1)"
  [ -n "$src" ] || { echo "ERROR: $name not found"; exit 1; }
  cp -R "$src" "$OUT/"
  xattr -cr "$OUT/$name" || true
  codesign --force --deep --sign - "$OUT/$name"
done

echo "--- architectures ---"
for name in Molly.vst3 Molly.component Molly.app; do
  printf "%s: " "$name"; lipo -archs "$OUT/$name/Contents/MacOS/Molly"
done

( cd "$OUT" && for n in Molly.vst3 Molly.component; do ditto -c -k --keepParent "$n" "../Molly-${n##*.}.zip"; done )
echo "Zips: $ROOT/dist/Molly-vst3.zip  $ROOT/dist/Molly-component.zip"
