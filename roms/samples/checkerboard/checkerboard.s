        .setcpu "6502"

; ---------------------------------------------------------------------------
; Checkerboard ROM - Milestone 1 (annotated)
;
; A simple ROM that fills the framebuffer with an 8x8 black/white
; checkerboard pattern on boot.
;
; Extends the BIOS ROM with additional functionality, so it can be used as a
; drop-in replacement for testing.
; ---------------------------------------------------------------------------

; ---------------------------------------------------------------------------
; Memory locations used by this ROM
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
; $4000..      : 320x240 12bpp framebuffer (PPU)
;                 Filled with an 8x8 black/white checkerboard on boot.
;
; Zero-page scratch used during framebuffer initialization:
; $00/$01      : framebuffer write pointer (lo/hi)
; $02          : starting color for current 8-row tile band
; $03          : current tile color while writing a scanline
; $04          : remaining 8-pixel tiles in current scanline
; $05          : remaining scanlines in current tile band
; $06          : remaining 8-row tile bands
;
BANNER_DEST = $0300
BANNER_LEN  = 32
BOOT_STATE  = $02FF

FB_BASE            = $4000
FB_TILE_ROWS       = 30
FB_SUBROWS_PER_TILE = 8
FB_TILES_PER_ROW   = 40
FB_BYTES_PER_TILE  = 12

FB_PTR_LO        = $00
FB_PTR_HI        = $01
FB_ROW_COLOR     = $02
FB_CURRENT_COLOR = $03
FB_TILE_COUNT    = $04
FB_SUBROW_COUNT  = $05
FB_TILE_ROW_COUNT = $06

STATE_BOOTING = $00
STATE_OK      = $01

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
        lda #$00
        sta BANNER_DEST, x
        inx
        cpx #BANNER_LEN
        bne clear_banner

        ; Copy null-terminated text from ROM label `banner` into RAM at BANNER_DEST.
        ; Y indexes source and destination in lock-step.
        ldy #$00
copy_banner:
        lda banner, y        ; Read byte banner[Y].
        beq init_framebuffer ; If byte == 0, end of C-style string.
        sta BANNER_DEST, y   ; Store byte into RAM output buffer.
        iny                  ; Y++
        bne copy_banner      ; Continue until terminator is hit.

; Fill the 12bpp framebuffer with an 8x8 black/white checkerboard.
; Each 8-pixel tile is 12 bytes (4 packed 12bpp pixel pairs).
init_framebuffer:
        lda #<FB_BASE
        sta FB_PTR_LO
        lda #>FB_BASE
        sta FB_PTR_HI

        lda #$FF             ; Start with a white tile in top-left corner.
        sta FB_ROW_COLOR

        lda #FB_TILE_ROWS
        sta FB_TILE_ROW_COUNT

tile_row_loop:
        lda #FB_SUBROWS_PER_TILE
        sta FB_SUBROW_COUNT

subrow_loop:
        lda FB_ROW_COLOR
        sta FB_CURRENT_COLOR

        lda #FB_TILES_PER_ROW
        sta FB_TILE_COUNT

tile_loop:
        ldx #FB_BYTES_PER_TILE

tile_byte_loop:
        lda FB_CURRENT_COLOR
        ldy #$00
        sta (FB_PTR_LO), y

        inc FB_PTR_LO
        bne :+
        inc FB_PTR_HI
:
        dex
        bne tile_byte_loop

        lda FB_CURRENT_COLOR
        eor #$FF
        sta FB_CURRENT_COLOR

        dec FB_TILE_COUNT
        bne tile_loop

        dec FB_SUBROW_COUNT
        bne subrow_loop

        lda FB_ROW_COLOR
        eor #$FF
        sta FB_ROW_COLOR

        dec FB_TILE_ROW_COUNT
        bne tile_row_loop

init_done:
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

        .segment "RODATA"

; Null-terminated ASCII banner copied to RAM during reset.
banner:
        .byte "PX PRO BIOS M1", 0

        .segment "VECTORS"

; 6502 vector table (fixed addresses at end of 64KB address space):
; $FFFA/$FFFB -> NMI
; $FFFC/$FFFD -> RESET
; $FFFE/$FFFF -> IRQ/BRK
        .word nmi
        .word reset
        .word irq
