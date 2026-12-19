#include "bof3/ui/shop00_internal.h"

/* Formats of this payload's leading data blob: the level row "%3d" at payload
 * byte 0xE4, the current value of a cur/max pair "%3d/   " at byte 0xE8 and the
 * maximum value "   /%3d" at byte 0xF0, the latter two drawn at one origin so
 * they overlay into a single row.
 * @source 0x801D0CE4 @kind data */
extern const char D_801D0CE4[];
/* @source 0x801D0CE8 @kind data */
extern const char D_801D0CE8[];
/* @source 0x801D0CF0 @kind data */
extern const char D_801D0CF0[];

/* Sprite-record stream of this payload's trailing data blob, submitted at the
 * panel origin with the flag byte 0.
 * @source 0x801E547C @kind data */
extern const u8 D_801E547C[];

/* Status-name strings of this payload's trailing data blob: the run starting
 * "Pois" and the run starting "Conf" are the two status markers.
 * @source 0x801E5814 @kind data */
extern const u8 D_801E5814[];
/* @source 0x801E581C @kind data */
extern const u8 D_801E581C[];

/* Shop icon wrapper of this EMI (src/bof3/ui/mapShopIconKind.c): substitutes
 * the kind 0xB for kind 4 in one save-state case and forwards the four
 * arguments to the shop icon sprite emitter.
 * @source 0x801D910C */
extern void mapShopIconKind(u16 arg0, u16 arg1, u8 arg2, u8 arg3);

/* Status-marker drawer of the main executable: the two signed coordinates, the
 * shade, the width and the marker string.
 * @source 0x8014FC90 */
extern void drawStyledTextRun(s16 arg0, s16 arg1, s32 arg2, u32 arg3,
                          const u8* arg4);

/* Sprite-record stream emitter of the main executable: the two signed
 * coordinates, the stream blob and the flag byte it carries.
 * @source 0x801AF390 */
extern void drawSpriteRecordTable(s16 arg0, s16 arg1, const u8* arg2, u8 arg3);

/* Portrait emitter of this overlay, still an asm row of this target: the two
 * zero-extended coordinates, the record index, the record level byte and the
 * record word at +8.
 * @source 0x801DA1D8 */
extern void func_801DA1D8(u16 arg0, u16 arg1, u32 arg2, u32 arg3, u32 arg4);

extern int sprintf(char* buffer, const char* format, ...);

/* Word and halfword views of the 0x0C status pair of the 164-byte party records
 * at 0x80144968: the two-marker test reads the whole word and the marker and
 * low-value bit tests read the halfword. */
typedef union ShopPartyStatus {
  u32 word;
  u16 half;
} ShopPartyStatus;

/* One 164-byte entry of the shared party-record table selected by the index
 * byte; only the fields this body consumes are named. */
typedef struct ShopPartyStatusRecord {
  u8 name[5];          /* +0x00 five glyph codes of the name run */
  u8 icon;             /* +0x05 icon kind handed to the sprite emitter */
  u8 level;            /* +0x06 level byte formatted "%3d" */
  u8 unk_07;           /* +0x07 */
  u32 unk_08;          /* +0x08 word handed to the portrait emitter */
  ShopPartyStatus status; /* +0x0C */
  u8 unk_10[4];        /* +0x10 */
  u16 hp;              /* +0x14 current HP */
  u16 mp;              /* +0x16 current MP */
  u8 unk_18[2];        /* +0x18 */
  u8 marker;           /* +0x1A nonzero brightens the maximum HP row */
  u8 unk_1B;           /* +0x1B */
  u16 hpLimit;         /* +0x1C maximum HP */
  u16 mpLimit;         /* +0x1E maximum MP */
  u8 unk_20[0x84];     /* record tail, stride is 0xA4 */
} ShopPartyStatusRecord;

/* @source 0x801D826C
 * @behavior Party-member status box of the shop overlay: it fills the 0x7D by
 *           0x30 inset rectangle at (x+3, y+3) through drawFramedTexturedPanel with the
 *           panel flag as its shade and the CLUT-bank byte clutBank, then
 *           selects the 164-byte party record characterRecordTable[index], the byte 0x16
 *           past that CLUT cell, and draws that member: the record icon kind
 *           through mapShopIconKind, whose mode is 1 for a flagged box and
 *           otherwise bit 1 of the status halfword at +0x0C shifted down by
 *           six; the five name glyph codes of the record head through
 *           drawEncodedTextAt at (x+0x14, y+3) aligned to the row shade; the level
 *           byte through sprintf with "%3d" at (x+0x16, y+0x17); the status
 *           marker through drawStyledTextRun at (x+0x2E, y+0x17), which is the
 *           "Pois" run D_801E5814 when both status bits 0x80 and 0x20 are set
 *           and the shared word D_80143E6C carries bit 0x20, or when bit 0x80
 *           alone is set, the "Conf" run D_801E581C when that shared word is
 *           clear or when bit 0x20 alone is set, and nothing when none of those
 *           hold; the two cur/max rows of HP ("%3d/   " then "   /%3d" at
 *           y+0x1F) and of MP (the same pair at y+0x27), each formatted from
 *           the record halfwords 0x14 and 0x1C and 0x16 and 0x1E and drawn with
 *           the row shade 7 for a flagged box and otherwise 4 or 2 or 0. Before
 *           the HP rows it rewrites status bit 0x2000 from the low-HP test, set
 *           when the current HP is below a quarter of the maximum and cleared
 *           otherwise, and it takes the 4 shade from that stored bit while the 2
 *           shade comes from a current HP below two and, on the MP row, from a
 *           below-a-quarter maximum and from a current MP of zero. It closes
 *           with the sprite stream D_801E547C submitted at the panel origin
 *           with the flag byte 0 and the portrait emitter func_801DA1D8 at
 *           (x+0x14, y+0x12) for the record index, its level byte and its word
 *           at +8. The body is the same statement order as the SHISU
 *           renderPartyMemberBox body with this payload's literals.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderPartyMemberBox(u16 x, u16 y, u8 index, u8 flag, u8 arg4) {
  u8* base;
  ShopPartyStatusRecord* record;
  u8 align;
  s16 textX;
  s16 textY;

  align = flag ? 7 : 0;
  base = &clutBank;
  drawFramedTexturedPanel((u16)(x + 3), (u16)(y + 3), 0x7D, 0x30, flag, base[0]);
  record = (ShopPartyStatusRecord*)(&clutBank + 0x16) + index;
  mapShopIconKind((u16)(x + 0x56), (u16)(y + 2), record->icon,
                  flag ? 1 : (u8)((record->status.half >> 6) & 2));
  drawEncodedTextAt((s16)(x + 0x14), (s16)(y + 3), align, 5, (u32)record);
  sprintf((char*)D_80145AD4, D_801D0CE4, record->level);
  drawGlyphString((s16)(x + 0x16), (s16)(y + 0x17), align, D_80145AD4);

  if ((record->status.word & 0xA0) == 0xA0) {
    if (D_80143E6C & 0x20) {
      drawStyledTextRun((s16)(x + 0x2E), (s16)(y + 0x17), align ? align : 1, 0x10,
                    D_801E5814);
    } else {
      drawStyledTextRun((s16)(x + 0x2E), (s16)(y + 0x17), align ? align : 1, 0x10,
                    D_801E581C);
    }
  } else if (record->status.half & 0x80) {
    drawStyledTextRun((s16)(x + 0x2E), (s16)(y + 0x17), align ? align : 1, 0x10,
                  D_801E5814);
  } else if (record->status.half & 0x20) {
    drawStyledTextRun((s16)(x + 0x2E), (s16)(y + 0x17), align ? align : 1, 0x10,
                  D_801E581C);
  }

  if (record->hp < (record->hpLimit >> 2)) {
    record->status.half |= 0x2000;
  } else {
    record->status.half &= 0xDFFF;
  }

  if (!flag) {
    if (record->status.half & 0x2000) {
      align = 4;
    }
    if (record->hp < 2) {
      align = 2;
    }
  } else {
    align = 7;
  }
  sprintf((char*)D_80145AD4, D_801D0CE8, record->hp);
  drawGlyphString((s16)(x + 0x16), (s16)(y + 0x1F), align, D_80145AD4);

  if (!flag) {
    align = record->marker ? 4 : 0;
  } else {
    align = 7;
  }
  sprintf((char*)D_80145AD4, D_801D0CF0, record->hpLimit);
  drawGlyphString((s16)(x + 0x16), (s16)(y + 0x1F), align, D_80145AD4);

  align = flag ? 7 : 0;
  if (!flag) {
    if (record->mp < (record->mpLimit >> 2)) {
      align = 4;
    }
    if (record->mp == 0) {
      align = 2;
    }
  } else {
    align = 7;
  }
  sprintf((char*)D_80145AD4, D_801D0CE8, record->mp);
  textX = (s16)(x + 0x16);
  textY = (s16)(y + 0x27);
  drawGlyphString(textX, textY, align, D_80145AD4);

  align = flag ? 7 : 0;
  sprintf((char*)D_80145AD4, D_801D0CF0, record->mpLimit);
  drawGlyphString(textX, textY, align, D_80145AD4);

  drawSpriteRecordTable((s16)x, (s16)y, D_801E547C, 0);
  func_801DA1D8((u16)(x + 0x14), (u16)(y + 0x12), index, record->level,
                record->unk_08);
}
