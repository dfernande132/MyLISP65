;;; arranque65.s - guarda y repone la pagina cero de BASIC que Calypsi no guarda.
;;; La biblioteca salva la seccion 'registers', pero no zzpage, que cae sobre el
;;; puntero de texto de BASIC: sin esto, al salir da "?SYNTAX ERROR IN ...".
              .rtmodel version, "1"
              .rtmodel core, "*"
              .section registers
              .public __low_level_init, pl_vuelve
PRIMERO:      .equ    0x3a            ; detras de 'registers' ($02-$39)

;;; La llama el arranque de Calypsi antes de poner a cero las variables.
              .section code, text
__low_level_init:
              ldx     #0x7f
guarda:       lda     zp:0,x
              sta     cero-PRIMERO,x
              dex
              cpx     #PRIMERO-1
              bne     guarda
              rts

;;; void pl_vuelve(void): lo ultimo de main()
              .section code, text
pl_vuelve:    ldx     #0x7f
repone:       lda     cero-PRIMERO,x
              sta     zp:0,x
              dex
              cpx     #PRIMERO-1
              bne     repone
              rts

              .section data, data     ; no en zdata: se pone a cero despues
cero:         .space  0x80-PRIMERO
