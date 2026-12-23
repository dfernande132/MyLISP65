; F7 (auditoria 1.5, apartado G): el GC corrompia cadenas al compactar.
; Esperado: "PRIMERA", "SEGUNDA" y, al final, F7-OK.
(LIST 1 2 3 4 5 6 7 8 9 10 11 12)
(CLEAN)
(DEFINE X "PRIMERA")
(DEFINE Y "SEGUNDA")
(CLEAN)
X
Y
(IF (AND (EQUAL X "PRIMERA") (EQUAL Y "SEGUNDA")) (PRINT 'F7-OK) (PRINT 'F7-MAL))
