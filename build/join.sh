#!/bin/sh
cd "$(dirname "$0")" && cat WaveOS4.iso.part? > WaveOS4.iso && echo "e7b2c7b7aa580a7bd4214839687b2c770d7af600ab946310ad06539a9f2fbc0f  WaveOS4.iso" | sha256sum -c
