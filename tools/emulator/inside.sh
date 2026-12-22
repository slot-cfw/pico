mkdir -p /tmp/h/.config/melonDS
export HOME=/tmp/h XDG_CONFIG_HOME=/tmp/h/.config XDG_RUNTIME_DIR=/tmp/h
export DISPLAY=:1 LIBGL_ALWAYS_SOFTWARE=1 QT_QPA_PLATFORM=xcb
cp -r /card /tmp/root
cp /card/_picoboot.nds /tmp/boot.nds
cat > /tmp/h/.config/melonDS/melonDS.toml <<'C'
[Emu]
DirectBoot = true
ExternalBIOSEnable = false
ConsoleType = 0
[DLDI]
Enable = true
ImagePath = "/tmp/sd.img"
ImageSize = 1
ReadOnly = false
FolderSync = true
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
        *)
            keys=
            for key in $(echo "$step" | tr + ' '); do keys="$keys $(name "$key")"; done
            for key in $keys; do xdotool keydown "$key"; done
            case $step in *+*) sleep 0.6 ;; *) sleep 0.12 ;; esac
            for key in $keys; do xdotool keyup "$key"; done
            sleep 0.7
            ;;
    esac
    shoot "$(echo "$step" | tr ':+' '--')"
done
export MTOOLS_SKIP_CHECK=1
sleep 1
kill -9 "$emulator"
image=/tmp/sd.img
start=$(od -An -tu4 -j454 -N4 "$image" | tr -d " ")
[ "$(od -An -c -j54 -N3 "$image" | tr -d " ")" = FAT ] || [ "$(od -An -c -j82 -N3 "$image" | tr -d " ")" = FAT ] || image="$image@@$((start * 512))"
echo "image $image" >>/out/log.txt
mcopy -s -n -Q -i "$image" ::_slot /out/ 2>>/out/log.txt
for system in NDS GBA GBC GB; do
    mkdir -p "/out/saves/$system"
    mcopy -n -Q -i "$image" "::Games/$system/*.sav" "/out/saves/$system/" >/dev/null 2>&1
done
exit 0
