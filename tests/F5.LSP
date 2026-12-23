; 1.5 fase 5: DIR y SAVE dentro de un LOAD. Cargar: (LOAD "F5.LSP")
(DEFINE DENTRO 1)
(DIR)
(SAVE "ENLOAD")
(RESTORE "ENLOAD")
; la carga tiene que seguir despues de DIR, SAVE y el error de RESTORE
(DEFINE DENTRO 2)
(PRINT 'F5-FIN)
