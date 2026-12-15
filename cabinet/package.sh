#!/bin/sh
# Build a local bundle from this checkout and its actual linked dependencies.
set -eu
umask 022
kit=$1
assets=$2
duel=$3
out=build/cabinet
stage=$(mktemp -d "$out/bundle-XXXXXX")
trap 'rm -rf -- "$stage"' EXIT
trap 'exit 1' INT TERM HUP
root=$stage/kilix-arcade
install -d "$root/licenses" "$root/assets"
install -m 755 -s kilix-fighter kilix-wrestling kilix-boxing "$root/"
install -m 644 LICENSE "$root/LICENSE"
install -m 644 assets/LICENSE "$root/assets/LICENSE"
install -m 644 cabinet/PLAY.md "$root/README.md"

session="$kit/third_party/kitty-terminal-session"
for lib in "$kit" "$assets" "$duel" "$kit/third_party/kilix-state" \
           "$kit/third_party/pcm-mixer" "$kit/third_party/soft-raster" \
           "$session" "$session/third_party/kitty-framebuffer" \
           "$session/third_party/kitty-input" \
           "$session/third_party/kitty-input/third_party/kitty_keyboard"
do
    install -m 644 "$lib/LICENSE" "$root/licenses/$(basename "$lib").txt"
done

for game in fighter wrestling boxing
do
    dir="assets/$game"
    install -d "$root/$dir/art" "$root/$dir/audio"
    install -m 644 "$dir/manifest.json" "$dir/prompts.json" "$root/$dir/"
    install -m 644 "$dir"/art/*.png "$root/$dir/art/"
    install -m 644 "$dir"/audio/*.wav "$dir/audio/manifest.json" "$root/$dir/audio/"
done

# Run from a different working directory to catch missing runtime data.
unset KILIX_FIGHTER_ASSETS KILIX_WRESTLING_ASSETS KILIX_BOXING_ASSETS
(
    cd "$stage"
    ./kilix-arcade/kilix-fighter --headless 1800
    ./kilix-arcade/kilix-wrestling --headless 1800
    ./kilix-arcade/kilix-boxing --headless 1800
)
name=kilix-arcade-$(uname -s | tr '[:upper:]' '[:lower:]')-$(uname -m).tar.gz
tar --sort=name --mtime=@0 --owner=0 --group=0 --numeric-owner \
    -C "$stage" -czf "$stage/$name" kilix-arcade
mv "$stage/$name" "$out/$name"
(cd "$out" && sha256sum "$name" > "$name.sha256")
echo "Ready in $out/$name"
