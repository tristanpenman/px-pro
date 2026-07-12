        .setcpu "6502"

; ---------------------------------------------------------------------------
; Checkerboard ROM - Milestone 2 (tile based)
;
; A simple ROM that draws an 8x8-tile checkerboard using the PPU's tile
; pipeline instead of writing pixels straight into a framebuffer.
;
; Two 8x8 tiles are defined - one solid blue, one solid yellow - and the
; tilemap alternates between them so the screen shows a blue/yellow
; checkerboard. The main loop scrolls the visible 40x28-tile screen slowly
; across the larger 64x32 tilemap.
;
; This ROM avoids every instruction listed in notes/instructions.md, since
; those opcodes are not yet implemented in the emulator. In particular:
;   - no ADC/SBC/SEC: 16-bit pointers advance with INC + carry-to-high-byte
;   - no STX/STY/TAY/TYA: only STA / TAX are used for stores and transfers
;   - no DEY/CPY: column/row counts use X (DEX) or memory (DEC)
;   - no RTI: the NMI/IRQ handlers simply spin
; ---------------------------------------------------------------------------

; ---------------------------------------------------------------------------
; PPU memory layout (see cpp/src/ppu.h)
; ---------------------------------------------------------------------------
;
; The PPU renders each 320x224 screen pixel by:
;   1. looking up a tile id in the tilemap (64-wide stride),
;   2. reading a palette index from that tile's 8x8 = 64-byte block,
;   3. unpacking a 12-bit RGB colour from the packed 16-colour palette.
;
; $4000..$4017 : palette - 16 colours packed at 12 bits each
; $4018..$4817 : tilemap - 64 x 32 tile ids (visible area is 40 x 28)
; $4818..      : tile data - 128 tiles of 8x8 palette indices (64 bytes each)
; $2000        : X scroll register, 0..192 pixels
; $2001        : Y scroll register, 0..32 pixels
;
; Packed palette notes (matching the PPU unpack maths):
;   colour 1 (blue)   -> reads palette bytes $4001/$4002
;   colour 2 (yellow) -> reads palette bytes $4003/$4004
; The PPU zero-initialises graphics memory, so we only need to write the
; non-zero palette bytes, but we set the full blue/yellow window explicitly
; for clarity.
;
PAL_BASE      = $4000
TILEMAP_BASE  = $4018
TILEDATA_BASE = $4818           ; tile id 0 lives here; tile id 1 at +$40
SCROLL_X_REG  = $2000
SCROLL_Y_REG  = $2001

TILEMAP_COLS  = 64              ; full tilemap stride
TILEMAP_ROWS  = 32
TILE_BYTES    = 64              ; 8x8 palette indices per tile

PAL_BLUE      = $01             ; palette index drawn by the blue tile
PAL_YELLOW    = $02             ; palette index drawn by the yellow tile

TILE_BLUE     = $00             ; tile id 0
TILE_YELLOW   = $01             ; tile id 1
SCROLL_X_MAX  = 192
SCROLL_Y_MAX  = 32

; ---------------------------------------------------------------------------
; RAM / zero-page usage
; ---------------------------------------------------------------------------
;
; $0300..$031F : 32-byte banner buffer in RAM (cleared then filled)
; $02FF        : boot-state flag (00 = booting, 01 = init complete)
;
BANNER_DEST = $0300
BANNER_LEN  = 32
BOOT_STATE  = $02FF

PTR_LO   = $00                  ; 16-bit write pointer (lo/hi)
PTR_HI   = $01
ROW_VAL  = $02                  ; tile id at the start of the current row
CUR_VAL  = $03                  ; tile id being written this column
ROW_CNT  = $04                  ; remaining tilemap rows
SCROLL_X = $05                  ; current X scroll in pixels
SCROLL_Y = $06                  ; current Y scroll in pixels
DELAY_CNT = $07                 ; outer delay-loop counter

; Approximate cycle budget between scroll register updates. The inner delay
; loop below runs ~1280 cycles (256 iterations of DEX/BNE), so eight passes is
; roughly 10000 CPU cycles.
DELAY_OUTER = 8

STATE_BOOTING = $00
STATE_OK      = $01

        .segment "CODE"

; ---------------------------------------------------------------------------
; reset: CPU starts here after reading vector at $FFFC/$FFFD
; ---------------------------------------------------------------------------
reset:
        sei                  ; Mask IRQ while init runs.
        cld                  ; Clear Decimal mode for deterministic arithmetic.

        ldx #$FF             ; X <- $FF
        txs                  ; SP <- X, stack starts at top of page $01.

        lda #STATE_BOOTING
        sta BOOT_STATE       ; Mark "boot in progress".

        ; Clear the 32-byte banner buffer at $0300..$031F.
        ldx #$00
clear_banner:
        lda #$00
        sta BANNER_DEST, x
        inx
        cpx #BANNER_LEN
        bne clear_banner

        ; Copy a null-terminated string from ROM into RAM.
        ldy #$00
copy_banner:
        lda banner, y
        beq graphics_init    ; 0 terminator -> done copying.
        sta BANNER_DEST, y
        iny
        bne copy_banner

; Build the palette, the two tiles, then the alternating tilemap.
graphics_init:
        jsr init_palette
        jsr init_tiles
        jsr init_tilemap
        jsr init_scroll

        lda #STATE_OK
        sta BOOT_STATE       ; Signal successful completion of init.

; Main loop: wait ~10000 cycles, then move the visible origin one pixel right
; and one pixel down through the scroll registers. Positive scroll values make
; the tilemap move left/up on screen.
idle:
        lda #DELAY_OUTER
        sta DELAY_CNT

delay_outer:
        ldx #$00             ; 256 inner iterations (X wraps 0->FF->..->1->0).
delay_inner:
        dex
        bne delay_inner

        dec DELAY_CNT
        bne delay_outer

        jsr step_scroll
        jmp idle

; ---------------------------------------------------------------------------
; init_palette: write the two colours we use.
;   colour 1 = blue   (R=0 G=0 B=F)
;   colour 2 = yellow (R=F G=F B=0)
; The surrounding bytes must be zero for the unpack to produce clean colours;
; graphics memory boots zeroed, but we write them anyway to be explicit.
; ---------------------------------------------------------------------------
init_palette:
        lda #$00
        sta PAL_BASE + 0
        lda #$F0             ; blue: low colour nibble pair
        sta PAL_BASE + 1
        lda #$00
        sta PAL_BASE + 2
        lda #$F0             ; yellow: low colour byte
        sta PAL_BASE + 3
        lda #$0F             ; yellow: high colour nibble
        sta PAL_BASE + 4
        rts

; ---------------------------------------------------------------------------
; init_tiles: fill tile id 0 with the blue palette index and tile id 1 with
; the yellow palette index. The two 64-byte blocks are contiguous, so a
; single advancing pointer covers both.
; ---------------------------------------------------------------------------
init_tiles:
        lda #<TILEDATA_BASE
        sta PTR_LO
        lda #>TILEDATA_BASE
        sta PTR_HI

        ; Tile id 0: 64 bytes of the blue palette index.
        ldx #TILE_BYTES
        lda #PAL_BLUE
fill_blue:
        ldy #$00
        sta (PTR_LO), y
        inc PTR_LO
        bne :+
        inc PTR_HI
:
        dex
        bne fill_blue

        ; Tile id 1: 64 bytes of the yellow palette index (pointer continues).
        ldx #TILE_BYTES
        lda #PAL_YELLOW
fill_yellow:
        ldy #$00
        sta (PTR_LO), y
        inc PTR_LO
        bne :+
        inc PTR_HI
:
        dex
        bne fill_yellow
        rts

; ---------------------------------------------------------------------------
; init_tilemap: fill the whole 64x32 tilemap with an alternating pattern of
; tile id 0 / tile id 1. Each row starts on the opposite tile to the row
; above, giving a checkerboard of 8x8 tiles across the visible 40x28 area.
; ---------------------------------------------------------------------------
init_tilemap:
        lda #<TILEMAP_BASE
        sta PTR_LO
        lda #>TILEMAP_BASE
        sta PTR_HI

        lda #TILE_BLUE       ; top-left tile.
        sta ROW_VAL

        lda #TILEMAP_ROWS
        sta ROW_CNT

tm_row_loop:
        lda ROW_VAL
        sta CUR_VAL          ; reset column tile to this row's start tile.

        ldx #TILEMAP_COLS
tm_col_loop:
        lda CUR_VAL
        ldy #$00
        sta (PTR_LO), y

        inc PTR_LO
        bne :+
        inc PTR_HI
:
        lda CUR_VAL          ; toggle 0<->1 for the next column.
        eor #$01
        sta CUR_VAL

        dex
        bne tm_col_loop

        lda ROW_VAL          ; toggle the row's starting tile.
        eor #$01
        sta ROW_VAL

        dec ROW_CNT
        bne tm_row_loop
        rts

; ---------------------------------------------------------------------------
; init_scroll: reset scroll state and PPU scroll registers.
; ---------------------------------------------------------------------------
init_scroll:
        lda #$00
        sta SCROLL_X
        sta SCROLL_Y
        sta SCROLL_X_REG
        sta SCROLL_Y_REG
        rts

; ---------------------------------------------------------------------------
; step_scroll: advance both scroll registers by one pixel. The screen can move
; across the 64x32 tilemap by 192 pixels horizontally and 32 pixels vertically,
; so wrap at the first value past each maximum.
; ---------------------------------------------------------------------------
step_scroll:
        inc SCROLL_X
        lda SCROLL_X
        cmp #SCROLL_X_MAX + 1
        bne :+
        lda #$00
        sta SCROLL_X
:
        lda SCROLL_X
        sta SCROLL_X_REG

        inc SCROLL_Y
        lda SCROLL_Y
        cmp #SCROLL_Y_MAX + 1
        bne :+
        lda #$00
        sta SCROLL_Y
:
        lda SCROLL_Y
        sta SCROLL_Y_REG
        rts

; ---------------------------------------------------------------------------
; Interrupt handlers. RTI is not implemented yet, so these just spin; IRQ is
; masked and no NMI is expected during this test ROM.
; ---------------------------------------------------------------------------
nmi:
irq:
        jmp idle

        .segment "RODATA"

; Null-terminated ASCII banner copied to RAM during reset.
banner:
        .byte "PX PRO BIOS M2", 0

        .segment "VECTORS"

; 6502 vector table:
; $FFFA/$FFFB -> NMI
; $FFFC/$FFFD -> RESET
; $FFFE/$FFFF -> IRQ/BRK
        .word nmi
        .word reset
        .word irq
