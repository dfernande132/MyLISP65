; ===========================================================
; CASIN - Entrada infija para el CAS (requiere MyLISP 1.5: READ)
; Se carga DESPUES de CAS.LSP. Uso, una orden por linea:
;   (CAS)  y luego, en las lineas siguientes, la orden y sus datos:
;   S  y luego (X + X + X)            simplifica
;   E  y luego ((X + 1) POT 2)        expande
;   D  y luego (X POT 3 + 2 * X) y X  deriva respecto de X
;   A  y luego (X + 1 * Y)            muestra el arbol
; Operadores: + - * / POT. Separa con espacios: X-1 es UN simbolo.
; READ lee UNA expresion Lisp: escribe la formula entre parentesis.
; Cada dato va en su linea. (CAS) hace UNA orden: no hay bucle,
; porque el GC solo actua entre lineas de nivel superior.
; ===========================================================
(DEFUN LEE () (ANALIZA (READ)))
(DEFUN ORDEN (CMD)
  (COND ((EQ CMD 'S) (PRINTMAT (SIMP (LEE))))
        ((EQ CMD 'E) (PRINTMAT (EXPAND (LEE))))
        ((EQ CMD 'D) (PRINTMAT (DERIVA (LEE) (READ))))
        ((EQ CMD 'A) (PRINT (LEE)))
        (T (ERRORCAS "orden desconocida:" CMD))))
(DEFUN CAS () (ORDEN (READ)))
