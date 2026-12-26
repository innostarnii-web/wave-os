set -e
cd "$(dirname "$0")"
(cd root && find . | cpio -o -H newc -R 0:0 2>/dev/null | zstd -q -T0 -10) > initramfs.gz
rm -rf iso; mkdir -p iso/boot/grub
cp splash.png iso/boot/
cp ${KERNEL_DIR:-linux-6.12.123}/arch/x86/boot/bzImage initramfs.gz iso/boot/
cat > iso/boot/grub/grub.cfg <<'G'
set timeout=3
set timeout_style=hidden
insmod all_video
insmod gfxterm
insmod png
set gfxmode=1024x768x32,1024x768,auto
set gfxpayload=keep
if loadfont /boot/grub/fonts/unicode.pf2; then terminal_output gfxterm; background_image /boot/splash.png; fi
menuentry "WaveOS 4" {
  echo "Загрузка WaveOS 4..."
  linux /boot/bzImage quiet loglevel=3 vt.global_cursor_default=0 video=efifb:1024x768
  initrd /boot/initramfs.gz
}
menuentry "WaveOS (safe graphics / безопасная графика)" {
  linux /boot/bzImage loglevel=4 nomodeset
  initrd /boot/initramfs.gz
}
G
grub-mkrescue -o WaveOS4.iso iso >iso.log 2>&1
