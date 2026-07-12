        .setcpu "6502"

; ---------------------------------------------------------------------------
; PX Pro BIOS - Milestone 1 (annotated)
;
; This is a tiny bring-up ROM intended for early emulator/FPGA validation.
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
; $4000..$4004 : first three packed PPU palette entries
;                 entry 0 = red, entry 1 = green, entry 2 = blue
;
BANNER_DEST = $0300
BANNER_LEN  = 32
BOOT_STATE  = $02FF
PAL_BASE    = $4000

STATE_BOOTING = $00
STATE_OK      = $01

        .segment "CODE"

; ---------------------------------------------------------------------------
; reset: CPU starts here after reading vector at $FFFC/$FFFD
; ---------------------------------------------------------------------------
reset:
        sei                  ; Set Interrupt Disable flag: mask IRQ while init runs.
        cld                  ; Clear Decimal mode for deterministic arithmetic behavior.

        lda #$00             ; Palette entry 0: red (RGB $F00).
        sta PAL_BASE + 0
        lda #$0F             ; Low nibble completes entry 0, high nibble starts entry 1.
        sta PAL_BASE + 1
        lda #$0F             ; Palette entry 1: green (RGB $0F0).
        sta PAL_BASE + 2
        lda #$0F             ; Palette entry 2: blue (RGB $00F).
        sta PAL_BASE + 3
        lda #$00
        sta PAL_BASE + 4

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
        beq init_done        ; If byte == 0, end of C-style string.
        sta BANNER_DEST, y   ; Store byte into RAM output buffer.
        iny                  ; Y++
        bne copy_banner      ; Continue until terminator is hit.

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
