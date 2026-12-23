; ============================================================
; Banco de regresion MyLISP 1.5 -- parte SIN teclado
; Cargar con: (LOAD "REGRESS15.LSP")
; Solo muestra tests que FALLAN y termina con un veredicto:
;   REGRESION15-OK            todo bien
;   REGRESION15 CON FALLOS: n
;
; Mismo estilo que REGRESS.LSP, pero para lo que trae la 1.5 y para
; las reglas del contrato de compatibilidad entre ports (nombres de
; 8 caracteres unicos, cadenas de 36, anidamiento moderado...).
; Es comun a WIN, web, C64 y Next: usa solo builtins que ya usa
; REGRESS.LSP mas los nuevos de la 1.5. NO depende de STATUS,
; del prompt ni de cuantos simbolos haya.
;
; La parte que lee del teclado (READ, READ-LINE) esta en
; REGRESS15IN.LSP, que necesita que se le escriban lineas.
; Los nombres de abajo tienen 8 caracteres o menos y son distintos
; en esos 8 primeros (el SYMLEN de Next).
; ============================================================

(DEFINE FALLOS15 0)

(DEFUN CHECK15 (NOM RES ESP)
  (IF (EQUAL RES ESP) T
    (PROGN (PRINT NOM) (PRINT RES) (DEFINE FALLOS15 (+ FALLOS15 1)) NIL)))

; --- CAR / CDR de NIL dan NIL (antes eran error) ---
(CHECK15 'car-nil (CAR NIL) NIL)
(CHECK15 'cdr-nil (CDR NIL) NIL)
(CHECK15 'car-fin (CAR (CDR '(1))) NIL)
(CHECK15 'cdr-fin (CDR (CDR '(1))) NIL)
(CHECK15 'car-cdr-n (CAR (CDR (CDR NIL))) NIL)
(CHECK15 'car-sigue (CAR '(1 2)) 1)
(CHECK15 'cdr-sigue (CDR '(1 2)) '(2))

; --- SEED / RANDOM ---
; Vector comun a todos los ports: con semilla 1, tres RANDOM 100
; dan 69, 89 y 61 (xorshift32, resultado x % n).
(SEED 1)
(DEFINE R1 (RANDOM 100))
(DEFINE R2 (RANDOM 100))
(DEFINE R3 (RANDOM 100))
(CHECK15 'vector-1 R1 69)
(CHECK15 'vector-2 R2 89)
(CHECK15 'vector-3 R3 61)

; La misma semilla repite la secuencia.
(SEED 7)
(DEFINE A1 (RANDOM 1000))
(DEFINE A2 (RANDOM 1000))
(SEED 7)
(DEFINE B1 (RANDOM 1000))
(DEFINE B2 (RANDOM 1000))
(CHECK15 'repite-1 B1 A1)
(CHECK15 'repite-2 B2 A2)

; SEED 0 se trata como SEED 1.
(SEED 0)
(CHECK15 'seed-cero (RANDOM 100) 69)

; RANDOM 1 solo puede dar 0.
(CHECK15 'random-1 (RANDOM 1) 0)

; Siempre en [0, n-1]: 60 tiradas (recursion de cola).
(DEFUN RANGO (N OK)
  (IF (= N 0) OK
    (LET ((V (RANDOM 10)))
      (RANGO (- N 1) (AND OK (>= V 0) (< V 10))))))
(SEED 3)
(CHECK15 'rango-10 (RANGO 60 T) T)

; El mayor n permitido.
(CHECK15 'random-max (< (RANDOM 2147483647) 2147483647) T)

; --- Reglas de portabilidad del contrato ---
; Nombres que difieren en el caracter 8 (en Next solo cuentan 8).
(DEFINE ABCDEFG1 10)
(DEFINE ABCDEFG2 20)
(CHECK15 'sim-8 (+ ABCDEFG1 ABCDEFG2) 30)

; Cadena de 36 caracteres (el maximo de Next).
(DEFINE S36 "123456789012345678901234567890123456")
(CHECK15 'str-36 S36 "123456789012345678901234567890123456")

; Lista literal larga (40 elementos): ya no cuenta como profundidad.
(DEFUN LONG (L N)
  (IF (NULL L) N (LONG (CDR L) (+ N 1))))
(CHECK15 'lista-40
  (LONG '(1 2 3 4 5 6 7 8 9 10
          11 12 13 14 15 16 17 18 19 20
          21 22 23 24 25 26 27 28 29 30
          31 32 33 34 35 36 37 38 39 40) 0)
  40)

; Anidamiento de 15 niveles de parentesis.
(DEFUN BAJAR (L N)
  (IF (= N 0) L (BAJAR (CAR L) (- N 1))))
(CHECK15 'anid-15 (BAJAR '(((((((((((((((X))))))))))))))) 15) 'X)

; EVAL anidado 4 veces (Next admite 5; se deja un margen).
(CHECK15 'eval-4 (EVAL '(EVAL '(EVAL '(EVAL '(+ 1 2))))) 3)

; --- Fin ---
(IF (= FALLOS15 0)
    (PROGN (PRINT "REGRESION15-OK") (PRINT 'REGRESION15-OK))
    (PROGN (DISPLAY "REGRESION15 CON FALLOS: ") (PRINT FALLOS15)))
