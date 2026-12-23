#!/bin/sh
# Dibuja la pantalla de arranque en el PC, sin Xemu.
# Uso:  sh host_banner/ver.sh        (desde port65/)
set -e
D=$(dirname "$0")
T=$(mktemp -d)
# Las dos escrituras a $D020/$D021 son registros del VIC-IV: en el PC son
# un segfault, asi que se quitan de la COPIA que se compila aqui.
sed 's|\*(volatile uint8_t \*)0xD02[01]UL = .*;||' inicio.c > "$T/host_inicio.c"
cp inicio.h colors.h messages.h petscii_display.c petscii_display.h messages_en.c "$T/"
cp "$D/host.c" "$D/rejilla.py" "$T/"
cd "$T"
gcc -std=c99 -o bt host.c host_inicio.c petscii_display.c messages_en.c \
    '-Dputchar(c)=mp(c)' '-Dputc(c,f)=mp(c)' -include stdio.h
python3 rejilla.py
cd - >/dev/null
rm -rf "$T"
