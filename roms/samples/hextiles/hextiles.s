        .setcpu "6502"

; ---------------------------------------------------------------------------
; Hex tile demo ROM (simplified)
;
; - 8x8 font for hexadecimal digits (0..F), 1bpp.
; - 40x30 tile map (one tile per 8x8 screen cell).
; - Software render path writes directly to 12bpp framebuffer.
; - Palette is implicit and monochrome:
;     0-bit -> black (0x000)
;     1-bit -> white (0xFFF)
; ---------------------------------------------------------------------------

TILEMAP_BASE = $0300
TILEMAP_COLS = 40
TILEMAP_ROWS = 30

FB_BASE      = $4000

CUR_DIGIT    = $00
TM_PTR_LO    = $01
TM_PTR_HI    = $02
TM_ROW_LO    = $03
TM_ROW_HI    = $04
FB_PTR_LO    = $05
FB_PTR_HI    = $06
ROW_COUNT    = $07
COL_COUNT    = $08
GLYPH_ROW    = $09
GLYPH_BITS   = $0A
PAIR_COUNT   = $0B

BOOT_STATE   = $02FF
STATE_BOOTING = $00
STATE_OK      = $01

        .segment "CODE"

reset:
        sei
        cld

        ldx #$FF
        txs

        lda #STATE_BOOTING
        sta BOOT_STATE

        jsr init_tilemap
        jsr render_tilemap

        lda #STATE_OK
        sta BOOT_STATE

idle:
        jmp idle

; Fill 40x30 entries with repeating 0..F
init_tilemap:
        lda #<TILEMAP_BASE
        sta TM_PTR_LO
        lda #>TILEMAP_BASE
        sta TM_PTR_HI

        lda #$00
        sta CUR_DIGIT

        lda #TILEMAP_ROWS
        sta ROW_COUNT

init_row:
        lda #TILEMAP_COLS
        sta COL_COUNT

init_col:
        ldy #$00
        lda CUR_DIGIT
        sta (TM_PTR_LO), y

        inc TM_PTR_LO
        bne :+
        inc TM_PTR_HI
:
        inc CUR_DIGIT
        lda CUR_DIGIT
        and #$0F
        sta CUR_DIGIT

        dec COL_COUNT
        bne init_col

        dec ROW_COUNT
        bne init_row
        rts

; Render 40x30 tile map with 8x8 glyphs
render_tilemap:
        lda #<FB_BASE
        sta FB_PTR_LO
        lda #>FB_BASE
        sta FB_PTR_HI

        lda #<TILEMAP_BASE
        sta TM_ROW_LO
        lda #>TILEMAP_BASE
        sta TM_ROW_HI

        lda #TILEMAP_ROWS
        sta ROW_COUNT

tile_row_loop:
        lda #$00
        sta GLYPH_ROW

glyph_row_loop:
        lda TM_ROW_LO
        sta TM_PTR_LO
        lda TM_ROW_HI
        sta TM_PTR_HI

        lda #TILEMAP_COLS
        sta COL_COUNT

tile_col_loop:
        ldy #$00
        lda (TM_PTR_LO), y     ; tile id 0..15

        asl a
        asl a
        asl a                  ; tile_id * 8
        ora GLYPH_ROW          ; + row inside glyph 0..7
        tax

        lda hex_glyphs, x
        sta GLYPH_BITS

        lda #$04
        sta PAIR_COUNT

pair_loop:
        lda GLYPH_BITS
        and #$C0
        jsr emit_pair

        asl GLYPH_BITS
        asl GLYPH_BITS

        dec PAIR_COUNT
        bne pair_loop

        inc TM_PTR_LO
        bne :+
        inc TM_PTR_HI
:
        dec COL_COUNT
        bne tile_col_loop

        inc GLYPH_ROW
        lda GLYPH_ROW
        cmp #$08
        bne glyph_row_loop

        clc
        lda TM_ROW_LO
        adc #TILEMAP_COLS
        sta TM_ROW_LO
        lda TM_ROW_HI
        adc #$00
        sta TM_ROW_HI

        dec ROW_COUNT
        bne tile_row_loop
        rts

; Expand 2 monochrome pixels into packed 12bpp pair.
; Input A: bits 7..6 encode pixel pair.
emit_pair:
        cmp #$40
        beq pair_01
        cmp #$80
        beq pair_10
        cmp #$C0
        beq pair_11

pair_00:
        lda #$00
        jsr write_fb_byte
        lda #$00
        jsr write_fb_byte
        lda #$00
        jsr write_fb_byte
        rts

pair_01:
        lda #$00
        jsr write_fb_byte
        lda #$F0
        jsr write_fb_byte
        lda #$FF
        jsr write_fb_byte
        rts

pair_10:
        lda #$FF
        jsr write_fb_byte
        lda #$0F
        jsr write_fb_byte
        lda #$00
        jsr write_fb_byte
        rts

pair_11:
        lda #$FF
        jsr write_fb_byte
        lda #$FF
        jsr write_fb_byte
        lda #$FF
        jsr write_fb_byte
        rts

write_fb_byte:
        ldy #$00
        sta (FB_PTR_LO), y
        inc FB_PTR_LO
        bne :+
        inc FB_PTR_HI
:
        rts

nmi:
        rti

irq:
        rti

        .segment "RODATA"

; 8x8 hex font, one byte per row (bit7 leftmost)
hex_glyphs:
        ; 0
        .byte %00111100
        .byte %01100110
        .byte %11000011
        .byte %11000011
        .byte %11000011
        .byte %11000011
        .byte %01100110
        .byte %00111100

        ; 1
        .byte %00011000
        .byte %00111000
        .byte %00011000
        .byte %00011000
        .byte %00011000
        .byte %00011000
        .byte %00111100
        .byte %00111100

        ; 2
        .byte %00111100
        .byte %01100110
        .byte %00000110
        .byte %00001100
        .byte %00110000
        .byte %01100000
        .byte %01111110
        .byte %01111110

        ; 3
        .byte %00111100
        .byte %01100110
        .byte %00000110
        .byte %00011100
        .byte %00000110
        .byte %00000110
        .byte %01100110
        .byte %00111100

        ; 4
        .byte %00001100
        .byte %00011100
        .byte %00101100
        .byte %01001100
        .byte %11111110
        .byte %00001100
        .byte %00001100
        .byte %00001100

        ; 5
        .byte %01111110
        .byte %01100000
        .byte %01111100
        .byte %00000110
        .byte %00000110
        .byte %00000110
        .byte %01100110
        .byte %00111100

        ; 6
        .byte %00111100
        .byte %01100000
        .byte %01100000
        .byte %01111100
        .byte %01100110
        .byte %01100110
        .byte %01100110
        .byte %00111100

        ; 7
        .byte %01111110
        .byte %00000110
        .byte %00001100
        .byte %00011000
        .byte %00110000
        .byte %00110000
        .byte %00110000
        .byte %00110000

        ; 8
        .byte %00111100
        .byte %01100110
        .byte %01100110
        .byte %00111100
        .byte %01100110
        .byte %01100110
        .byte %01100110
        .byte %00111100

        ; 9
        .byte %00111100
        .byte %01100110
        .byte %01100110
        .byte %01100110
        .byte %00111110
        .byte %00000110
        .byte %00000110
        .byte %00111100

        ; A
        .byte %00011000
        .byte %00111100
        .byte %01100110
        .byte %01100110
        .byte %01111110
        .byte %01100110
        .byte %01100110
        .byte %01100110

        ; B
        .byte %01111100
        .byte %01100110
        .byte %01100110
        .byte %01111100
        .byte %01100110
        .byte %01100110
        .byte %01100110
        .byte %01111100

        ; C
        .byte %00111100
        .byte %01100110
        .byte %01100000
        .byte %01100000
        .byte %01100000
        .byte %01100000
        .byte %01100110
        .byte %00111100

        ; D
        .byte %01111000
        .byte %01101100
        .byte %01100110
        .byte %01100110
        .byte %01100110
        .byte %01100110
        .byte %01101100
        .byte %01111000

        ; E
        .byte %01111110
        .byte %01100000
        .byte %01100000
        .byte %01111100
        .byte %01100000
        .byte %01100000
        .byte %01100000
        .byte %01111110

        ; F
        .byte %01111110
        .byte %01100000
        .byte %01100000
        .byte %01111100
        .byte %01100000
        .byte %01100000
        .byte %01100000
        .byte %01100000

        .segment "VECTORS"
        .word nmi
        .word reset
        .word irq
