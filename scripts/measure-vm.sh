#!/bin/sh
# قياس النسخة في QEMU: بيقلع الأيزو، يختار Try Hook OS، يستنى تقرير الإقلاع، ويصوّر.
set -u
ISO="${1:-hook-os.iso}"
MON="${TMPDIR:-/tmp}/hook-os-qmon.sock"
SERIAL="${TMPDIR:-/tmp}/hook-os-serial.log"
PIDFILE="${TMPDIR:-/tmp}/hook-os-qemu.pid"
MENU_SHOT="${TMPDIR:-/tmp}/hook-os-menu.ppm"
DESK_SHOT="${TMPDIR:-/tmp}/hook-os-desktop.ppm"

rm -f "$MON" "$SERIAL" "$PIDFILE" "$MENU_SHOT" "$DESK_SHOT"

cleanup() {
    if [ -f "$PIDFILE" ]; then
        kill "$(cat "$PIDFILE")" 2>/dev/null || true
    fi
}
trap cleanup EXIT INT TERM

qemu-system-x86_64 -m 2048 -smp 2 -machine q35 -accel tcg -cpu max \
  -drive file="$ISO",media=cdrom,readonly=on -boot d \
  -display none -vga std -no-reboot \
  -monitor "unix:$MON,server,nowait" -serial "file:$SERIAL" \
  -pidfile "$PIDFILE" -daemonize

i=0
while [ ! -S "$MON" ] && [ "$i" -lt 30 ]; do sleep 1; i=$((i + 1)); done
if [ ! -S "$MON" ]; then echo "QEMU monitor didn't start"; exit 1; fi

# استنى GRUB، صوّر القائمة، وبعدين اختار "Try Hook OS" (تحت مرة + Enter)
sleep 60
printf 'screendump %s\n' "$MENU_SHOT" | socat - "UNIX-CONNECT:$MON" >/dev/null 2>&1 || true
sleep 2
printf 'sendkey down\n' | socat - "UNIX-CONNECT:$MON" >/dev/null 2>&1 || true
sleep 2
printf 'sendkey ret\n' | socat - "UNIX-CONNECT:$MON" >/dev/null 2>&1 || true

# استنى النسخة تقلع وتكتب التقرير (لحد ١٠ دقايق)
SEEN=0
i=0
while [ "$i" -lt 30 ]; do
    sleep 20
    if grep -q HOOK-OS-REPORT "$SERIAL" 2>/dev/null; then SEEN=1; break; fi
    i=$((i + 1))
done
sleep 30

printf 'screendump %s\n' "$DESK_SHOT" | socat - "UNIX-CONNECT:$MON" >/dev/null 2>&1 || true
sleep 2

if [ -f "$MENU_SHOT" ]; then
    convert "$MENU_SHOT" screenshot-menu.png 2>/dev/null || magick "$MENU_SHOT" screenshot-menu.png 2>/dev/null || true
fi
if [ -f "$DESK_SHOT" ]; then
    convert "$DESK_SHOT" screenshot-desktop.png 2>/dev/null || magick "$DESK_SHOT" screenshot-desktop.png 2>/dev/null || true
fi

echo "---- تقرير الإقلاع من السيريال ----"
grep -A10 HOOK-OS-REPORT "$SERIAL" 2>/dev/null || true

if [ "$SEEN" -ne 1 ]; then
    echo "مفيش تقرير إقلاع (HOOK-OS-REPORT) في $SERIAL — النسخة يمكن ما قلعتش للديسكتوب."
    exit 1
fi
