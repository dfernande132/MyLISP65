; 1.5 fase 3: CAR/CDR de NIL y RANDOM/SEED. Cargar: (LOAD "F3.LSP")
; Solo imprime los fallos. READ y READ-LINE se prueban a mano.
(DEFINE FALLOS 0)

(DEFUN CHECK (NOM RES ESP)
  (IF (EQUAL RES ESP) T
    (PROGN (PRINT NOM) (PRINT RES) (DEFINE FALLOS (+ FALLOS 1)) NIL)))

(CHECK 'car-nil (CAR NIL) NIL)
(CHECK 'cdr-nil (CDR NIL) NIL)
(CHECK 'car-fin (CAR (CDR '(1))) NIL)

(SEED 1)
(CHECK 'rnd1 (RANDOM 100) 69)
(CHECK 'rnd2 (RANDOM 100) 89)
(CHECK 'rnd3 (RANDOM 100) 61)
(SEED 1)
(CHECK 'resiembra (RANDOM 100) 69)
(CHECK 'rnd-uno (RANDOM 1) 0)
(SEED 0)
(CHECK 'semilla-cero (RANDOM 100) 69)

(IF (= FALLOS 0)
    (PRINT 'F3-OK)
    (PROGN (DISPLAY "F3 CON FALLOS: ") (PRINT FALLOS)))
