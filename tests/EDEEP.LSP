; Pico de REENTRADA de EVAL: 6 EVAL anidados (tope 8).
; Cada EVAL vuelve a entrar en el evaluador, y esa reentrada SI es
; recursion de C. Es la unica de las tres rutas que no se ve venir
; mirando el programa LISP.
(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(+ 1 1)))))))
