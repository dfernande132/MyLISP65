;;; rom_c000.s -- llamadas de disco al KERNAL.
;;; En el interprete cstack vive en $C000-$CFFF, la zona donde $D030 bit 5
;;; pone la ROM de interfaz; la ROM esta quitada desde el arranque. El DOS
;;; la necesita (medido: leer sin ella cuelga), asi que se pone SOLO mientras
;;; dura cada llamada. Con la ROM puesta el C no puede leer su pila: por eso
;;; va en ensamblador, y lo que el KERNAL lea (nombre de fichero) no puede
;;; estar en cstack.
;;; Al salir se deja la ROM como estaba. Conserva A, X, Y y los indicadores.

              .extern __chkin
              .extern __chkout

              .section zdata, bss
previo:       .space  1

              .section code
rom_poner:    php
              pha
              lda     0xd030
              and     #0x20
              sta     previo
              lda     #0x20
              tsb     0xd030
              pla
              plp
              rts

              .section code
rom_quitar:   php
              pha
              lda     previo
              bne     quitado
              lda     #0x20
              trb     0xd030
quitado:      pla
              plp
              rts

              .section code
              .public k_open
k_open:
              jsr     rom_poner
              jsr     0xffc0
              jmp     rom_quitar

              .section code
              .public k_close
k_close:
              jsr     rom_poner
              jsr     0xffc3
              jmp     rom_quitar

              .section code
              .public k_chkin
k_chkin:
              jsr     rom_poner
              jsr     __chkin
              jmp     rom_quitar

              .section code
              .public k_chrin
k_chrin:
              jsr     rom_poner
              jsr     0xffcf
              jmp     rom_quitar

              .section code
              .public k_clrchn
k_clrchn:
              jsr     rom_poner
              jsr     0xffcc
              jmp     rom_quitar

              .section code
              .public k_readst
k_readst:
              jsr     rom_poner
              jsr     0xffb7
              jmp     rom_quitar

              .section code
              .public k_chkout
k_chkout:
              jsr     rom_poner
              jsr     __chkout
              jmp     rom_quitar

              .section code
              .public k_chrout
k_chrout:
              jsr     rom_poner
              jsr     0xffd2
              jmp     rom_quitar
