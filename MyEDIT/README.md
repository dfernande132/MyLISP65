# MyEDIT

A LISP editor that accompanies MyLISP. Version 1.1, for the Commodore 64, the Commodore 128 and the MEGA65. This copy holds the files for the computer of this repository.

- [Manual](docs/MANUAL.md) · [Manual en español](docs/MANUAL.es.md)
- `dist/`: the program in English and Spanish (`myedit64.prg`, `myedit64_es.prg`; `myedit128...` for the C128, `myedit65...` for the MEGA65), and a disk with both and an example
- `src/`: the source. `src/c64/`, `src/c128/`, `src/mega65/` and `src/cbm/` hold what depends on the computer; `src/lisp/` is a copy of the interpreter's reading code, used by the checker
- `tools/build.py`: builds it with Calypsi 6502 5.18, `python tools/build.py c64 en` (or `c128`, `mega65`, `es`)
- `tools/traer_lisp.py --comprobar <interpreter sources>`: tells if that copy still matches the interpreter

This folder is a copy. MyEDIT is developed in its own folder, so please do not edit it here.

MIT licence.
