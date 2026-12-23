; Pico del PARSER 1.1: 32 niveles de lista anidada = contador 64 (el tope).
;   Cada nivel de parentesis cuesta 2 unidades, estas en cualquier posicion.
; Si el C64 lo carga y da 32, el tope 64 aguanta en la maquina real con
; el parser llamado desde load.c. Si se cuelga o salta basura, 64 es
; demasiado y hay que bajarlo (PROFUNDIDAD_MAXIMA en parser.h).
; PDEEP33.LSP (33 niveles) debe dar 'Expression too deeply nested'.
(+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 (+ 1 1))))))))))))))))))))))))))))))))
