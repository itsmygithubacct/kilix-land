#!/bin/sh
# Authoring only. Keep the shipping atlases intact while reviewing a new pass.
set -eu
if [ "$#" -ne 1 ]; then
    echo "usage: sh fighter/tools/repack.sh /path/to/masters" >&2
    exit 2
fi
source_dir=$(cd "$1" && pwd)
cd "$(dirname "$0")/../.."
out=build/fighter/repacked
mkdir -p "$out"
"${CXX:-c++}" -std=c++17 -Wall -Wextra -O2 fighter/tools/pack.cpp \
    -lpng -o build/fighter/pack
for id in kilix badger keeper hare ram rook cipher patch mara kestrel \
          arden mira sol tamsin golem pip mo dot beryl moon
do
    build/fighter/pack "$source_dir/$id.png" "$out/$id.png"
done
for scene in hearthmarket nullmarket emberlight mapleloop title
do
    size=1024x576
    if [ "$scene" = title ]; then size=960x540; fi
    magick "$source_dir/$scene.png" -filter Lanczos -resize "${size}^" \
        -gravity center -extent "$size" -strip "PNG24:$out/$scene.png"
done
magick "$source_dir/logo.png" -filter Lanczos -resize 800x -strip "PNG32:$out/logo.png"
echo "Review $out before updating assets/fighter/art"
