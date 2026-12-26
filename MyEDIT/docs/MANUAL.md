# MyEDIT 1.1 for the Commodore 64, the Commodore 128 and the MEGA65 — manual

MyEDIT is a text editor for LISP programs. It is the companion of **MyLISP64**, **MyLISP128** and **MyLISP65**: you write and check a program here, then load it in the interpreter with `LOAD`. It is a separate program, so it does not take any memory from the interpreter.

You need one of these computers and a disk drive as unit 8. On the C64 the editor does not need a REU (MyLISP64 does). On the C128 it runs in C128 mode and needs no expansion. On the MEGA65 it runs in MEGA65 mode, not in C64 mode.

Each computer has its own program file. All of them are called `MYEDIT` on their own disk. This manual is for the three; what changes on the C128 or the MEGA65 is marked.

[Manual en español](MANUAL.es.md)

## Start

```
LOAD"MYEDIT",8
RUN
```

`MYEDIT-ES` is the same program with Spanish messages.

**C128:** `RUN"MYEDIT"` does both steps. The editor stays on the screen that is active when you start it. With 40 columns it looks like the C64 version. With 80 columns each row shows 80 characters, and the computer runs at 2 MHz, so almost everything is faster.

**MEGA65:** `RUN"MYEDIT"` also does both steps. The usual screen has 80 columns and 25 rows, and you do not have to set anything. If you prefer to see more lines, press ESC and then 5 in BASIC before you start the editor: it will use 80 columns and 50 rows.

The top line shows the file name, a `*` if there are unsaved changes, and the line and column of the cursor. The bottom line shows the version of the editor and the main keys, or a message. **F1** shows all the keys.

## Keys

| Key | Action |
|---|---|
| Cursor keys | move |
| HOME / SHIFT+HOME | start / end of the line |
| F2 / F4 | page up / page down |
| DEL / SHIFT+DEL | delete to the left / to the right |
| RETURN | new line, indented to match the open parenthesis |
| SHIFT+RETURN | new line without indentation |
| F1 | help |
| F3 / F5 | load / save |
| F7 / F8 | check the whole program / next problem |

**C128 and MEGA65:** HELP is the same as F1. The function keys get their BASIC texts back when you quit. On the C128, the grey cursor keys and the numeric keypad also work. On the MEGA65, F9 to F14 and TAB do nothing.

## Commands

Press `←` (the key at the top left of the keyboard), release it, then press a letter. Press `←` again to cancel. **C128 and MEGA65:** ESC does the same as `←`.

| Letter | Action | Letter | Action |
|---|---|---|---|
| T / B | top / bottom of the text | L | load |
| H / E | start / end of the line | S | save |
| U / D | page up / down | A | save with another name |
| G | go to a line number | C | check everything (same as F7) |
| K | cut the line | X | check the expression at the cursor |
| Y | copy the line | R | save and run MyLISP |
| P | paste | N | new text |
| M | go to the matching parenthesis | Q | quit to BASIC |
| F | find | | |

- Cutting or copying several lines one after another collects them all, and P pastes them together.
- F ignores upper and lower case. An empty search repeats the last one.
- To indent with RETURN, the editor only looks at the parentheses that are open before the cursor.

## Files

- Names go to upper case. `.LSP` is added if the name has no dot. The maximum is 16 characters, extension included.
- F3 and then RETURN, without a name, lists the `.LSP` files on the disk.
- F5 saves with the same name without asking. `←` `A` asks before it replaces another file.
- Before saving, MyEDIT checks that the whole text fits on the disk. The old file stays there until the new one is complete, so replacing a file needs that much free space.
- If the drive reports an error, its message is shown as it is, for example `26, WRITE PROTECT ON,18,00`. Your text stays in memory.
- **With a 1581, wait until the drive light goes off before you remove the disk or switch off.**

The text can have up to 26 624 characters on the C64, 61 184 on the C128 and 65 024 on the MEGA65.

## The checker

F7 reads the program the way `LOAD` does, with the interpreter's own reading code. It stops at the first problem and puts the cursor on it. F8 goes to the next one. If you have moved the cursor or changed the text, F8 starts at the expression where the cursor is, so you do not have to check everything again after each correction. Any key stops the check.

| Message | Meaning |
|---|---|
| `Missing ), before line 8` | The expression at the cursor is never closed. Line 8 begins with `(`, so the missing parenthesis is probably before it |
| `Quote " not closed on this line` | A string must start and end on the same line |
| `Extra text )` | Something is left over after the expression |
| `LEX ERR: _` | MyLISP does not accept that character or number. `overflow`: the number is too large, for example `1.0E99` |
| `Over 500 characters` | The expression is too long for MyLISP |
| `Line over 499 characters` | The line is too long for MyLISP |
| `Nested too deeply` | Too many levels |
| `Warning: …` | `LOAD` accepts it, but cuts a string to 63 characters or a name to 15, or reads a lone `'` as `NIL` |

It checks how the program is written, not what it does: a wrong function name or a wrong number of arguments is only found when the program runs. You can save a program that has problems.

If a `)` or a quote is missing, `LOAD` also skips the expressions that follow, up to about 500 characters. Then it says `ERR: expression too long` and goes on, or `Expected )` if the file ends first. It does not say where the problem is. F7 puts the cursor on that expression.

## To MyLISP and back

`←` `R` saves if needed, leaves the editor, and loads and runs `MYLISP64` (`MYLISP128` on the C128, `MYLISP65` on the MEGA65) from the same disk. In MyLISP, load your program (the `.LSP` can be left out):

```lisp
(LOAD "DEMO.LSP")
```

To come back on the C64:

```
BYE
LOAD"MYEDIT",8
RUN
```

To come back on the C128 or the MEGA65:

```
BYE
RUN"MYEDIT"
```

The interpreter starts empty each time, so load your program again.

## Limits of this version

- Only unit 8.
- No undo. Before a large change, save.
- Lines longer than the screen scroll sideways; they do not wrap.
- C64: tested on a C64 Ultimate, and in the VICE emulator with 1541 and 1581 drives.
- C128: tested on a MEGA65 with the C128 core, and in the VICE emulator with 1541, 1571 and 1581 drives.
- MEGA65: tested on a MEGA65, and in the Xemu emulator with D81 disk images.

MIT licence. Copyright (c) 2026 Jose Daniel Fernandez Santos.
