;;; arranque_c000.s -- solo para mylisp65.prg (no para los arneses).
;;; __low_level_init la llama el arranque de Calypsi justo despues de fijar
;;; el puntero de cstack y antes de cualquier codigo C.
;;; salir_a_basic repone la ROM y vuelve a BASIC sin pasar por exit(), que
;;; es C y seguiria usando cstack. No hay streams ni atexit que cerrar.

              .extern _Stub_exit

              .section code
              .public __low_level_init
__low_level_init:
              lda     #0x20
              trb     0xd030
              rts

              .section code
              .public salir_a_basic
salir_a_basic:
              lda     #0x20
              tsb     0xd030
              jmp     _Stub_exit
