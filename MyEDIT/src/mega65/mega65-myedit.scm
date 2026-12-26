;;; MyEDIT en MEGA65: programa, variables y pila de C en $2001-$BFFF. El texto y
;;; el portapapeles, en los bancos 5 y 4 (plat_m65.c). El nombre de este fichero
;;; tiene que empezar por "mega65-": asi elige ln6502 la biblioteca.
(define memories
  '((memory program
            (address (#x2001 . #xbfff)) (type any)
            (section (programStart #x2001) (startup #x200e)))
    (memory zeroPage (address (#x2 . #x7f)) (type ram) (qualifier zpage)
            (section (registers #x2)))
    (memory stackPage (address (#x100 . #x1ff)) (type ram))
    (memory freeSpace (address (#x1600 . #x1eff)) (section zpsave))
    (block cstack (size #x400))
    ))
