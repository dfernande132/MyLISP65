; ============================================================
; Banco de regresion MyLISP 1.5 -- parte CON teclado
; READ y READ-LINE leen SIEMPRE del teclado, tambien dentro de LOAD.
; Para pasarla hay que escribir (o pegar) estas 10 lineas EN ESTE
; ORDEN justo despues de (LOAD "REGRESS15IN.LSP"); estan tambien
; en entrada/REGRESS15IN.txt:
;
;   (1 2 (3 4))
;   HOLA
;   "cadena"
;   ; solo un comentario
;   (A
;    B)
;   Hello, SAD about 42 things!
;   (linea vacia)
;   mucho    espacio -5 x-ray 3.5
;   a b
;
; (La linea 'solo un comentario' y la linea vacia forman parte de la
; prueba: no se pueden quitar.)
;
; Termina con "REGRESION15IN-OK" (y el simbolo R15IN-OK) o con REGRESION15IN CON FALLOS: n.
; Solo muestra los tests que fallan.
; ============================================================

(DEFINE FALLOSIN 0)

(DEFUN CHECKIN (NOM RES ESP)
  (IF (EQUAL RES ESP) T
    (PROGN (PRINT NOM) (PRINT RES) (DEFINE FALLOSIN (+ FALLOSIN 1)) NIL)))

; --- READ: devuelve la expresion sin evaluarla ---
(CHECKIN 'read-lista (READ) '(1 2 (3 4)))
(CHECKIN 'read-simbolo (READ) 'HOLA)
(CHECKIN 'read-cadena (READ) "cadena")
; Una linea de solo comentario se salta, y una expresion puede ocupar
; varias lineas:
(CHECKIN 'read-multi (READ) '(A B))

; --- READ-LINE: texto libre -> lista de palabras ---
(CHECKIN 'rl-frase (READ-LINE) '(HELLO SAD ABOUT 42 THINGS))
(CHECKIN 'rl-vacia (READ-LINE) NIL)
(CHECKIN 'rl-numeros (READ-LINE) '(MUCHO ESPACIO -5 X-RAY 3 5))
(CHECKIN 'rl-corta (READ-LINE) '(A B))

; --- Fin ---
(IF (= FALLOSIN 0)
    (PROGN (PRINT "REGRESION15IN-OK") (PRINT 'R15IN-OK))
    (PROGN (DISPLAY "REGRESION15IN CON FALLOS: ") (PRINT FALLOSIN)))
