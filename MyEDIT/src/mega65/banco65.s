;;; banco65.s - el texto, en el banco 5 de la RAM del chip, con punteros de 32
;;; bits y DMA. Mismas funciones que c128/banco.s, para texto128.c.
;;;
;;; za, zb y zn son de 16 bits para el C; detras de za y zb esta aqui el resto de
;;; la direccion. Todas estropean za, zb y zn, y dejan Z a 0.
              .rtmodel version, "1"
              .rtmodel core, "*"
              .extern _Zp
              .public za, zb, zn, LINEA
              .public b1_iniciar, b1_lee, b1_mueve, b1_linea, b1_busca, b1_busca_atras
              .public b1_trae, b1_lleva
              .public lejos, lejos_pon, lejos_trae, dma_va, nmi_nada

              .section zzpage, bss
za:           .space  4
zb:           .space  4
zn:           .space  2
lejos:        .space  4               ; una direccion de 28 bits cualquiera

              .section zdata, bss
LINEA:        .space  256

              .section code, text
b1_iniciar:   lda     #5
              sta     zp:za+2
              sta     zp:zb+2
              lda     #0
              sta     zp:za+3
              sta     zp:zb+3
              rts

              .section code, text
b1_lee:       ldz     #0
              lda     [zp:za],z
              rts

;;; banco5[zb..] = banco5[za..], zn bytes, aunque se solapen
              .section code, text
b1_mueve:     ldz     #0
              lda     zp:zn
              ora     zp:zn+1
              beq     m_fin
              lda     zp:zn
              sta     m_n
              lda     zp:zn+1
              sta     m_n+1
              lda     zp:za
              cmp     zp:zb
              lda     zp:za+1
              sbc     zp:zb+1
              bcs     m_adelante
              lda     zp:zn           ; za < zb: desde el ultimo byte, hacia atras
              bne     m_1
              dec     zp:zn+1
m_1:          dec     zp:zn
              lda     zp:za
              clc
              adc     zp:zn
              sta     zp:za
              lda     zp:za+1
              adc     zp:zn+1
              sta     zp:za+1
              lda     zp:zb
              clc
              adc     zp:zn
              sta     zp:zb
              lda     zp:zb+1
              adc     zp:zn+1
              sta     zp:zb+1
              lda     #0x30
              bne     m_va
m_adelante:   lda     #0
m_va:         sta     m_orden
              lda     zp:za
              sta     m_de
              lda     zp:za+1
              sta     m_de+1
              lda     zp:zb
              sta     m_a
              lda     zp:zb+1
              sta     m_a+1
              stz     0xd702
              stz     0xd704
              lda     #.byte1 m_lista
              sta     0xd701
              lda     #.byte0 m_lista
              sta     0xd705
m_fin:        rts

              .section data, data
m_lista:      .byte   0x0b, 0x80, 0x00, 0x81, 0x00, 0x00      ; F018B, megabyte 0
m_orden:      .byte   0
m_n:          .byte   0, 0
m_de:         .byte   0, 0, 5
m_a:          .byte   0, 0, 5
              .byte   0, 0, 0

;;; de banco5[za] a LINEA hasta zn bytes (1-255), sin pasar de un LF; A = cuantos
              .section code, text
b1_linea:     ldz     #0
              ldy     #0
l_otra:       lda     [zp:za],z
              cmp     #10
              beq     l_fin
              sta     LINEA,y
              inz
              iny
              cpy     zp:zn
              bne     l_otra
l_fin:        ldz     #0
              tya
              rts

;;; busca un LF en los zn bytes (no 0) desde za. Deja za en el, o en el final si
;;; no esta. A = 1 si esta.
              .section code, text
b1_busca:     lda     zp:zn           ; zb = fin
              clc
              adc     zp:za
              sta     zp:zb
              lda     zp:zn+1
              adc     zp:za+1
              sta     zp:zb+1
              lda     zp:za
              taz
              lda     #0
              sta     zp:za
b_otra:       lda     zp:za+1
              cmp     zp:zb+1
              beq     b_ultima
              lda     #10
b_byte:       cmp     [zp:za],z
              beq     b_si
              inz
              bne     b_byte
              inc     zp:za+1
              bne     b_otra
b_ultima:     cpz     zp:zb
              beq     b_no
              lda     [zp:za],z
              cmp     #10
              beq     b_si
              inz
              bne     b_ultima
b_si:         stz     zp:za
              ldz     #0
              lda     #1
              rts
b_no:         stz     zp:za
              ldz     #0
              lda     #0
              rts

;;; hacia atras: busca un LF en los zn bytes (no 0) que acaban antes de za. Deja
;;; za detras de el, o en el principio si no esta. A = 1 si esta.
              .section code, text
b1_busca_atras: ldz   #0
t_otra:       lda     zp:za
              bne     t_1
              dec     zp:za+1
t_1:          dec     zp:za
              lda     [zp:za],z
              cmp     #10
              beq     t_si
              lda     zp:zn
              bne     t_2
              dec     zp:zn+1
t_2:          dec     zp:zn
              lda     zp:zn
              ora     zp:zn+1
              bne     t_otra
              rts                     ; A = 0
t_si:         inc     zp:za
              bne     t_3
              inc     zp:za+1
t_3:          lda     #1
              rts

;;; banco0[zb..] = banco5[za..], zn (1 byte; 0 = 256)
              .section code, text
b1_trae:      ldz     #0
              ldy     #0
r_otra:       lda     [zp:za],z
              sta     (zp:zb),y
              inz
              iny
              cpy     zp:zn
              bne     r_otra
              ldz     #0
              rts

;;; banco5[zb..] = banco0[za..], zn (1 byte; 0 = 256)
              .section code, text
b1_lleva:     ldz     #0
              ldy     #0
g_otra:       lda     (zp:za),y
              sta     [zp:zb],z
              inz
              iny
              cpy     zp:zn
              bne     g_otra
              ldz     #0
              rts

;;; void lejos_pon(unsigned char c): c a la direccion 'lejos'
              .section code, text
lejos_pon:    ldz     #0
              sta     [zp:lejos],z
              rts

;;; void lejos_trae(unsigned char n, char *d): n bytes (0: ninguno) desde 'lejos'
              .section code, text
lejos_trae:   ldz     #0
              ldy     #0
              sta     zp:zn
              cmp     #0
              beq     x_fin
x_otra:       lda     [zp:lejos],z
              sta     (zp:_Zp),y
              inz
              iny
              cpy     zp:zn
              bne     x_otra
              ldz     #0
x_fin:        rts

;;; void dma_va(const unsigned char *lista): lista de DMA mejorada, del banco 0
              .section code, text
dma_va:       ldz     #0
              stz     0xd702
              stz     0xd704
              lda     zp:_Zp+1
              sta     0xd701
              lda     zp:_Zp
              sta     0xd705
              rts

;;; NMI (RESTORE) sin efecto. El KERNAL ha guardado A, X, Y, Z y B.
              .section code, text
nmi_nada:     lda     0xdd0d
              pla
              tab
              plz
              ply
              plx
              pla
              rti
