mkdir -p /tmp/h/.config/melonDS
export HOME=/tmp/h XDG_CONFIG_HOME=/tmp/h/.config XDG_RUNTIME_DIR=/tmp/h
export DISPLAY=:1 LIBGL_ALWAYS_SOFTWARE=1 QT_QPA_PLATFORM=xcb
cp -r /card /tmp/root
cp /card/_picoboot.nds /tmp/boot.nds
export MTOOLS_SKIP_CHECK=1
sync=true
if [ -n "${EMU_FULL:-}" ]; then
    sync=false
    truncate -s 40M /tmp/sd.img
    mkfs.vfat -F 16 -s 8 /tmp/sd.img >/dev/null
    mcopy -s -Q -i /tmp/sd.img /tmp/root/* ::
    for size in 8388608 4194304 2097152 1048576 524288 262144 131072 65536 32768 16384 8192 4096; do
        head -c $size /dev/zero >/tmp/fill
        while mcopy -Q -i /tmp/sd.img /tmp/fill "::fill$((n = ${n:-0} + 1))" 2>/dev/null; do :; done
        mdel -i /tmp/sd.img "::fill$n" 2>/dev/null
    done
    mdir -i /tmp/sd.img :: | tail -1 >/out/free.txt
fi
cat > /tmp/h/.config/melonDS/melonDS.toml <<C
[Emu]
DirectBoot = true
ExternalBIOSEnable = false
ConsoleType = 0
[DLDI]
Enable = true
ImagePath = "/tmp/sd.img"
ImageSize = 1
ReadOnly = false
FolderSync = $sync
FolderPath = "/tmp/root"
[3D]
Renderer = 0
[Screen]
UseGL = false
[Instance0]
[Instance0.Audio]
Volume = 0
[Instance0.Keyboard]
A = 88
B = 90
Select = 66
Start = 78
Right = 16777236
Left = 16777234
Up = 16777235
Down = 16777237
R = 87
L = 81
X = 83
Y = 65
C
Xvfb :1 -screen 0 300x460x24 >/dev/null 2>&1 &
sleep 1
openbox >/dev/null 2>&1 &
melonDS /tmp/boot.nds >/out/log.txt 2>&1 &
emulator=$!
shot=0
shoot() { import -window root "$(printf '/out/%02d-%s.png' $shot "$1")"; shot=$((shot + 1)); }
name() {
    case $1 in
        A) echo x ;; B) echo z ;; X) echo s ;; Y) echo a ;; L) echo q ;; R) echo w ;;
        Start) echo n ;; Select) echo b ;; *) echo "$1" ;;
    esac
}
sleep 9
xdotool search --name melonDS windowfocus >/dev/null 2>&1
shoot start
for step in "$@"; do
    case $step in
        wait:*) sleep "${step#wait:}" ;;
        burst:*) for i in $(seq "${step#burst:}"); do shoot burst; sleep 0.1; done ;;
        down:*) xdotool keydown "$(name "${step#down:}")" ;;
        up:*) xdotool keyup "$(name "${step#up:}")" ;;
        tap)
            eval "$(xdotool getwindowgeometry --shell "$(xdotool getactivewindow)")"
            xdotool mousemove $((X + WIDTH / 2)) $((Y + HEIGHT - 96)) mousedown 1
            sleep 0.2
            xdotool mouseup 1
            sleep 0.7
            ;;
        *)
            keys=
            for key in $(echo "$step" | tr + ' '); do keys="$keys $(name "$key")"; done
            for key in $keys; do xdotool keydown "$key"; done
            case $step in *+*) sleep 1 ;; *) sleep 0.12 ;; esac
            for key in $keys; do xdotool keyup "$key"; done
            sleep 0.7
            ;;
    esac
    shoot "$(echo "$step" | tr ':+' '--')"
done
sleep 1
xdotool key --clearmodifiers alt+F4
sleep 1
shoot closing
for i in 1 2 3 4 5 6; do kill -0 "$emulator" 2>/dev/null && sleep 0.5; done
kill -0 "$emulator" 2>/dev/null && echo "did not close" >/out/unclosed.txt
kill -9 "$emulator" 2>/dev/null
image=/tmp/sd.img
start=$(od -An -tu4 -j454 -N4 "$image" | tr -d " ")
[ "$(od -An -c -j54 -N3 "$image" | tr -d " ")" = FAT ] || [ "$(od -An -c -j82 -N3 "$image" | tr -d " ")" = FAT ] || image="$image@@$((start * 512))"
echo "image $image" >>/out/log.txt
mcopy -s -n -Q -i "$image" ::_slot /out/ 2>>/out/log.txt
for system in NDS GBA GBC GB; do
    mkdir -p "/out/saves/$system"
    mcopy -n -Q -i "$image" "::Games/$system/*.sav" "/out/saves/$system/" >/dev/null 2>&1
    mcopy -n -Q -i "$image" "::Games/$system/*.ys*" "/out/saves/$system/" >/dev/null 2>&1
done
exit 0
