#!/bin/sh
# Rebuild into a review directory without touching either game's art bank.
set -eu
if [ "$#" -ne 1 ]; then
    echo "usage: sh wrestling/tools/repack.sh /path/to/masters" >&2
    exit 2
fi
source_dir=$(cd "$1" && pwd)
cd "$(dirname "$0")/../.."
out=build/wrestling/repacked
mkdir -p "$out"
"${CXX:-c++}" -std=c++17 -Wall -Wextra -O2 cabinet/pack.cpp \
    -lpng -o build/wrestling/pack
for id in kilix badger keeper hare ram rook cipher patch mara kestrel \
          arden mira sol tamsin golem pip mo dot beryl moon
do
    build/wrestling/pack "$source_dir/$id.png" "$out/$id.png" wrestling
done
# Match the losslessly recompressed release sheet.
magick "$out/kilix.png" -define png:compression-level=9 -strip "PNG32:$out/kilix.png"
build/wrestling/pack "$source_dir/referee.png" "$out/referee.png" referee
for id in foundry grid spire orbit
do
    magick "$source_dir/$id.png" -filter Lanczos -resize '1024x342!' \
        -strip "PNG24:$out/$id.png"
done
magick "$source_dir/title.png" -filter Lanczos -resize '960x540^' \
    -gravity center -extent 960x540 -strip "PNG24:$out/title.png"
magick "$source_dir/logo.png" -filter Lanczos -resize '800x400!' -strip "PNG32:$out/logo.png"
echo "Review $out before updating assets/wrestling/art"
