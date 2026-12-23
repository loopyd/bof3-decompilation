.section .rodata.assets,"a",@progbits
.include "banks.s"
.balign 4
.equ FONT_GLYPHS_PER_ROW, 32
.equ FONT_ROW_BYTES, FONT_GLYPHS_PER_ROW * 4
.equ FONT_ROWS, (256 - 0x20) / FONT_GLYPHS_PER_ROW * 8
.globl player_font_rows
player_font_rows: .word FONT_ROWS
.globl player_font
player_font: .incbin "font.bin", 0, FONT_ROWS * FONT_ROW_BYTES
.globl player_palette
player_palette: .incbin "palette.bin"
.globl player_logo
player_logo: .incbin "logo.bin"
.section .runtime,"awx",@progbits
.include "runtime.s"
