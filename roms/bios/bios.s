        .setcpu "6502"

; ---------------------------------------------------------------------------
; PX Pro BIOS
; ---------------------------------------------------------------------------

; ---------------------------------------------------------------------------
; Memory locations used by this BIOS
; ---------------------------------------------------------------------------
;
; $0300..$031F : 32-byte banner buffer in RAM
;                 We clear the whole range first so memory contents are stable.
;                 Then we copy a short null-terminated string into it.
;
; $02FF        : 1-byte boot-state flag
;                 00 = reset started / init not complete
;                 01 = init complete (success)
;
BANNER_DEST    = $0300
BANNER_LEN     = 32
BOOT_STATE     = $02FF
STATE_BOOTING  = $00
STATE_OK       = $01

SCROLL_X       = $2000
SCROLL_Y       = $2001
PALETTE_BASE   = $4000
TILEMAP_BASE   = $4018
TILE_DATA_BASE = $4818
TILEMAP_STRIDE = 64
TILEMAP_PAGES  = 8
SCREEN_COLS    = 40
SCREEN_ROWS    = 28
GLYPH_FIRST    = $20
GLYPH_LIMIT    = $7F
GLYPH_WIDTH    = 8
GLYPH_FALLBACK = '?' - GLYPH_FIRST
BANNER_COL     = 1
BANNER_ROW     = 1

        .export text_puts_at
        .exportzp text_source

        .segment "ZEROPAGE"

text_source: .res 2
text_target: .res 2
text_column: .res 1
text_bits:   .res 1

        .segment "CODE"

; ---------------------------------------------------------------------------
; reset: CPU starts here after reading vector at $FFFC/$FFFD
; ---------------------------------------------------------------------------
reset:
        sei                  ; Set Interrupt Disable flag: mask IRQ while init runs.
        cld                  ; Clear Decimal mode for deterministic arithmetic behavior.
        ldx #$FF             ; X <- $FF
        txs                  ; SP <- X, so stack starts at top of page $01 (6502 convention).

        lda #STATE_BOOTING   ; A <- 0
        sta BOOT_STATE       ; Mark "boot in progress" for external inspection.

        ; Clear the full banner buffer at $0300..$031F.
        ; X is used as an index: address = BANNER_DEST + X.
        ldx #$00
clear_banner:
        sta BANNER_DEST, x
        inx
        cpx #BANNER_LEN
        bne clear_banner

        ; Copy null-terminated text from ROM label `banner` into RAM at BANNER_DEST.
        ; Y indexes source and destination in lock-step.
        ldy #$00
copy_banner:
        lda banner, y        ; Read byte banner[Y].
        beq display_banner
        sta BANNER_DEST, y   ; Store byte into RAM output buffer.
        iny                  ; Y++
        bne copy_banner      ; Continue until terminator is hit.

display_banner:
        jsr text_init
        lda #<banner
        sta text_source
        lda #>banner
        sta text_source + 1
        lda #BANNER_COL
        ldx #BANNER_ROW
        jsr text_puts_at

        lda #STATE_OK
        sta BOOT_STATE       ; Signal successful completion of milestone-1 init.

; Idle forever so emulator/hardware can inspect RAM state after reset.
idle:
        jmp idle

; Minimal interrupt handlers for now.
; RTI restores state and returns; this keeps behavior predictable in milestone 1.
nmi:
        rti

irq:
        rti

; ---------------------------------------------------------------------------
; Text output
; ---------------------------------------------------------------------------

; Initialise the palette, clear the tilemap, and upload every glyph.
; Clobbers A, X, Y, flags, and all text zero-page state except text_column.
text_init:
        lda #$00
        sta SCROLL_X
        sta SCROLL_Y
        sta PALETTE_BASE
        lda #$F0
        sta PALETTE_BASE + 1
        lda #$FF
        sta PALETTE_BASE + 2

        lda #<TILEMAP_BASE
        sta text_target
        lda #>TILEMAP_BASE
        sta text_target + 1
        lda #$00             ; Tile 0 is space
        ldy #$00
        ldx #TILEMAP_PAGES
clear_tilemap:
        sta (text_target), y
        iny
        bne clear_tilemap
        inc text_target + 1
        dex
        bne clear_tilemap

        lda #<TILE_DATA_BASE
        sta text_target
        lda #>TILE_DATA_BASE
        sta text_target + 1
        lda #<text_font
        sta text_source
        lda #>text_font
        sta text_source + 1

upload_row:
        ldy #$00
        lda (text_source), y
        sta text_bits
        ldx #GLYPH_WIDTH
upload_pixel:
        asl text_bits
        lda #$00
        adc #$00             ; Expand the bit in carry to a palette index
        sta (text_target), y
        iny
        dex
        bne upload_pixel

        clc
        lda text_target
        adc #GLYPH_WIDTH
        sta text_target
        bcc next_font_row
        inc text_target + 1
next_font_row:
        inc text_source
        bne check_font_end
        inc text_source + 1
check_font_end:
        lda text_source
        cmp #<text_font_end
        bne upload_row
        lda text_source + 1
        cmp #>text_font_end
        bne upload_row
        rts

; Write a null-terminated string within one row of the visible tilemap.
; A = column, X = row (both zero-based), text_source = string pointer.
; Requires binary arithmetic (decimal flag clear) and a loaded font.
; Preserves text_source. Clobbers A, X, Y, flags, text_target, and text_column.
text_puts_at:
        cmp #SCREEN_COLS
        bcs puts_done
        cpx #SCREEN_ROWS
        bcs puts_done
        sta text_column

        ; X selects the row's start address. Add the column in A to its low
        ; byte and carry into the high byte to form the address in text_target.
        clc
        adc text_row_lo, x
        sta text_target
        lda text_row_hi, x
        adc #$00
        sta text_target + 1
        ldx text_column
        ldy #$00
puts_character:
        lda (text_source), y
        beq puts_done
        cmp #GLYPH_FIRST
        bcc puts_fallback
        cmp #GLYPH_LIMIT
        bcs puts_fallback
        clc
        adc #($100 - GLYPH_FIRST)   ; Subtract the ASCII value of space
        jmp puts_store
puts_fallback:
        lda #GLYPH_FALLBACK
puts_store:
        sta (text_target), y
        iny
        inx
        cpx #SCREEN_COLS
        bne puts_character
puts_done:
        rts

        .segment "RODATA"

; Null-terminated ASCII banner copied to RAM during reset.
banner:
        .byte "PX PRO BIOS M1", 0
        .assert * - banner <= BANNER_LEN, error, "Banner exceeds its RAM buffer"

; Precompute TILEMAP_BASE + row * TILEMAP_STRIDE for each visible row so
; text_puts_at can look up the address without multiplying by 64 at runtime.
; The tables store the low and high bytes separately, indexed by row.
text_row_lo:
        .repeat SCREEN_ROWS, row
        .byte <(TILEMAP_BASE + row * TILEMAP_STRIDE)
        .endrepeat
text_row_hi:
        .repeat SCREEN_ROWS, row
        .byte >(TILEMAP_BASE + row * TILEMAP_STRIDE)
        .endrepeat

        .include "font.inc"
        .assert text_font_end - text_font = (GLYPH_LIMIT - GLYPH_FIRST) * GLYPH_WIDTH, error, "Unexpected font size"
        .assert * <= $8800, lderror, "BIOS code and data exceed the emulator ROM window"

        .segment "VECTORS"

; 6502 vector table (fixed addresses at end of 64KB address space):
; $FFFA/$FFFB -> NMI
; $FFFC/$FFFD -> RESET
; $FFFE/$FFFF -> IRQ/BRK
        .word nmi
        .word reset
        .word irq
