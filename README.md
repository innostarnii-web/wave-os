# WaveOS 4

[Русский](#русский) · [English](#english)

## Русский

Маленькая учебная ОС на ядре Linux 6.12.123 со своим рабочим столом, который рисует прямо во фреймбуфер.

**Что есть:** рабочий стол, терминал, простой браузер (links2, без JavaScript), установка на диск, Wi-Fi, установка прошивок, докачка Python и C/C++, запуск файлов командой `run`.

**Запуск:** скачайте репозиторий (Code → Download ZIP), запустите `build/join.bat` (Linux: `build/join.sh`), запишите полученный `WaveOS4.iso` на флешку в Rufus в режиме **DD**. BIOS и UEFI, только x86_64, Secure Boot отключить.

**Внимание:** установка стирает выбранный диск целиком.

Формат файла для `run`:

```
lang = python

print("Привет")
```

Поддерживаются `python`, `c`, `cpp`, `sh`.

**Проверено:** установка и загрузка с диска в QEMU с 1 ГБ памяти (BIOS и UEFI). UEFI на реальном компьютере не проверялся.

## English

A small hobby OS built on Linux 6.12.123 with its own desktop that draws straight to the framebuffer.

**Features:** desktop, terminal, simple browser (links2, no JavaScript), disk installer, Wi-Fi, firmware installer, on-demand Python and C/C++, and a `run` command for code files.

**Usage:** download the repository (Code → Download ZIP), run `build/join.bat` (Linux: `build/join.sh`) and write the resulting `WaveOS4.iso` to a USB stick with Rufus in **DD** mode. BIOS and UEFI, x86_64 only, Secure Boot must be off.

**Warning:** installing erases the whole selected disk.

`run` file format: the first line is `lang = python` (or `c`, `cpp`, `sh`), the code follows.

**Tested:** installing and booting from disk in QEMU with 1 GB of RAM (BIOS and UEFI). UEFI has not been tried on real hardware.

## Sources / Исходники

- `src/` — desktop, icons, image build script / рабочий стол, иконки, сборка образа
- `rootfs/` — init and system scripts / init и системные скрипты
- `kernel/` — kernel config / конфиг ядра

`src/build.sh` only packs an already prepared `root/` directory into an ISO; the step that collects BusyBox, libraries and firmware into it is not scripted yet.
`src/build.sh` только упаковывает готовую папку `root/` в ISO; сборка самой папки (BusyBox, библиотеки, прошивки) пока не оформлена скриптом.

## Third-party components / Сторонние компоненты

The ISO contains software under its own licenses (GPL and others) / В образе есть программы под своими лицензиями:

- [Linux 6.12.123](https://github.com/gregkh/linux/tree/v6.12.123)
- [BusyBox 1.36.1](https://github.com/mirror/busybox/tree/1_36_1) (`CONFIG_STATIC=y`, `CONFIG_TC` off)
- GRUB, links2, gpm, wpa_supplicant, iw, curl, e2fsprogs, util-linux, glibc and other libraries: Ubuntu packages / пакеты Ubuntu ([sources](https://packages.ubuntu.com/))
- [linux-firmware](https://gitlab.com/kernel-firmware/linux-firmware): see its WHENCE file for licenses
- DejaVu fonts
