# =========================================================================
# MyLISP65 - port de MyLISP (Sinclair QL / ZX Spectrum Next) al MEGA65
# =========================================================================
# Etapa 0: esqueleto -- pantalla, teclado, salida limpia. Un solo binario.
# Segun avancen las etapas se añaden objetos y arneses de prueba aislados,
# con el mismo criterio que Math65: cada arnes es un .prg independiente que
# NO toca el REPL (hito2/Makefile de Math65, y decisiones.md 3.14 de ese
# proyecto).
#
# Estructura de carpeta PLANA (decision de Dani, 4 sep 2026), igual que
# hito0/hito1/hito2 de Math65: fuentes, Makefile, .scm y .prg conviven
# aqui. Para congelar una etapa se copia la carpeta entera, no se crean
# subdirectorios src/build.
# =========================================================================

CALYPSI    ?= E:/MegaMath/calypsi-6502
# Modelo de memoria propio, no el mega65-plain.scm de fabrica: ventana
# "program" ampliada a 0xbfff. Ver mega65-mylisp65.scm para las tres
# diferencias y por que el cstack NO copia el valor de Math65.
LINKSCRIPT ?= mega65-mylisp65.scm
# El interprete lleva el cstack en $C000; los arneses, no.
LINKSCRIPT_REPL ?= mega65-mylisp65-repl.scm
AS = as6502

CC     = cc6502
LN     = ln6502
TARGET = mega65

# Idioma de los mensajes de pantalla. Seleccion en tiempo de COMPILACION,
# no de ejecucion -- mismo patron que MyLISP_Next (su tasks.json pasaba
# solo messages_en.c al compilador) y que Math65.
#
# SE LLAMA IDIOMA, NO "LANG", Y ESO NO ES CUESTION DE GUSTO (6 sep 2026).
# LANG es una variable de entorno ESTANDAR de POSIX: en cualquier shell
# de Linux/macOS vale algo como "es_ES.UTF-8" o "C.UTF-8", y make importa
# el entorno, asi que el "?=" NO se aplica -- el valor de fuera gana. El
# build intenta entonces compilar "messages_C.UTF-8.c" y muere con "No
# rule to make target". En Windows LANG no suele estar definida y por eso
# nunca dio la cara aqui; se reprodujo al construir el proyecto desde un
# shell de Linux. Math65 tiene el mismo LANG ?= en (su Makefile, linea
# 41) y la misma trampa latente.
IDIOMA ?= en
MESSAGES_SRC = messages_$(IDIOMA).c
MESSAGES_OBJ = messages_$(IDIOMA).o

# Arneses y sondas viven en ../tests. vpath los localiza; -I . les da las
# cabeceras del interprete. Las reglas del binario principal no cambian.
vpath %.c ../tests
vpath %.h ../tests
TESTFLAGS = -I .

# Etapa 4: mylisp65.prg deja de ser el esqueleto y pasa a ser el
# interprete de verdad -- enlaza el motor completo. Mismo conjunto que
# EVAL_TEST_OBJS pero con main.o (el REPL) en vez de eval_test.o, mas
# entrada_multilinea.o, inicio.o y commands.o, que el arnes no necesita.
REPL_OBJS = inicio.o input.o commands.o help.o $(MESSAGES_OBJ) numprint.o petscii_display.o consola.o errores.o \
            heap_ops.o lexer.o parser.o printer.o pila_tareas.o eval.o racional.o eval_iterativo.o gc.o \
            entrada_multilinea.o fileio.o load.o main.o io.o rom_c000.o arranque_c000.o

# Arnes aislado del heap (Etapa 1). NO comparte nada con mylisp65.prg:
# ni main.o, ni inicio.o, ni los mensajes. Mismo criterio de arneses
# independientes que Math65 (decisiones.md 3.14 de ese proyecto) -- una
# prueba que necesita tocar el REPL para funcionar no esta probando el
# heap. Usa input.o solo para la pausa entre bloques.
HEAP_TEST_OBJS = heap_ops.o numprint.o petscii_display.o consola.o input.o heap_test_ops.o heap_test.o

# Arnes del lexer/parser/printer (Etapa 2). Necesita el heap (el parser
# construye el AST sobre celdas) y los mensajes (el parser imprime sus
# errores), pero sigue sin tocar mylisp65.prg.
PARSER_TEST_OBJS = heap_ops.o lexer.o parser.o racional.o printer.o numprint.o petscii_display.o consola.o input.o errores.o \
                   $(MESSAGES_OBJ) parser_test_ops.o parser_test.o

# Arnes del evaluador iterativo (Etapa 3a). Desde la Etapa 5 enlaza
# tambien gc.o: eval.c llama a CollectGarbage() en (CLEAN), y ya no hay
# SIN_GC que lo desactive.
# fileio.o y load.o entran aqui al cerrar la Etapa 6 aunque el arnes no
# llame nunca a LOAD: al retirar SIN_LOAD, eval_iterativo.o referencia
# DoLoad de verdad, y todo binario que lo enlace necesita resolverlo.
# Mismo descuido que Math65 registro en su decisiones.md 3.111 con
# diff.o. Y la primera correccion aqui SE QUEDO CORTA: anadir load.o no
# basta, porque load.o a su vez referencia LeerExpresionCompleta de
# entrada_multilinea.o. Mirar UNA dependencia en vez del CIERRE
# TRANSITIVO cuesta otra ronda de compilacion.
#
# Comprobacion mecanica, no a ojo (nm sobre los .o reales + cierre
# transitivo sobre cada linea de enlace del propio Makefile). Los .o de
# Calypsi son ELF y nm los lee, asi que esto se puede verificar sin
# compilar en la maquina de destino.
EVAL_TEST_OBJS = heap_ops.o lexer.o parser.o printer.o pila_tareas.o eval.o racional.o eval_iterativo.o gc.o errores.o \
                 numprint.o petscii_display.o consola.o input.o fileio.o rom_c000.o load.o entrada_multilinea.o io_stub.o $(MESSAGES_OBJ) eval_test.o

# Arnes del recolector (Etapa 5).
GC_TEST_OBJS = heap_ops.o lexer.o parser.o printer.o pila_tareas.o eval.o racional.o eval_iterativo.o gc.o \
               errores.o numprint.o petscii_display.o consola.o input.o fileio.o rom_c000.o load.o entrada_multilinea.o io_stub.o $(MESSAGES_OBJ) gc_test.o

# Sonda aislada de lectura de ficheros (Etapa 6). El conjunto de objetos
# mas pequeno de todo el proyecto: NO enlaza heap, lexer, parser ni
# evaluador -- no esta probando MyLISP, esta probando el ENTORNO (que
# dispositivo responde, si el nombre necesita ",S,R", que bytes entrega
# CHRIN y como se comporta el ultimo byte). Cuanto menos codigo haya
# alrededor, menos sitios donde pueda estar un fallo. Ver la cabecera de
# file_test.c para las cuatro incognitas que contesta.
FILE_TEST_OBJS = fileio.o rom_c000.o numprint.o petscii_display.o consola.o input.o file_test.o

all: mylisp65.prg mylisp65_heap_test.prg mylisp65_parser_test.prg mylisp65_eval_test.prg mylisp65_gc_test.prg mylisp65_file_test.prg mylisp65_kernal_probe.prg mylisp65_kernal_probe_sr.prg mylisp65_kernal_probe12.prg mylisp65_kernal_probe_noexiste.prg mylisp65_attic_test.prg mylisp65_mult_test.prg

# -------------------------------------------------------------------------
# NO SE USA --string-literals=shifted-petscii EN NINGUN FICHERO.
#
# Decision de Dani (5 sep 2026), tras el bug de la Etapa 2. El esquema
# anterior -- copiado de Math65 -- clasificaba cada fichero en "capa de
# presentacion" (CON el flag, para que sus literales se dibujen bien) o
# "mecanismo" (SIN el flag, para que sus literales sean ASCII real y se
# puedan comparar). Esa regla es correcta pero NO es suficiente: dos
# ficheros de categorias distintas pueden contener el MISMO literal, el
# enlazador fusiona las copias identicas, y sobrevive la traducida --
# contaminando al fichero que no llevaba el flag. Diagnosticado con una
# sonda de bytes, ver decisiones_mylisp65.md 3.8.
#
# La regla nueva es una sola, y no tiene casos especiales:
#
#   TODOS los literales del proyecto son ASCII real, en todos los
#   ficheros. La traduccion a pantalla ocurre UNA vez, en tiempo de
#   ejecucion, en fputs_ascii() (petscii_display.c).
#
# Consecuencias practicas:
#   - Nada de puts()/fputs() para texto: se usa fputs_ascii(s, stdout).
#     Los unicos putchar() que quedan son de caracteres que la
#     traduccion no toca (espacios, parentesis, digitos, saltos de
#     linea) y de codigos de control de tinta, que son numericos.
#   - Comparar un literal contra datos leidos del teclado o del heap
#     vuelve a ser trivialmente correcto, en cualquier fichero.
#   - La fusion de literales del enlazador deja de importar: fusionar
#     dos copias identicas y sin traducir es inofensivo.
#   - Se paga en tiempo de ejecucion (un byte traducido por caracter
#     impreso) y se ahorra en riesgo. Si sale bien aqui, se traslada a
#     Math65.
#
# mega65_set_lowercase_charset() (petscii_display.c) sigue siendo
# imprescindible: elige el banco de fuente. Es la otra mitad del
# mecanismo, y esa no cambia.
#
# -O2: activa entre otras cosas el "cross call" (fusion de secuencias
# repetidas). En Math65 el paso de -O0 a -O2 recorto un 37-40% del
# codigo propio (decisiones.md 3.47/3.48) -- no es una micro-optimizacion,
# es la diferencia entre caber y no caber.
# -------------------------------------------------------------------------
CFLAGS = --target=$(TARGET) -g -O2

# CFLAGS_ETAPA ya no existe. SIN_GC se retiro al cerrar la Etapa 5 y
# SIN_LOAD al cerrar la Etapa 6: (CLEAN), el GC automatico y (LOAD "x")
# estan todos vivos. No queda ningun interruptor de etapa -- si vuelve a
# hacer falta uno, se anade aqui y NO se reparte por las reglas.

inicio.o: inicio.c inicio.h colors.h messages.h petscii_display.h help.h
	$(CC) $(CFLAGS) inicio.c

$(MESSAGES_OBJ): $(MESSAGES_SRC) messages.h
	$(CC) $(CFLAGS) $(MESSAGES_SRC)

main.o: main.c inicio.h colors.h commands.h messages.h input.h numprint.h petscii_display.h errores.h lexer.h parser.h printer.h heap_ops.h eval.h entrada_multilinea.h help.h
	$(CC) $(CFLAGS) main.c

entrada_multilinea.o: entrada_multilinea.c entrada_multilinea.h lexer.h parser.h
	$(CC) $(CFLAGS) entrada_multilinea.c

commands.o: commands.c commands.h
	$(CC) $(CFLAGS) commands.c

input.o: input.c input.h
	$(CC) $(CFLAGS) input.c

numprint.o: numprint.c numprint.h petscii_display.h
	$(CC) $(CFLAGS) numprint.c

consola.o: consola.c consola.h
	$(CC) $(CFLAGS) consola.c

petscii_display.o: petscii_display.c petscii_display.h consola.h
	$(CC) $(CFLAGS) petscii_display.c

# Un solo sitio decide como se ve un error -- ver errores.h para las TRES
# formas distintas que convivian antes y por que se unifican.
errores.o: errores.c errores.h colors.h petscii_display.h
	$(CC) $(CFLAGS) errores.c

# --- Etapa 8: aritmetica exacta con racionales ---
# Solo depende de heap_ops.h: es aritmetica pura, sin pantalla ni mensajes,
# para poder probarla en el banco de host sin arrastrar medio interprete.
racional.o: racional.c racional.h heap_ops.h
	$(CC) $(CFLAGS) racional.c

# --- Etapa 1: heap en Attic RAM ---
heap_ops.o: heap_ops.c heap_ops.h attic.h
	$(CC) $(CFLAGS) heap_ops.c

heap_test_ops.o: heap_test_ops.c heap_test_ops.h heap_ops.h
	$(CC) $(CFLAGS) $(TESTFLAGS) --output-file=$@ $<

heap_test.o: heap_test.c heap_ops.h heap_test_ops.h numprint.h petscii_display.h input.h
	$(CC) $(CFLAGS) $(TESTFLAGS) --output-file=$@ $<

# --- Etapa 2: lexer, parser, printer ---
lexer.o: lexer.c lexer.h messages.h
	$(CC) $(CFLAGS) lexer.c

# --no-cross-call: sin ello el optimizador mete la llamada a ParseExpr en un
# fragmento aparte y cada nivel de parentesis gasta 6 B de pila hardware en
# vez de 4; con 32 niveles se colgaba (decisiones 10.6).
parser.o: parser.c parser.h lexer.h heap_ops.h messages.h colors.h petscii_display.h errores.h
	$(CC) $(CFLAGS) --no-cross-call parser.c

printer.o: printer.c printer.h heap_ops.h numprint.h petscii_display.h
	$(CC) $(CFLAGS) printer.c

parser_test_ops.o: parser_test_ops.c parser_test_ops.h lexer.h parser.h heap_ops.h
	$(CC) $(CFLAGS) $(TESTFLAGS) --output-file=$@ $<

# --- Etapa 3a: pila de tareas y evaluador iterativo ---
pila_tareas.o: pila_tareas.c pila_tareas.h heap_ops.h attic.h
	$(CC) $(CFLAGS) pila_tareas.c

eval.o: eval.c eval.h load.h gc.h heap_ops.h attic.h lexer.h parser.h printer.h messages.h colors.h errores.h pila_tareas.h eval_iterativo.h numprint.h petscii_display.h input.h entrada_multilinea.h io.h
	$(CC) $(CFLAGS) eval.c

eval_iterativo.o: eval_iterativo.c eval_iterativo.h eval.h load.h heap_ops.h pila_tareas.h messages.h colors.h petscii_display.h errores.h gc.h
	$(CC) $(CFLAGS) eval_iterativo.c

# --- Etapa 5: recolector de basura ---
gc.o: gc.c gc.h heap_ops.h attic.h eval.h
	$(CC) $(CFLAGS) gc.c

gc_test.o: gc_test.c gc.h heap_ops.h lexer.h parser.h printer.h eval.h pila_tareas.h numprint.h petscii_display.h errores.h input.h colors.h
	$(CC) $(CFLAGS) $(TESTFLAGS) --output-file=$@ $<

eval_test.o: eval_test.c heap_ops.h lexer.h parser.h printer.h eval.h eval_iterativo.h pila_tareas.h numprint.h petscii_display.h input.h colors.h
	$(CC) $(CFLAGS) $(TESTFLAGS) --output-file=$@ $<

parser_test.o: parser_test.c heap_ops.h lexer.h parser.h printer.h parser_test_ops.h numprint.h petscii_display.h input.h colors.h
	$(CC) $(CFLAGS) $(TESTFLAGS) --output-file=$@ $<

# --- Etapa 6: lectura de ficheros por KERNAL ---
# fileio.o NO lleva CFLAGS_ETAPA: SIN_LOAD apaga la LLAMADA a LOAD desde
# el evaluador, no el mecanismo de lectura. Este fichero se compila
# entero desde el primer dia, y la sonda lo enlaza sin tocar el REPL.
rom_c000.o: rom_c000.s
	$(AS) --target=$(TARGET) rom_c000.s

arranque_c000.o: arranque_c000.s
	$(AS) --target=$(TARGET) arranque_c000.s

io.o: io.c io.h fileio.h heap_ops.h eval.h gc.h parser.h colors.h messages.h errores.h petscii_display.h consola.h
	$(CC) $(CFLAGS) io.c

io_stub.o: io_stub.c io.h eval.h heap_ops.h
	$(CC) $(CFLAGS) $(TESTFLAGS) --output-file=$@ $<

fileio.o: fileio.c fileio.h
	$(CC) $(CFLAGS) fileio.c

# --- 1.1: banner y ayuda desde el disco ---
# help.o es el unico objeto nuevo de la 1.1. Lo enlazan mylisp65.prg y
# nada mas: ninguno de los arneses de prueba lo necesita, porque ninguno
# dibuja el banner ni muestra la ayuda. inicio.o SI lo referencia ahora
# (volcar_fichero), asi que cualquier binario que enlace inicio.o debe
# enlazar tambien help.o y fileio.o -- es el cierre transitivo que ya
# costo una ronda en la Etapa 6.
help.o: help.c help.h fileio.h colors.h petscii_display.h messages.h
	$(CC) $(CFLAGS) help.c

load.o: load.c load.h attic.h fileio.h lexer.h parser.h printer.h numprint.h petscii_display.h heap_ops.h eval.h entrada_multilinea.h messages.h colors.h errores.h gc.h
	$(CC) $(CFLAGS) load.c

file_test.o: file_test.c fileio.h numprint.h petscii_display.h input.h
	$(CC) $(CFLAGS) $(TESTFLAGS) --output-file=$@ $<

# Sonda MINIMA: un solo objeto propio, sin fileio.o siquiera. Ver la
# cabecera de kernal_probe.c -- existe porque file_test.c descarrilo la
# maquina y con cinco objetos en el enlace no se puede saber donde.
# TRES variantes del mismo fuente, cambiando solo -DDISPOSITIVO y
# -DNOMBRE_FICHERO. Se compilan las tres de una vez para que Dani pueda
# probar la combinacion que haga falta sin esperar otra ronda mia: su
# tiempo de compilar-y-probar es el recurso escaso del proyecto.
#   probe    -> dev 8,  "PRUEBA.TXT"        (D81 en Drive-8, nombre pelado)
#   probe_sr -> dev 8,  "PRUEBA.TXT,S,R"    (convenio Commodore para SEQ)
#   probe12  -> dev 12, "PRUEBA.TXT"        (tarjeta SD interna -- SOSPECHOSA
#                                            de haber descarrilado file_test)
# Sonda del mapa de Attic RAM (Etapa 7). Comprueba lo que attic.h da por
# supuesto y nunca se verifico: que sizeof(StrSlot) y sizeof(SymSlot)
# coinciden con TAM_STRSLOT_ATTIC y TAM_SYMSLOT_ATTIC.
attic_test.o: attic_test.c heap_ops.h attic.h numprint.h petscii_display.h input.h
	$(CC) $(CFLAGS) $(TESTFLAGS) --output-file=$@ $<

# Sonda de que TAMANOS de ranura calcula bien cc6502 (decisiones 7.13).
mult_test.o: mult_test.c attic.h heap_ops.h numprint.h petscii_display.h input.h
	$(CC) $(CFLAGS) $(TESTFLAGS) --output-file=$@ $<

kernal_probe.o: kernal_probe.c
	$(CC) $(CFLAGS) $(TESTFLAGS) --output-file=$@ $<

kernal_probe_sr.o: kernal_probe.c
	$(CC) $(CFLAGS) -DNOMBRE_FICHERO='"PRUEBA.TXT,S,R"' $(TESTFLAGS) --output-file=kernal_probe_sr.o $<

kernal_probe12.o: kernal_probe.c
	$(CC) $(CFLAGS) -DDISPOSITIVO=12 $(TESTFLAGS) --output-file=kernal_probe12.o $<

# probe_noexiste -> dev 8, fichero que NO existe en el disco. Reproduce
# de forma AISLADA el unico camino que descarrila la maquina: la apertura
# fallida. (LOAD "noexiste.txt") lo dispara desde el REPL, y es el mismo
# camino que la primera version de file_test.c recorria dos veces con el
# dispositivo 12 -- de ahi la pantalla de basura del primer intento. Aqui
# se recorre con pausa entre paso y paso, que es lo que hace legible el
# punto exacto donde muere.
kernal_probe_noexiste.o: kernal_probe.c
	$(CC) $(CFLAGS) -DNOMBRE_FICHERO='"NOEXISTE.TXT"' $(TESTFLAGS) --output-file=kernal_probe_noexiste.o $<

# -------------------------------------------------------------------------
# El enlace SIEMPRE genera ln6502.lst con -l --cross-reference, y avisa si
# la ventana "program" cruza un umbral. Math65 tardo cinco etapas en
# automatizar esto y cruzo el 75% sin que nadie lo viera, porque medir era
# un paso manual que habia que acordarse de hacer (decisiones.md 3.70,
# "fallo de proceso confirmado"). Aqui va desde el primer enlace.
#
# Umbrales heredados de Math65, ninguno inventado: 75% = umbral de accion
# historico; 85% = puerta del mecanismo de modulos. Avisan, no hacen
# fallar el build.
#
# Dos ramas por $(OS) porque no se puede dar por hecho que haya Git
# Bash/MSYS en el PATH en Windows. La rama awk esta verificada contra un
# .lst real; la rama PowerShell viene de Math65 -- si ahi funciona, aqui
# tambien, pero conviene confirmarlo en el primer make.
# -------------------------------------------------------------------------
ifeq ($(OS),Windows_NT)
mylisp65.prg: $(REPL_OBJS)
	$(LN) --target=$(TARGET) --output-format=prg --rtattr exit=simplified -l --cross-reference -o mylisp65.prg $(LINKSCRIPT_REPL) $(REPL_OBJS)
	@powershell -NoProfile -Command "$$pc = [char]37; $$ls = Select-String -Path ln6502.lst -Pattern ('^program\s.*[0-9]+\.[0-9]+' + $$pc); if ($$ls) { $$pct = [double]([regex]::Match($$ls[0].Line, ('([0-9]+\.[0-9]+)' + $$pc)).Groups[1].Value); Write-Host ('Ventana program: ' + $$pct); if ($$pct -ge 85) { Write-Host 'AVISO: umbral de 85 (puerta del mecanismo de modulos)' } elseif ($$pct -ge 75) { Write-Host 'AVISO: umbral de 75 (umbral de accion)' } }"
else
mylisp65.prg: $(REPL_OBJS)
	$(LN) --target=$(TARGET) --output-format=prg --rtattr exit=simplified -l --cross-reference -o mylisp65.prg $(LINKSCRIPT_REPL) $(REPL_OBJS)
	@awk '/^program / && $$4 ~ /%$$/ { pct=$$4; sub("%","",pct); printf "Ventana program: %s%%\n", pct; if (pct+0 >= 85) print "AVISO: umbral de 85 (puerta del mecanismo de modulos)"; else if (pct+0 >= 75) print "AVISO: umbral de 75 (umbral de accion)"; }' ln6502.lst
endif

# El arnes usa --list-file con nombre propio para no pisar el ln6502.lst
# de mylisp65.prg (el flag -l a secas siempre escribe 'ln6502.lst', ver
# linker.rst.txt) -- interesa poder mirar el tamano de heap_ops.o por
# separado sin perder la medicion del binario principal.
mylisp65_heap_test.prg: $(HEAP_TEST_OBJS)
	$(LN) --target=$(TARGET) --output-format=prg --list-file=mylisp65_heap_test.lst --cross-reference -o mylisp65_heap_test.prg $(LINKSCRIPT) $(HEAP_TEST_OBJS)

mylisp65_parser_test.prg: $(PARSER_TEST_OBJS)
	$(LN) --target=$(TARGET) --output-format=prg --list-file=mylisp65_parser_test.lst --cross-reference -o mylisp65_parser_test.prg $(LINKSCRIPT) $(PARSER_TEST_OBJS)

mylisp65_eval_test.prg: $(EVAL_TEST_OBJS)
	$(LN) --target=$(TARGET) --output-format=prg --list-file=mylisp65_eval_test.lst --cross-reference -o mylisp65_eval_test.prg $(LINKSCRIPT) $(EVAL_TEST_OBJS)

mylisp65_gc_test.prg: $(GC_TEST_OBJS)
	$(LN) --target=$(TARGET) --output-format=prg --list-file=mylisp65_gc_test.lst --cross-reference -o mylisp65_gc_test.prg $(LINKSCRIPT) $(GC_TEST_OBJS)

mylisp65_kernal_probe.prg: kernal_probe.o
	$(LN) --target=$(TARGET) --output-format=prg --list-file=mylisp65_kernal_probe.lst --cross-reference -o mylisp65_kernal_probe.prg $(LINKSCRIPT) kernal_probe.o

mylisp65_kernal_probe_sr.prg: kernal_probe_sr.o
	$(LN) --target=$(TARGET) --output-format=prg --list-file=mylisp65_kernal_probe_sr.lst --cross-reference -o mylisp65_kernal_probe_sr.prg $(LINKSCRIPT) kernal_probe_sr.o

mylisp65_kernal_probe12.prg: kernal_probe12.o
	$(LN) --target=$(TARGET) --output-format=prg --list-file=mylisp65_kernal_probe12.lst --cross-reference -o mylisp65_kernal_probe12.prg $(LINKSCRIPT) kernal_probe12.o

mylisp65_kernal_probe_noexiste.prg: kernal_probe_noexiste.o
	$(LN) --target=$(TARGET) --output-format=prg --list-file=mylisp65_kernal_probe_noexiste.lst --cross-reference -o mylisp65_kernal_probe_noexiste.prg $(LINKSCRIPT) kernal_probe_noexiste.o

mylisp65_attic_test.prg: heap_ops.o numprint.o petscii_display.o consola.o input.o attic_test.o
	$(LN) --target=$(TARGET) --output-format=prg --list-file=mylisp65_attic_test.lst --cross-reference -o mylisp65_attic_test.prg $(LINKSCRIPT) heap_ops.o numprint.o petscii_display.o consola.o input.o attic_test.o

mylisp65_mult_test.prg: heap_ops.o numprint.o petscii_display.o consola.o input.o mult_test.o
	$(LN) --target=$(TARGET) --output-format=prg --list-file=mylisp65_mult_test.lst --cross-reference -o mylisp65_mult_test.prg $(LINKSCRIPT) heap_ops.o numprint.o petscii_display.o consola.o input.o mult_test.o

mylisp65_file_test.prg: $(FILE_TEST_OBJS)
	$(LN) --target=$(TARGET) --output-format=prg --list-file=mylisp65_file_test.lst --cross-reference -o mylisp65_file_test.prg $(LINKSCRIPT) $(FILE_TEST_OBJS)

# $(OS) la define Windows sola (Windows_NT); con eso se elige el comando
# de borrado nativo sin depender de tener rm en el PATH.
ifeq ($(OS),Windows_NT)
clean:
	-del /Q *.o mylisp65.prg mylisp65.elf mylisp65_heap_test.prg mylisp65_heap_test.elf mylisp65_parser_test.prg mylisp65_parser_test.elf mylisp65_eval_test.prg mylisp65_eval_test.elf mylisp65_gc_test.prg mylisp65_gc_test.elf mylisp65_file_test.prg mylisp65_file_test.elf mylisp65_kernal_probe.prg mylisp65_kernal_probe.elf mylisp65_kernal_probe_sr.prg mylisp65_kernal_probe_sr.elf mylisp65_kernal_probe12.prg mylisp65_kernal_probe12.elf mylisp65_kernal_probe_noexiste.prg mylisp65_kernal_probe_noexiste.elf mylisp65_attic_test.prg mylisp65_attic_test.elf mylisp65_mult_test.prg mylisp65_mult_test.elf ln6502.lst mylisp65_heap_test.lst mylisp65_parser_test.lst mylisp65_eval_test.lst mylisp65_gc_test.lst mylisp65_file_test.lst mylisp65_kernal_probe.lst mylisp65_kernal_probe_sr.lst mylisp65_kernal_probe12.lst 2>NUL
else
clean:
	rm -f *.o mylisp65.prg mylisp65.elf mylisp65_heap_test.prg mylisp65_heap_test.elf mylisp65_parser_test.prg mylisp65_parser_test.elf mylisp65_eval_test.prg mylisp65_eval_test.elf mylisp65_gc_test.prg mylisp65_gc_test.elf mylisp65_file_test.prg mylisp65_file_test.elf mylisp65_kernal_probe.prg mylisp65_kernal_probe.elf mylisp65_kernal_probe_sr.prg mylisp65_kernal_probe_sr.elf mylisp65_kernal_probe12.prg mylisp65_kernal_probe12.elf mylisp65_kernal_probe_noexiste.prg mylisp65_kernal_probe_noexiste.elf mylisp65_attic_test.prg mylisp65_attic_test.elf mylisp65_mult_test.prg mylisp65_mult_test.elf ln6502.lst mylisp65_heap_test.lst mylisp65_parser_test.lst mylisp65_eval_test.lst mylisp65_gc_test.lst mylisp65_file_test.lst mylisp65_kernal_probe.lst mylisp65_kernal_probe_sr.lst mylisp65_kernal_probe12.lst mylisp65_kernal_probe_noexiste.lst mylisp65_attic_test.lst mylisp65_mult_test.lst
endif

.PHONY: all clean
