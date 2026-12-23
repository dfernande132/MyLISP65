; F4 y F4b: formas mal construidas. Esperado, en orden:
; malformed form, 777, NIL, expected symbol x2, malformed form,
; expected symbol, malformed form, 1, expected symbol x3, 3
(COND 100000)
(PRINT 777)
(COND ())
(DEFINE 100000 1)
(DEFUN 100000 (X) X)
(LET (5) 1)
(LET ((5 1)) 1)
(LET 5 1)
(LET ((A 1)) A)
(DEFINE 5 1)
(DEFINE (G) 1)
(DEFINE (F X) X)
(DEFINE Z 3)
(PRINT Z)
