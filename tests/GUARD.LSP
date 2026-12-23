; --- Etapa 8: prueba del guard de reentrada de EVAL ---
(+ 1 2)
(EVAL '(+ 1 1))   ; 1 niveles de EVAL
(EVAL '(EVAL '(+ 2 2)))   ; 2 niveles de EVAL
(EVAL '(EVAL '(EVAL '(+ 3 3))))   ; 3 niveles de EVAL
(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(+ 6 6)))))))   ; 6 niveles de EVAL
(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(+ 7 7))))))))   ; 7 niveles de EVAL
(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(+ 8 8)))))))))   ; 8 niveles de EVAL
(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(+ 9 9))))))))))   ; 9 niveles de EVAL
(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(EVAL '(+ 12 12)))))))))))))   ; 12 niveles de EVAL
(+ 3 4)
(EVAL '(+ 5 5))
