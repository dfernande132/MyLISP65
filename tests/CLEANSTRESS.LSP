; =====================================================================
; MyLISP65 - Etapa 8: (CLEAN) en medio de una evaluacion
; =====================================================================
; Cada expresion deja (CLEAN) en un punto distinto de una evaluacion en
; curso y comprueba que el resultado sigue siendo el correcto. Antes de
; que la pila de tareas fuese raiz del GC (decisiones 8.2) fallaban LAS
; SEIS, todas con el mismo sintoma: ERR: simbolo no ligado.
;
; ESPERADO, en este orden:   (1 2 3)   30   BIEN   42   60   105
; Cualquier "simbolo no ligado" aqui es el fallo, no un error del test.
; =====================================================================

; BASURA genera celdas para forzar que lo que el GC libere se REUTILICE
; -- sin reutilizacion el fallo no se ve aunque este.
(DEFUN BASURA (N) (IF (= N 0) NIL (PROGN (LIST 1 2 3 4 5) (BASURA (- N 1)))))
(DEFUN ENSUCIA () (PROGN (CLEAN) (BASURA 200) T))

; 1) argumentos ya evaluados esperando en la pila de tareas
(LIST (PROGN (ENSUCIA) 1) (PROGN (ENSUCIA) 2) (PROGN (ENSUCIA) 3))

; 2) frame de LET a medio construir
(LET ((A 10) (B 20)) (PROGN (ENSUCIA) (+ A B)))

; 3) clausulas de COND pendientes
(COND ((PROGN (ENSUCIA) NIL) 'MAL) ((PROGN (ENSUCIA) T) 'BIEN) (T 'PEOR))

; 4) bajo EVAL anidado: los locales de AplicarBuiltin estan vivos
(EVAL '(PROGN (ENSUCIA) (+ 40 2)))

; 5) 60 entornos de llamada apilados
(DEFUN PROF (N) (IF (= N 0) (PROGN (ENSUCIA) 0) (+ 1 (PROF (- N 1)))))
(PROF 60)

; 6) clausura construida en tiempo de ejecucion
(DEFUN SUMADOR (N) (LAMBDA (X) (+ X N)))
(LET ((F (SUMADOR 5))) (PROGN (ENSUCIA) (F 100)))
