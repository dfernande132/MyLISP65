# MyEDIT 1.1 para Commodore 64, Commodore 128 y MEGA65 — manual

MyEDIT es un editor de texto para programas en LISP. Acompaña a **MyLISP64**, **MyLISP128** y **MyLISP65**: aquí escribes y revisas el programa, y luego lo cargas en el intérprete con `LOAD`. Es un programa aparte, así que no le quita memoria al intérprete.

Hace falta uno de esos ordenadores y una unidad de disco 8. En C64 el editor no necesita REU (MyLISP64 sí). En C128 funciona en modo C128 y sin ampliaciones. En MEGA65 funciona en modo MEGA65, no en modo C64.

Cada ordenador tiene su propio fichero de programa. Todos se llaman `MYEDIT` en su disco. Este manual sirve para los tres; lo que cambia en C128 o en MEGA65 está señalado.

[English manual](MANUAL.md)

## Empezar

```
LOAD"MYEDIT-ES",8
RUN
```

`MYEDIT` es el mismo programa con los mensajes en inglés.

**C128:** `RUN"MYEDIT-ES"` hace los dos pasos. El editor se queda en la pantalla que esté activa al arrancar. En 40 columnas es como el de C64. En 80, cada fila enseña 80 caracteres y el ordenador va a 2 MHz, así que casi todo es más rápido.

**MEGA65:** `RUN"MYEDIT-ES"` también hace los dos pasos. La pantalla normal es de 80 columnas y 25 filas, y no hay que preparar nada. Si prefieres ver más líneas, pulsa ESC y luego 5 en BASIC antes de arrancar el editor: usará 80 columnas y 50 filas.

La línea de arriba enseña el nombre del fichero, un `*` si hay cambios sin guardar, y la línea y la columna del cursor. En la de abajo salen la versión del editor y las teclas principales, o un mensaje. **F1** enseña todas las teclas.

## Teclas

| Tecla | Qué hace |
|---|---|
| Cursores | moverse |
| HOME / MAYÚS+HOME | principio / final de la línea |
| F2 / F4 | página arriba / abajo |
| DEL / MAYÚS+DEL | borrar a la izquierda / a la derecha |
| RETURN | línea nueva, sangrada según el paréntesis abierto |
| MAYÚS+RETURN | línea nueva sin sangrar |
| F1 | ayuda |
| F3 / F5 | cargar / guardar |
| F7 / F8 | revisar todo el programa / problema siguiente |

**C128 y MEGA65:** HELP es lo mismo que F1. Al salir, las teclas de función recuperan sus textos de BASIC. En C128 también funcionan los cursores grises y el teclado numérico. En MEGA65, F9 a F14 y TAB no hacen nada.

## Órdenes

Pulsa `←` (la tecla de arriba a la izquierda), suéltala y pulsa una letra. Otra vez `←` cancela. **C128 y MEGA65:** ESC hace lo mismo que `←`.

| Letra | Qué hace | Letra | Qué hace |
|---|---|---|---|
| T / B | principio / final del texto | L | cargar |
| H / E | principio / final de la línea | S | guardar |
| U / D | página arriba / abajo | A | guardar con otro nombre |
| G | ir a una línea | C | revisar todo (como F7) |
| K | cortar la línea | X | revisar la expresión del cursor |
| Y | copiar la línea | R | guardar y abrir MyLISP |
| P | pegar | N | texto nuevo |
| M | ir al paréntesis pareja | Q | salir a BASIC |
| F | buscar | | |

- Si cortas o copias varias líneas seguidas se juntan todas, y P las pega de una vez.
- F no distingue mayúsculas de minúsculas. Una búsqueda vacía repite la última.
- Para sangrar con RETURN, el editor solo mira los paréntesis abiertos antes del cursor.

## Ficheros

- El nombre pasa a mayúsculas. Si no lleva punto se le añade `.LSP`. El máximo es de 16 caracteres, contando la extensión.
- F3 y después RETURN, sin nombre, enseña la lista de ficheros `.LSP` del disco.
- F5 guarda con el mismo nombre sin preguntar. `←` `A` pregunta antes de reemplazar otro fichero.
- Antes de guardar, MyEDIT comprueba que el texto entero quepa en el disco. El fichero viejo sigue ahí hasta que el nuevo está completo, así que reemplazar necesita todo ese sitio libre.
- Si la unidad da un error, su mensaje sale tal cual, por ejemplo `26, WRITE PROTECT ON,18,00`. El texto sigue en memoria.
- **Con una 1581, espera a que se apague la luz antes de sacar el disco o apagar.**

El texto puede tener hasta 26 624 caracteres en C64, 61 184 en C128 y 65 024 en MEGA65.

## El corrector

F7 lee el programa como lo hace `LOAD`, con el mismo código de lectura del intérprete. Se para en el primer problema y pone ahí el cursor. F8 va al siguiente. Si has movido el cursor o cambiado el texto, F8 empieza en la expresión del cursor: no hay que repetirlo todo después de cada arreglo. Cualquier tecla detiene la revisión.

| Mensaje | Significado |
|---|---|
| `Falta ), antes de linea 8` | La expresión del cursor no se cierra. La línea 8 empieza por `(`, así que lo más probable es que falte antes |
| `Comillas sin cerrar en esta linea` | Una cadena tiene que empezar y acabar en la misma línea |
| `Sobra texto )` | Queda algo detrás de la expresión |
| `LEX ERR: _` | MyLISP no admite ese carácter o ese número. `DESBORDAMIENTO`: el número es demasiado grande, por ejemplo `1.0E99` |
| `Mas de 500 letras` | La expresión es demasiado larga para MyLISP |
| `Linea de mas de 499 caracteres` | La línea es demasiado larga para MyLISP |
| `Demasiado anidada` | Demasiados niveles |
| `Aviso: …` | `LOAD` lo admite, pero corta la cadena a 63 caracteres o el nombre a 15, o lee como `NIL` un `'` suelto |

Revisa cómo está escrito el programa, no lo que hace: un nombre de función equivocado o un número de argumentos incorrecto solo salen al ejecutarlo. Puedes guardar un programa con problemas.

Si falta un `)` o unas comillas, `LOAD` se salta también las expresiones que siguen, hasta unos 500 caracteres. Entonces dice `ERR: expression too long` y continúa, o `Expected )` si antes se acaba el fichero. No dice dónde está el problema. F7 pone el cursor en esa expresión.

## A MyLISP y vuelta

`←` `R` guarda si hace falta, sale del editor, y carga y arranca `MYLISP64` (`MYLISP128` en C128, `MYLISP65` en MEGA65) del mismo disco. En MyLISP, carga tu programa (el `.LSP` se puede omitir):

```lisp
(LOAD "DEMO.LSP")
```

Para volver en C64:

```
BYE
LOAD"MYEDIT-ES",8
RUN
```

Para volver en C128 o en MEGA65:

```
BYE
RUN"MYEDIT-ES"
```

El intérprete arranca vacío cada vez, así que hay que volver a cargar el programa.

## Límites de esta versión

- Solo la unidad 8.
- No se puede deshacer. Antes de un cambio grande, guarda.
- Las líneas más largas que la pantalla se desplazan de lado; no se parten.
- C64: probado en un C64 Ultimate, y en el emulador VICE con unidades 1541 y 1581.
- C128: probado en un MEGA65 con el core de C128, y en el emulador VICE con unidades 1541, 1571 y 1581.
- MEGA65: probado en un MEGA65, y en el emulador Xemu con discos D81.

Licencia MIT. Copyright (c) 2026 Jose Daniel Fernandez Santos.
