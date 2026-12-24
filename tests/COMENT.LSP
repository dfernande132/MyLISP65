; comentarios dentro de expresiones de varias lineas
(define x (+ 1 ; uno
             2))
x
(define y (+ 4 ;)
             5)) ; fin
y
(defun doble (n) ; cabecera
  ; una linea solo de comentario
  (* 2 n))       ; cuerpo
(doble y)
(define s "a;b") ; punto y coma en cadena
s
"COMENT-OK"
