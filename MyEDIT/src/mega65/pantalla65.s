;;; pantalla65.s - escribe filas en la pantalla y el color, que se ven con
;;; direcciones de 28 bits: zpan y zcol (las pone plat_m65.c).
              .rtmodel version, "1"
              .rtmodel core, "*"
              .extern _Zp, codigo, tinta, v65_ancho
              .public zpan, zcol, v65_fila, v65_trozo

              .section zzpage, bss
zpan:         .space  4
zcol:         .space  4
xinv:         .space  1

;;; void v65_fila(unsigned char n, const char *s, const unsigned char *estilo)
;;; n caracteres con su color y el resto de la fila en blanco.
              .section code, text
v65_fila:     sta     zp:_Zp+4
              ldz     #0
              ldy     #0
f_otra:       cpy     zp:_Zp+4
              beq     f_resto
              lda     (_Zp+2),y
              tax
              lda     tinta,x
              sta     [zp:zcol],z
              lda     (_Zp),y
              tax
              bmi     f_raro
              lda     codigo,x
f_pon:        sta     [zp:zpan],z
              iny
              inz
              bne     f_otra
f_raro:       lda     #102
              bne     f_pon
f_resto:      lda     #32
f_blanco:     cpy     v65_ancho
              bcs     f_fin
              sta     [zp:zpan],z
              iny
              inz
              bne     f_blanco
f_fin:        ldz     #0
              rts

;;; void v65_trozo(unsigned char n, const char *s, unsigned char tinta,
;;;                unsigned char inverso)     n > 0, todo del mismo color
              .section code, text
v65_trozo:    sta     zp:_Zp+4
              lda     zp:_Zp+3
              sta     zp:xinv
              ldz     #0
              ldy     #0
t_otra:       lda     zp:_Zp+2
              sta     [zp:zcol],z
              lda     (_Zp),y
              and     #0x7f
              tax
              lda     codigo,x
              ora     zp:xinv
              sta     [zp:zpan],z
              iny
              inz
              cpy     zp:_Zp+4
              bne     t_otra
              ldz     #0
              rts
