; PEOR CASO COMBINADO: el parser trabaja a 25 niveles mientras el
; evaluador ya esta reentrado 5 veces. No se puede provocar tecleando:
; hace falta que un LOAD salga de dentro de una cadena de EVAL.
;
; Por que 25 y no 38: la reentrada de EVAL mete sus propios marcos POR
; DEBAJO de los del parser, asi que el techo de 40 niveles medido en la
; 3.10 es para el parser SOLO. Aqui se baja a 25 a proposito -- el
; objetivo es medir, no colgar la maquina.
(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(LOAD "PDEEP2.LSP"))))))
