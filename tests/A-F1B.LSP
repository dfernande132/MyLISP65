; F1b: con la memoria agotada, redefinir F conserva su valor anterior.
; Tras cargar, teclear:
;   (DEFUN F () 111)
;   (PROGN (L 2333) (LIST 1 1 1 1 1 1 1 1) (DEFUN F () 222))   -> ERR: heap full
;   (F)                                                        -> 111
(DEFUN L (N) (IF (= N 0) 0 (L (- N 1))))
