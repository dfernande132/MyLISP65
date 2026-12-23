; F3b: agotar la memoria ya no cierra el interprete. Tras cargar, teclear:
;   (S 1000)        -> 1000
;   (S 100000)      -> ERR: heap full
;   (R)             -> ERR: recursion too deep
;   (LOAD "A-F3BL.LSP") -> 1, ERR: recursion too deep (no imprime 2)
;   (EVAL (QUOTE (R))) -> ERR: recursion too deep
;   (PRINT 780)     -> 780
(DEFUN S (N) (IF (= N 0) 0 (+ 1 (S (- N 1)))))
(DEFUN R () (+ 1 (R)))
