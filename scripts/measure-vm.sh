#!/bin/sh
# تشغيل الأيزو في QEMU وقياس الرام + سكرين شوت (للتجربة على أي جهاز فيه qemu)
set -e
ISO="${1:-hook-os.iso}"
rm -f /tmp/serial.log /tmp/shot.ppm
qemu-system-x86_64 -m 2048 -smp 2 -accel tcg -cpu max \
  -drive file="$ISO",media=cdrom,readonly=on -boot d \
  -display none -vga std -monitor unix:/tmp/qmon,server,nowait \
  -serial file:/tmp/serial.log -daemonize
for i in $(seq 1 30); do sleep 20; grep -q HOOK-OS-REPORT /tmp/serial.log && break; done
sleep 20
echo "screendump /tmp/shot.ppm" | socat - UNIX-CONNECT:/tmp/qmon
sleep 2
convert /tmp/shot.ppm screenshot.png || true
pkill -f qemu-system || true
grep -A10 HOOK-OS-REPORT /tmp/serial.log || true
