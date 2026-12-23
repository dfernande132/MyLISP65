; Pico del PRINTER: imprime una estructura de 30 niveles (tope 32).
; La recursion de NEST es de LISP, o sea pila de tareas en Attic RAM,
; no cstack. Lo que gasta cstack es PrintExpr al dibujar el resultado.
(DEFUN NEST (N)
  (IF (= N 0) NIL
    (LIST (NEST (- N 1)))))
(NEST 30)
