;;; SOLO para mylisp65.prg. Igual que mega65-mylisp65.scm salvo el cstack.
;;; mega65-mylisp65.scm -- modelo de memoria de MyLISP65
;;;
;;; Copia de hito2/mega65-math65.scm de Math65, con UN cambio deliberado
;;; (el cstack, punto 2). Todo lo demas se hereda tal cual porque ya esta
;;; verificado en Xemu por el otro proyecto -- ver decisiones.md de Math65,
;;; entradas 3.47/3.48 (ventana ampliada) y 3.98/3.99 (freeSpace).
;;;
;;;   1. Ventana "program" hasta 0xbfff en vez de 0x9fff (+8192 bytes).
;;;      $A000-$BFFF no esta ocupado; el techo real sin tocar la instruccion
;;;      MAP es 0xbfff, porque $C000-$CFFF es KERNAL y $D000-$DFFF es I/O.
;;;      Fuente: Dan Sanderson, "Calypsi C, part 2: Using memory" (jul 2026).
;;;
;;;   2. cstack a 0x1000 (4096 bytes) -- EL VALOR POR DEFECTO DEL ENLAZADOR,
;;;      NO los 0x0a00 de Math65. Deliberado: los 2560 bytes de Math65 salen
;;;      de medir el pico real de SUS cuatro rutas de recursion (decisiones.md
;;;      3.87/3.89), y MyLISP65 tiene un perfil de recursion distinto -- el
;;;      evaluador es iterativo (no consume cstack por nivel de LISP), pero
;;;      quedan MarkCell, ParseExpr y PrintExpr. Copiar el numero de otro
;;;      proyecto seria heredar una medicion que aqui no significa nada, y el
;;;      manual de Calypsi avisa de que una pila insuficiente "corrompe otros
;;;      datos" SIN dar error. Se empieza por el valor por defecto (mas
;;;      conservador) y se recorta -- si compensa-- cuando haya medicion propia,
;;;      con la tecnica de `&variable_local` de decisiones.md 3.87.
;;;
;;;   3. freeSpace (0x1600-0x1eff) solo con BSS pura (zpsave + zdata). NO se
;;;      intenta meter cdata/data/switch ahi: Math65 lo probo tres veces y
;;;      choco con una limitacion REAL del formato PRG ("multiple program
;;;      areas not allowed in prg output"), no de sintaxis -- decisiones.md
;;;      3.95 a 3.99. No repetir ese camino.
;;;
;;; IMPORTANTE: el nombre del fichero tiene que seguir empezando por "mega65-".
;;; El manual (target-specific.html 9.3) dice que ln6502 selecciona la
;;; libreria MEGA65 precompilada a partir de ese prefijo.
;;;
;;; El heap de celdas NO aparece aqui: vive entero en Attic RAM via punteros
;;; __huge (Etapa 1), fuera de esta ventana.

(define memories
  '((memory program
            (address (#x2001 . #xbbff)) (type any)
            (section (programStart #x2001) (startup #x200e)))
    ;; Tabla de globales (eval.c): 512 x 2 bytes.
    (memory tablaGlobales (address (#xbc00 . #xbfff)) (section tabglobal))
    (memory zeroPage (address (#x2 . #x7f)) (type ram) (qualifier zpage)
	    (section (registers #x2)))
    (memory stackPage (address (#x100 . #x1ff)) (type ram))
    (memory freeSpace (address (#x1600 . #x1eff)) (section zpsave zdata))
    ;; cstack fuera del programa, en la zona de la ROM de interfaz, que el
    ;; arranque quita (arranque_c000.s). Ver decisiones 10.7.
    (memory cstackAlta (address (#xc000 . #xcfff)) (section cstack))
    (block cstack (size #x1000))
    ))
