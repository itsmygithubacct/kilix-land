#!/bin/sh
# Build a fresh review copy without modifying any shipped assets.
set -eu
if [ "$#" -ne 1 ]; then
    echo "usage: sh boxing/tools/repack.sh /path/to/masters" >&2
    exit 2
fi
src=$(cd "$1" && pwd)
cd "$(dirname "$0")/../.."
out=build/boxing/repacked
mkdir -p "$out"
"${CXX:-c++}" -O2 -std=c++17 -Wall -Wextra cabinet/pack.cpp -lpng -o build/boxing/pack
for id in kilix badger keeper hare ram rook cipher patch mara kestrel \
          arden mira sol tamsin golem pip mo dot beryl moon
do
    build/boxing/pack "$src/$id.png" "$out/$id.png" boxing
    build/boxing/pack "$src/motion-$id.png" "$out/motion-$id.png" motion
done
# Keep the published compression settings reproducible for this sheet.
magick "$out/cipher.png" -define png:compression-level=9 -strip "PNG32:$out/cipher.png"
build/boxing/pack "$src/kit.png" "$out/kit.png" kit
for id in switchyard pier sunspire orbit
do
    magick "$src/$id.png" -filter Lanczos -resize '1024x576!' -strip "PNG24:$out/$id.png"
done
magick "$src/title.png" -filter Lanczos -resize '960x540!' -strip "PNG24:$out/title.png"
magick "$src/logo.png" -filter Lanczos -resize '800x400!' -strip "PNG32:$out/logo.png"
echo "Review $out before updating assets/boxing/art"
