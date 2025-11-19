        .setcpu "6502"

; ---------------------------------------------------------------------------
; Configurable destination for the "Hello World" bytes
; ---------------------------------------------------------------------------

DEST    = $0200          ; RAM address where bytes will be written

; ---------------------------------------------------------------------------
; Code segment
; ---------------------------------------------------------------------------

        .segment "CODE"

reset:
        sei               ; disable IRQs
        cld               ; clear decimal mode

        ldx #$FF          ; initialize stack pointer
        txs

        ldy #$00          ; Y = 0 (string index)

copy_loop:
        lda message, y    ; A = message[Y]
        beq done          ; if zero terminator, we're finished

        sta DEST, y       ; store at DEST + Y
        iny               ; Y++
        bne copy_loop     ; (always true here unless wraparound, which won't happen)

done:
forever:
        jmp forever       ; spin so emulator can inspect RAM

; ---------------------------------------------------------------------------
; Minimal interrupt handlers
; ---------------------------------------------------------------------------

nmi:
        rti

irq:
        rti

; ---------------------------------------------------------------------------
; Read-only data: the string
; ---------------------------------------------------------------------------

        .segment "RODATA"

message:
        .byte "Hello World", 0   ; null-terminated ASCII

; ---------------------------------------------------------------------------
; Vectors at top of ROM
; ---------------------------------------------------------------------------

        .segment "VECTORS"
        .word nmi                ; NMI vector  ($FFFA/B)
        .word reset              ; RESET vector($FFFC/D)
        .word irq                ; IRQ/BRK vec ($FFFE/F)
