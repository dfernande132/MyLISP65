; SAVE / RESTORE (version 1.5). RESTORE se prueba desde el teclado: ver entrada/V15IMG.txt
(DEFUN FACT (N) (IF (= N 0) 1 (* N (FACT (- N 1)))))
(DEFINE L (QUOTE (A "str" 1/3 2.5 (B))))
(DEFINE K 99)
(SAVE "V15IMG.MLS")
(DEFINE K 0)
; dentro de un programa RESTORE debe rechazarse
(RESTORE "V15IMG.MLS")
K
