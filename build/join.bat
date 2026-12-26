@echo off
cd /d "%~dp0"
copy /b WaveOS4.iso.part0+WaveOS4.iso.part1+WaveOS4.iso.part2 WaveOS4.iso
if errorlevel 1 echo ERROR: not all parts found
certutil -hashfile WaveOS4.iso SHA256
echo need: e7b2c7b7aa580a7bd4214839687b2c770d7af600ab946310ad06539a9f2fbc0f
pause
