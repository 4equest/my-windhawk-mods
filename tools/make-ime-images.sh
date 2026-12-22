#!/bin/sh
# Makes images/ime-mode-cursor from the pointers drawn by the test program.
# Needs ImageMagick. Run it in the root of the repository after
# build.ps1 -Mod ime-mode-cursor -Test.
set -e
work=out/ime
to=images/ime-mode-cursor
mkdir -p "$work" "$to"
out/ime-mode-cursor-x64-test.exe "$work"

# The left half of each file has a light background, the right half a dark one.
crop() {
    magick "$work/$1-96-$2.bmp" -crop 160x144+$3+0 +repage "$work/$1-$2-$4.png"
}
for pointer in IBeam Arrow Hand No; do
    for mode in 0 1 2; do
        crop $pointer $mode 0 light
        crop $pointer $mode 192 dark
    done
done

row() {
    magick "$work/$1-0-light.png" "$work/$1-1-light.png" "$work/$1-2-light.png" \
        "$work/$1-0-dark.png" "$work/$1-1-dark.png" "$work/$1-2-dark.png" \
        +append "$work/row-$1.png"
}
row IBeam
row Arrow
row Hand
row No
magick "$work/row-IBeam.png" "$work/row-Arrow.png" "$work/row-Hand.png" \
    "$work/row-No.png" -append -strip "$to/pointers.png"

for mode in 0 1 2; do
    magick "$work/IBeam-$mode-light.png" "$work/IBeam-$mode-dark.png" \
        +append "$work/frame-$mode.png"
done
magick -delay 110 "$work/frame-0.png" "$work/frame-1.png" "$work/frame-2.png" \
    -loop 0 -strip -layers optimize "$to/modes.gif"
