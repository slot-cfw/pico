#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
card=${CARD:-build/sample}
work=build/film
media=site/docs/media
wanted=" $* "
mkdir -p "$work" "$media"
[ -f build/menu/menu_small.bin ] || cargo run -q --release --manifest-path tools/labels/Cargo.toml -- menu build/menu
cc -std=c11 -D_DARWIN_C_SOURCE -D_DEFAULT_SOURCE -Wall -Wextra -Werror -O2 -Icore -Itests site/film/film.c core/*.c -o "$work/film"

for game in catrap tetris-ds; do
    ffmpeg -v error -y -i "site/film/$game.png" -f rawvideo -pix_fmt bgr555le "$work/$game.raw"
done

clip() {
    name=$1
    game=$2
    still=$3
    shift 3
    case $wanted in "  " | *" $name "*) ;; *) return 0 ;; esac
    "$work/film" "$card" "$work/$game.raw" "$work/$name.raw" "$@"
    input="-f rawvideo -pix_fmt bgr555le -s 256x384 -r 60 -i $work/$name.raw"
    ffmpeg -v error -y $input -vf scale=768:1152:flags=neighbor -c:v libx264 -preset medium -crf 24 \
        -pix_fmt yuv420p -movflags +faststart -an "$media/$name.mp4"
    ffmpeg -v error -y $input -vf "select=eq(n\,$still),scale=768:1152:flags=neighbor" -frames:v 1 -c:v libwebp -quality 85 "$media/$name.webp"
    rm "$work/$name.raw"
}

clip main tetris-ds 0 "at:NDS/Pokemon" wait:70 Right wait:70 A wait:110 eject wait:40 Left wait:40 \
    R wait:60 Right wait:36 Right wait:36 Right wait:60 L wait:20
clip browse catrap 0 "at:GBA/Classic" wait:60 Right wait:40 Right wait:40 Right wait:60 Left wait:40 Left wait:40 Left wait:40
clip systems catrap 0 "at:NDS/Pokemon" wait:70 R wait:70 R wait:70 R wait:70 R wait:10
clip insert catrap 80 "at:GB/Catrap" wait:60 A wait:150
clip insert-ds tetris-ds 220 "at:NDS/Tetris" wait:60 A wait:150
clip eject catrap 100 "at:GB/Catrap" game wait:70 eject wait:80
clip menu catrap 80 "at:GB/Catrap" game wait:60 menu wait:50 Down wait:26 Down wait:26 Down wait:26 Down wait:40 Up wait:20 Up wait:20 Up wait:20 Up wait:20 B wait:40
clip states catrap 125 "at:GB/Catrap" game wait:50 menu wait:30 Down wait:30 A wait:50 A wait:50 menu wait:30 Down wait:16 Down wait:30 A wait:60 X wait:50
clip settings catrap 60 "at:GB/Catrap" wait:50 Start wait:50 Down wait:30 Down wait:30 A wait:40 A wait:40 Down wait:40 A wait:50 A wait:50 A wait:40 B wait:40 Up wait:16 Up wait:16 Up wait:20 B wait:40
