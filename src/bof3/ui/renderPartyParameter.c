#include "bof3/bof3.h"

/* Shared party-record table of the main executable. This body reads its byte 0
 * as the CLUT-bank argument of the inset painter and forms the selected record
 * 0x16 bytes past that byte, so the leading byte is the only cell named here.
 * @source 0x80144952 @kind data */
extern u8 clutBank;

/* Shared sprintf work buffer of the main executable, outside this EMI payload:
 * each formatted value row is written here and then handed to the line-text
 * drawer as the buffer address.
 * @source 0x80145AD4 @kind data */
extern u8 D_80145AD4[];

/* Value format of this overlay's leading data blob, at payload byte 0x20: the
 * three-character decimal field "%3d" that all four value rows use.
 * @source 0x801D0C20 @kind data */
extern const char saveNameFormatStrings[];

/* Caption rows of this overlay's trailing data blob, the four four-byte runs
 * starting "Pwr", "Def", "Int" and "Agl" at payload bytes 0x7F28, 0x7F2C,
 * 0x7F30 and 0x7F34: each labels one value row of the attribute grid.
 * @source 0x801D8B28 @kind data */
extern const u8 D_801D8B28[];
/* @source 0x801D8B2C @kind data */
extern const u8 D_801D8B2C[];
/* @source 0x801D8B30 @kind data */
extern const u8 D_801D8B30[];
/* @source 0x801D8B34 @kind data */
extern const u8 D_801D8B34[];

/* Sprite-record streams of this overlay's trailing data blob, at payload bytes
 * 0x7C10, 0x7C3C and 0x7C48: the panel backing submitted once at the panel
 * origin, the sixteen-cell row submitted once per cell at x + cell*8 and the
 * closing overlay submitted once at the panel origin. All three carry the flag
 * byte 0.
 * @source 0x801D8810 @kind data */
extern const u8 D_801D8810[];
/* @source 0x801D883C @kind data */
extern const u8 D_801D883C[];
/* @source 0x801D8848 @kind data */
extern const u8 D_801D8848[];

/* Inset rectangle painter of the main executable: the two coordinates, the
 * width, the height, the shade and the CLUT-bank byte. Both coordinates arrive
 * zero-extended here, so those are the call-site widths.
 * @source 0x801AE3F0 @kind function */
extern void drawFramedTexturedPanel(u16 arg0, u16 arg1, u32 arg2, u32 arg3, u32 arg4,
                          u8 arg5);

/* Text submitter of the main executable: the pen origin, the alignment, the
 * mask 0xFF this body passes and the glyph-code row it queues.
 * @source 0x8014F800 @kind function */
extern void drawEncodedTextAt(s16 arg0, s16 arg1, s32 arg2, u32 arg3, u32 arg4);

/* Line-text drawer of the main executable: the two signed coordinates, the
 * palette shade and the string it draws.
 * @source 0x80150098 @kind function */
extern void drawGlyphString(s16 arg0, s16 arg1, u32 arg2, const u8* arg3);

/* Sprite-record stream emitter of the main executable: the two signed
 * coordinates, the stream blob and the flag byte it carries.
 * @source 0x801AF390 @kind function */
extern void drawSpriteRecordTable(s16 arg0, s16 arg1, const u8* arg2, u8 arg3);

/* Text handle query of the main executable: returns the handle the identifier
 * selects, which this body hands on as the text argument of drawEncodedTextAt or
 * of func_8016620C.
 * @source 0x801502D0 @kind function */
extern u32 resolveTextHandle(u32 arg0);

/* Glyph-run attribute writer of the main executable: the two constants 0 and 8
 * this body passes, then the handle resolveTextHandle returns for the badge byte.
 * @source 0x8016620C */
extern void func_8016620C(u32 arg0, u32 arg1, u32 arg2);

extern int sprintf(char* buffer, const char* format, ...);

/* One 164-byte entry of the shared party-record table selected by the index
 * byte; only the fields this body consumes are named. The four attribute
 * halfwords land in the grid in the caption order Pwr, Def, Int, Agl.
 */
typedef struct BateParameterPanelRecord {
  u8 unk_00[0x1B];  /* +0x00 */
  u8 badge;         /* +0x1B drawn as a badge unless it reads 0xFF */
  u16 unk_1C;       /* +0x1C */
  u16 unk_1E;       /* +0x1E */
  u16 power;        /* +0x20 formatted "%3d" beside the "Pwr" caption */
  u16 defense;      /* +0x22 beside "Def" */
  u16 agility;      /* +0x24 beside "Agl" */
  u16 intelligence; /* +0x26 beside "Int" */
  u8 unk_28[0x7C];  /* record tail, stride is 0xA4 */
} BateParameterPanelRecord;

/* @source 0x801D2C2C
 * @behavior Parameter panel of the BATE overlay: it fills the 0x94 by 0x2D
 *   inset rectangle at (x+5, y+3) through drawFramedTexturedPanel with the shade 0 and
 *   the CLUT-bank byte clutBank[0], then selects the 164-byte party record
 *   0x16 bytes past that byte and fills a two-by-two attribute grid of it. The
 *   captions "Pwr", "Def", "Int" and "Agl" of D_801D8B28, D_801D8B2C,
 *   D_801D8B30 and D_801D8B34 are submitted through drawEncodedTextAt at (x+0xB,
 *   y+8), (x+0xB, y+0x15), (x+0x53, y+8) and (x+0x53, y+0x15) with the mask
 *   0xFF, and the halfword each labels is formatted with "%3d" into the shared
 *   buffer D_80145AD4 and drawn through drawGlyphString at (x+0x30, y+0xA),
 *   (x+0x30, y+0x17), (x+0x78, y+0xA) and (x+0x78, y+0x17) with the shade 0.
 *   When the low byte of the record badge byte 0x1B does not read 0xFF it
 *   hands the handle resolveTextHandle returns for that byte plus 0x111 to
 *   func_8016620C with the constants 0 and 8, and draws the handle
 *   resolveTextHandle returns for 0x34 at (x+0xB, y+0x22) with the mask 0xFF. It
 *   closes with the sprite stream D_801D8810 at the panel origin, the stream
 *   D_801D883C once per each of the sixteen cells at x + cell*8, and the
 *   stream D_801D8848 at the panel origin, all through drawSpriteRecordTable with the
 *   flag byte 0. Nothing is returned and the 0x48-byte frame keeps $s0
 *   through $s7 and $fp beside $ra across the calls, spilling the label column
 *   x+0xB to 0x18($sp). The badge byte is captured in a halfword local, so the
 *   original tests it through a byte conversion that the compiler materialises
 *   as a mask and keeps the unmasked load for the handle argument. No jal and
 *   no word of this payload names the span, so its three arguments have the
 *   roles their uses give them: a caller outside the payload invokes it. One
 *   payload cmp proved these 0x338 bytes equal the parameter-panel span at
 *   0x801D3BD4 in emi/etc/shisu/00 and the copy at 0x801D1444 in
 *   emi/etc/sisyou/00 apart from eleven and eighteen words respectively - the
 *   addiu halves of the four caption addresses, of the four format addresses
 *   and of the three stream addresses, each of which binds this payload's own
 *   blob - while every lui and relative branch stays equal, so this is one
 *   body carrying this overlay's own bindings. Both copies were still partial
 *   lifts when this span was transcribed, so they supplied shape only.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderPartyParameter(u16 x, u16 y, u8 index) {
  u8* base;
  u8* table;
  s32 offset;
  BateParameterPanelRecord* record;
  u8 i;
  u16 badge;

  base = &clutBank;
  drawFramedTexturedPanel((u16)(x + 5), (u16)(y + 3), 0x94, 0x2D, 0, base[0]);

  /* The record table starts 0x16 bytes above the shared record base. The
   * scaled byte offset is bound first, so the table base keeps its own
   * register and the header offset folds into it in place rather than into the
   * scaled index. */
  offset = index * sizeof(BateParameterPanelRecord);
  table = base + 0x16;
  record = (BateParameterPanelRecord*)(table + offset);

  drawEncodedTextAt((s16)(x + 0xB), (s16)(y + 8), 0, 0xFF, (u32)D_801D8B28);
  sprintf((char*)D_80145AD4, saveNameFormatStrings, record->power);
  drawGlyphString((s16)(x + 0x30), (s16)(y + 0xA), 0, D_80145AD4);

  drawEncodedTextAt((s16)(x + 0xB), (s16)(y + 0x15), 0, 0xFF, (u32)D_801D8B2C);
  sprintf((char*)D_80145AD4, saveNameFormatStrings, record->defense);
  drawGlyphString((s16)(x + 0x30), (s16)(y + 0x17), 0, D_80145AD4);

  drawEncodedTextAt((s16)(x + 0x53), (s16)(y + 8), 0, 0xFF, (u32)D_801D8B30);
  sprintf((char*)D_80145AD4, saveNameFormatStrings, record->intelligence);
  drawGlyphString((s16)(x + 0x78), (s16)(y + 0xA), 0, D_80145AD4);

  drawEncodedTextAt((s16)(x + 0x53), (s16)(y + 0x15), 0, 0xFF, (u32)D_801D8B34);
  sprintf((char*)D_80145AD4, saveNameFormatStrings, record->agility);
  drawGlyphString((s16)(x + 0x78), (s16)(y + 0x17), 0, D_80145AD4);

  badge = record->badge;
  if ((u8)badge != 0xFF) {
    func_8016620C(0, 8, resolveTextHandle(badge + 0x111));
    drawEncodedTextAt((s16)(x + 0xB), (s16)(y + 0x22), 0, 0xFF,
                  resolveTextHandle(0x34));
  }

  drawSpriteRecordTable((s16)x, (s16)y, D_801D8810, 0);

  for (i = 0; i < 16; i++) {
    drawSpriteRecordTable((s16)(x + i * 8), (s16)y, D_801D883C, 0);
  }

  drawSpriteRecordTable((s16)x, (s16)y, D_801D8848, 0);
}
