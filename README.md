# MyLISP65

A LISP-1 interpreter for the **Commodore MEGA65**.

MyLISP65 is a port of [MyLISP](https://github.com/dfernande132/MyLISP), which was written in
Pascal for the Sinclair QL and later ported to C for the ZX Spectrum Next. This is that C code
brought to the MEGA65 — **the same language**, not a variant.

It is built as an engine for computer algebra: it favours mathematical exactness over
convenience, strict lexical scope, and type safety over silent coercion.

**The CAS written for MyLISP runs on MyLISP65 without changes.** `examples/` includes CAS 2.0,
exactly as published in [MyLISP-CAS](https://github.com/dfernande132/MyLISP-CAS).

![MyLISP65 running on a MEGA65](screenshots/v1_8.png)

---

## Quick start

Mount `dist/MYLISP65.D81` in drive 8 and:

```
LOAD"MYLISP65",8
RUN
```

At the `>` prompt, load any example with the interpreter's own `LOAD` — not BASIC's. The `.LSP`
extension may be left out: `(LOAD "cas")` opens `CAS.LSP`.

```lisp
(LOAD "SORT.LSP")
(LOAD "CAS.LSP")
(LOAD "PCAS.LSP")     ; needs CAS.LSP loaded first
```

`(DIR)` lists what is on the disk. `(SAVE "WORK")` stores every definition in `WORK.MLS` and
`(RESTORE "WORK")` brings it back.

Every expression in the file is evaluated and its result printed. `HELP` shows the built-in
reference, `(STATUS)` reports heap, symbol and string usage, and `BYE` exits. `HELP` and `BYE`
are typed without parentheses — they are commands, not LISP forms.

A session, from a definition typed across three lines to the memory report:

![Defining and calling a recursive factorial, then (STATUS)](screenshots/fact.png)

Note the `..` continuation prompt: an expression can span as many lines as it needs, and is
only parsed once the parentheses balance.

`HELP` prints the reference from `HELP.INI`, a page at a time:

![The HELP command](screenshots/help.png)

---

## MyEDIT, the editor

The disk also carries **MyEDIT 1.1**, a text editor for LISP programs. It is a separate program:
it takes no memory from the interpreter. It checks a program with the interpreter's own reading
code, and `←` `R` saves and runs MyLISP65.

```
RUN"MYEDIT"
```

`MYEDIT-ES` is the same editor with Spanish messages. To come back from MyLISP65, type `BYE` and
then `RUN"MYEDIT"`. Keys and commands are in the [MyEDIT manual](MyEDIT/docs/MANUAL.md).

![MyEDIT with DEMO.LSP loaded](screenshots/myedit.png)

---

## What's in this repository

```
dist/           MYLISP65.PRG, MYLISP65.D81 (interpreter, data files, every example and the
                editor: MYEDIT, MYEDIT-ES and DEMO.LSP), BANNER.INI and HELP.INI
MyEDIT/         the editor: programs (dist/), sources, manuals and DEMO.LSP
src/            C sources, Makefile and linker script
tests/          test programs and test harnesses
tools/          D81 image helper
examples/       the example programs, as plain .LSP text
docs/           technical reference
screenshots/    screenshots used in this page
```

The `.LSP` files in `examples/` have the same content as the ones inside the disk image; the
disk copies use CR line endings.

## Building from source

You need the [Calypsi](https://www.calypsi.cc/) C compiler for the 65xx family and `make`.

```
cd src
make mylisp65.prg CALYPSI=<path to your Calypsi installation>
```

`IDIOMA=es` builds the Spanish messages. `make` with no target also builds the test harnesses.

---

### If you use MYLISP65.PRG on your own disk

Since 1.1 the logo and the help text live **on the disk**, not inside the binary. Copy
`dist/BANNER.INI` and `dist/HELP.INI` next to `MYLISP65.PRG` and everything works as on the supplied
image. Without them the interpreter still runs normally — it just prints its name as plain
text instead of the logo, and `HELP` reports the missing file.

Both are ordinary text and you are meant to edit them. Two rules: keep the line endings as
they are (**CR**, the Commodore convention — a Windows editor that saves CRLF will double
every line), and keep the marker in column 0. A line starting with `#` is block art, where
each `#` becomes a solid cell and `~` switches to the accent colour; `*` makes the whole line
a section heading; `=` makes it a title. The marker itself is never printed.

---

## Included examples

| file | what it does |
|---|---|
| `CAS.LSP` | CAS 2.0, a computer algebra system written in LISP — the reason the interpreter exists ([its own repository](https://github.com/dfernande132/MyLISP-CAS)) |
| `PCAS.LSP` | exercises the CAS chapter by chapter. Load `CAS.LSP` first |
| `CASREG.LSP` | CAS regression checks. Load `CAS.LSP` first |
| `CASAUTO.LSP` | random self-test of the CAS (`RANDOM`/`SEED`). Load `CAS.LSP` first |
| `CASIN.LSP` | interactive infix input (`READ`): type `(CAS)`. Load `CAS.LSP` first |
| `DERIVA.LSP` | symbolic differentiation |
| `SORT.LSP` | selection sort over lists |
| `ORDEN.LSP` | higher-order functions: MAP, FILTER, folds |
| `BASIC.LSP` | a tour of the basic primitives |
| `TICTACTOE.LSP` | interactive tic-tac-toe; the machine plays a real strategy |

---

## How it works

The program lives in a 39K window (`$2001-$BBFF`), a 1K table for global lookups at `$BC00`, its C stack in the 4K at `$C000` (with the
interface ROM banked out, and banked back in only around disk calls), and everything else in the
8 MB of **Attic RAM**, reached through Calypsi's 32-bit `__huge` pointers.

- **A 32,768-cell heap in Attic RAM.** The whole interpreter state — heap, symbol table,
  string table, task stack, GC stacks — takes 0.52 MB of the 8 MB, and not one byte of the
  program window.
- **An iterative evaluator.** A LISP program's recursion depth lives in an explicit task
  stack in Attic RAM, not on the 6502 hardware stack — which is 256 bytes and runs out at 84
  frames. Deep recursion is limited by the heap, not by the CPU.
- **Mark-sweep garbage collection** with iterative marking, running silently between
  expressions and, when cells or strings run short, in the middle of an evaluation.
- **Exact rational arithmetic.** `(/ 1 3)` is `1/3`, not `0`. Results are always reduced, and
  collapse back to an integer when the denominator is 1. Arithmetic overflow is detected and
  reported rather than wrapping silently.
- **Files are read and written on a D81 through the KERNAL**: `LOAD`, `DIR`, `SAVE` and
  `RESTORE` work from the interpreter itself.

- **The start-up screen reports the CPU speed**, read from the hardware rather than assumed.
  On a stock MEGA65 it says 40.5 MHz: the KERNAL enables fast mode before any user code runs.

Limits: 32,768 cells, 512 symbols of 15 significant characters, 255 strings of 63, and 500
characters per expression. Nested `EVAL` is limited to 6 levels and nested parentheses to 32 —
both protect the processor's stacks, and both report an error instead of failing. `docs/` has the details.

Built with the [Calypsi](https://www.calypsi.cc/) C compiler (`cc6502` / `ln6502`) for the
45GS02 — not cc65.

---

## Documentation

[`docs/TECHNICAL_REFERENCE.md`](docs/TECHNICAL_REFERENCE.md) — the full technical reference:
memory model, data types, the numeric system, special forms, the garbage collector, `LOAD`,
depth limits and diagnostics, and a complete primitive reference.

Everything in it was checked against the source or measured by running it — including the
parts that turned out to contradict the older documentation.

---

## Changelog

**v1.8** — an editor on the disk, and a faster interpreter.

- **MyEDIT 1.1**, a text editor for LISP programs, is on the disk and its sources are in `MyEDIT/`.
- The garbage collector now also runs during an evaluation. Long loops and programs that build a
  lot of temporary data no longer stop with `ERR: heap full`.
- Faster: global names are found through a table instead of a search, argument lists are no longer
  copied, and `CLEAN` skips string compaction when there are no strings. Measured on a MEGA65 when
  the changes were made: a benchmark ran in 19% less time and the CAS regression in 42% less.
- `(LOAD "cas")` opens `CAS.LSP`, or `CAS` if there is no `CAS.LSP`.
- `LOAD` prints `Expected )` when a file ends inside an unclosed expression (a missing parenthesis
  or quote). Before, the rest of the file was skipped without any notice.
- Floats are printed rounded to 4 decimals (before, they were cut off), and in exponential notation
  from `1e7` upwards and below `1e-4`. The reader accepts that form: `1.0E10`, `2.5E-6`.
- Fixed: large floats printed a wrong number; `(* 100000.0 100000.0)` is now `1.0000E10`.
- A number too large to read gives `LEX ERR: overflow` (the word was in Spanish).
- The program window is 1 KB smaller, to make room for the table of global names. The language
  is otherwise unchanged, and so is the saved-image format.

**v1.5.2** — bug fix and a smaller interpreter. Upgrade recommended if you use `SAVE` or `DIR`.

- Fixed: `SAVE` inside a loaded file stopped the `LOAD` without any message and left the screen
  unreadable. This affected 1.5 and 1.5.1.
- Fixed: a `;` comment on any line but the last of a multi-line expression swallowed the rest of the
  expression.
- The interpreter is 2,205 bytes smaller (35,192 against 37,397), leaving more room in the program
  window. The language and the saved-image format are unchanged.

**v1.5.1** — bug fixes. Upgrade recommended: 1.1 and 1.5 could silently corrupt strings.

- Fixed: the garbage collector could overwrite one string with another.
- Running out of memory (cells, symbols, strings or recursion depth) no longer ends or freezes the
  session: it prints an error and returns to the prompt.
- Redefining a global no longer consumes memory.
- Malformed `DEFINE`, `DEFUN`, `COND` and `LET`, and fractions with a zero denominator, are now
  reported as errors.
- An error inside a loaded file no longer aborts the expression that called `LOAD`.
- Shift+Space is read as a space.

**v1.5** — the common MyLISP 1.5 language.

- `(CAR NIL)` and `(CDR NIL)` return `NIL`.
- `RANDOM` and `SEED`: a reproducible xorshift32 sequence, the same on every MyLISP 1.5.
- `READ` and `READ-LINE`: keyboard input from inside a program.
- `DIR`, `SAVE` and `RESTORE`: list the disk, and save and recover the whole Lisp state.
- Lists of any length can be read; nesting goes up to 32 levels (was 27).
- CAS 2.0 and its test and input programs are on the disk.
- About 4 KB freed inside the program window by moving the C stack to `$C000`.

The seven new names are now primitives: a program that defines `RANDOM`, `SEED`, `READ`,
`READ-LINE`, `SAVE`, `RESTORE` or `DIR` as its own function will no longer reach it.

**v1.1** — appearance and stability.

- A new colour scheme, shared in spirit with the QL and ZX Spectrum Next versions of MyLISP:
  the sixteen stock MEGA65 inks mapped to the roles of the original palette, every one of them
  measured for contrast against the background actually used.
- `HELP`, a new command. The help text and the start-up logo now live on the disk as editable
  text files, so they cost nothing in the interpreter's 32K code window and you can change
  them without recompiling.
- The start-up screen reports the CPU speed, read from the hardware.
- **Fixed a crash present in 1.0.** Seven or more levels of nested `EVAL` overflowed the C
  stack, which on this memory map sits directly above the program's own code: the overflow
  rewrote the running program and dropped the machine into the monitor, with no error message.
  The nesting limit is now set from a measurement (each level costs 713 bytes of a 4 KB stack)
  and the interpreter reports the error instead. Nothing a normal program does came close —
  the deepest real use measured is 3 levels — but it was reachable by hand.

**v1.0** — first release for the MEGA65. Complete interpreter: iterative evaluator, GC, exact
rational arithmetic, and `LOAD` from disk. Passes a 90-test regression battery that runs on
the machine itself.

---

## Development note

MyLISP is my own work — originally in Pascal for the Sinclair QL, then ported by me to C for
the ZX Spectrum Next. For this MEGA65 port I worked with Claude (Anthropic) on the memory
architecture — fitting the interpreter into a 32K code window while the whole interpreter state
lives in 8 MB of Attic RAM — and above all on generating test cases, including the 90-check
regression battery that runs on the machine itself. That made the port substantially shorter.

To be specific about what that means: **`docs/TECHNICAL_REFERENCE.md` was written by Claude** —
not from my earlier reference, but from the source code and from measurements taken on the
machine. That was a deliberate choice, and it is the one that revealed that my older reference
described a rational arithmetic the code had never implemented. I reviewed and validated it.

The LISP implementation itself — the language, its semantics and its design — is mine, carried
over from the QL and the Next.

---

## Related

- [MyLISP](https://github.com/dfernande132/MyLISP) — the original, for the Sinclair QL.
- [MyLISP-CAS](https://github.com/dfernande132/MyLISP-CAS) — the computer algebra system,
  which runs unchanged on both.

---

## Licence

[MIT](LICENSE). You may use, copy, modify and distribute the interpreter and its source,
privately or commercially, provided the copyright notice and licence text are kept. **Programs
you write in MyLISP65 are entirely yours** — the licence claims nothing over them.

The binary is compiled with the Calypsi C compiler and links against its runtime library,
which remains subject to its own licence terms.

Bug reports and comments are welcome.
