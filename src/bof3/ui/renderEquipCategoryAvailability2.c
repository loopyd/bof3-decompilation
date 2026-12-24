#include "bof3/ui/shop00_internal.h"

/* Panel task root this EMI overlay entry draws. Its prefix repeats the shared
 * panel layout (the two origin halfwords at +0x04 and +0x06); the six bytes the
 * entry walk reads follow it, and the two halfwords that close the run carry
 * the stream selector and the row window. Only the offsets this body touches
 * are named, and the roles no byte proves stay address anchored. */
typedef struct ShopEquipCategoryAvailabilityTask {
  u8 unk_00[4];
  u16 x;         /* +0x04 panel origin column */
  u16 y;         /* +0x06 panel origin row */
  u8 unk_08;     /* +0x08 selector handed to the availability test */
  u8 unk_09;     /* +0x09 shade selector byte of the three inset paints */
  u8 unk_0A;     /* +0x0A equipment category, indexing both entry lists */
  u8 unk_0B;     /* +0x0B selected entry index and row-window first index */
  u8 unk_0C;     /* +0x0C row index emitted as a highlighted row */
  u8 unk_0D;     /* +0x0D row index emitted as a highlighted row */
  u8 unk_0E[2];  /* +0x0E */
  u16 unk_10;    /* +0x10 stream selector halfword, stepped down by 0x10 */
  u16 unk_12;    /* +0x12 row-window halfword the row-window query reads */
} ShopEquipCategoryAvailabilityTask;

/* The two parallel equipment lists of the main executable, selected by the
 * category byte: equipmentCategoryIdsTable carries the entry ids the row walk emits and
 * equipmentCategoryMarksTable the byte drawn beside each id. Both are work RAM of the main
 * executable and hold no initialized word in the image.
 * @source 0x801C893C @kind table */
extern u8* equipmentCategoryIdsTable[];
/* @source 0x801C8950 @kind table */
extern u8* equipmentCategoryMarksTable[];

/* The counter format of this overlay's leading data blob at payload byte 0x220:
 * the run "%3d/%3d", filled with the category's entry count and its capacity.
 * @source 0x801D0E20 @kind data */
extern const char D_801D0E20[];

/* Caption table of this overlay's trailing blob, indexed by the category byte:
 * its five entries point at the runs ITEM, WEAPON, ARMOR, OPTION and VITAL that
 * sit just ahead of the sprite-record streams. The selected run is measured
 * with func_801AF20C and drawn right-aligned inside the panel.
 * @source 0x801E5B48 @kind table */
extern const u8* D_801E5B48[];

/* The four 0xC-byte sprite-record streams of the same blob, each submitted at
 * the panel origin with the flag 1: the first pair is selected by bit 0x02 of
 * the task halfword at +0x10 and the second pair by bit 0x01.
 * @source 0x801E5638 @kind data */
extern const u8 D_801E5638[];
/* @source 0x801E5650 @kind data */
extern const u8 D_801E5650[];
/* @source 0x801E5644 @kind data */
extern const u8 D_801E5644[];
/* @source 0x801E565C @kind data */
extern const u8 D_801E565C[];

/* Row-window query of the main executable: the task byte pointer, the two
 * stack bytes it fills and the row-window halfword pointer.
 * @source 0x801AFD10 */
extern u32 func_801AFD10(u8* arg0, u8* arg1, u8* arg2, u16* arg3);

/* Usability test of the main executable: selector, character record byte,
 * category and entry id.
 * @source 0x801AF494 */
extern u32 func_801AF494(s32 arg0, u8 arg1, u8 arg2, u8 arg3);

/* Row emitter of the main executable: two signed coordinates, shade, category,
 * entry id, parallel byte and row flag.
 * @source 0x801AF800 */
extern void func_801AF800(s16 arg0, s16 arg1, s32 arg2, s32 arg3, u8 arg4,
                          u8 arg5, s32 arg6);

/* Sprite-record stream emitter of the main executable: the two signed
 * coordinates, the stream blob and the flag byte it carries.
 * @source 0x801AF390 */
extern void drawSpriteRecordTable(s16 arg0, s16 arg1, const u8* arg2, u8 arg3);

/* Sprite emitter of the main executable: it fills one GT quad from the
 * sprite-record table entry the id selects and appends it at slot 1.
 * @source 0x801AF2A0 */
extern void func_801AF2A0(s16 x, s16 y, u8 sprite_id, u8 flags);

/* Category entry counter of the main executable; only its low byte reaches the
 * sprintf call.
 * @source 0x80166438 */
extern u8 func_80166438(u32 index);

/* Inset grid painter of the main executable: the entry list, the row-window
 * byte, the two signed coordinates and the grid parameters.
 * @source 0x801AFA1C */
extern void func_801AFA1C(const u8* arg0, u8 arg1, s16 arg2, s16 arg3,
                          s32 arg4, s32 arg5, s32 arg6);

extern int sprintf(char* buffer, const char* format, ...);

/* @source 0x801DC6FC
 * @behavior Equipment category availability panel of the shop overlay: it
 *           paints the 0x99 by 0x9A inset at (x plus 3, y plus 3) through
 *           drawFramedTexturedPanel with the +0x09 byte as the shade and the shared
 *           CLUT-bank byte clutBank, asks func_801AFD10 for the row window
 *           with the +0x0B byte, the two stack bytes and the +0x12 halfword,
 *           and offsets both equipment lists equipmentCategoryIdsTable and equipmentCategoryMarksTable of the
 *           +0x0A category by that answer. The returned visible row count plus
 *           nine rows are emitted 13 pixels apart from y plus the signed byte
 *           the query returned. A zero entry emits nothing. Every other entry
 *           is tested once: when the +0x09 byte is zero, func_801AF494 with the
 *           +0x08 byte, the character record
 *           fieldRecordIndexTable[D_80144F5A[(s8)shopWorkBlockState[0]]] and the category marks
 *           the entry unavailable when it answers zero; a nonzero +0x09 byte
 *           marks it unavailable outright. An unavailable entry takes the shade
 *           7 and the row flag 1, an available one the shade 0 and the flag 0,
 *           and the shade becomes 2 when the +0x0B byte plus the walk index
 *           meets the +0x0D byte plus the window offset, where that offset is
 *           zero when bits 4 and up of the signed +0x12 halfword are 0xF and
 *           the visible row count otherwise. Each row carries the category byte
 *           and the entry id, and the byte drawn beside it is 1 for category 4
 *           and the parallel byte of equipmentCategoryMarksTable otherwise. An entry the +0x0D
 *           or the +0x0C byte selects is emitted twice, once at 0x1A below the
 *           row origin with shade 7 and row flag 1 when its shade is not
 *           already 7, and once at 0x18 below it with its own shade and flag;
 *           every other entry is emitted once at 0x1A with its own shade and
 *           flag. The 0x99 by 0x14 strip at (x plus 3, y plus 3) and the 0x99
 *           by 8 strip at (x plus 3, y plus 0x92) follow with the same shade and
 *           CLUT byte, then the caption D_801E5B48[+0x0A] is right-aligned
 *           through func_801AF20C and drawn at (x plus 0x4E minus 4 times its
 *           length, y plus 7) with the shade 7 or 0 by the +0x09 byte and the
 *           glyph width 0x10. The counter func_80166438 answers for the
 *           category is formatted through sprintf into the shared buffer
 *           D_80145AD4 with the format "%3d/%3d" and the capacity 0x20 for
 *           category 4 and 0x80 otherwise, and drawn through drawGlyphString at
 *           (x plus 0x55, y plus 0x92) with the shade 7 or 0 by the +0x09
 *           byte. The two sprite streams
 *           D_801E5650 or D_801E5638 and D_801E565C or D_801E5644 follow at the
 *           panel origin with flag 1, selected by bits 0x02 and 0x01 of the
 *           +0x10 halfword, which the body steps down by 0x10 while any bit of
 *           its high nibble is set and clears otherwise. It closes with the
 *           border pieces 1 along the top from x plus 40 to x plus 112, 4 down
 *           the left side from y plus 24 to y plus 136, 0x16 at (x plus 0x90,
 *           y plus 0x18), 0x17 down the right side from y plus 40 to y plus
 *           128, 0x18 at (x plus 0x90, y plus 0x88), 0x19 at (x, y plus 0x90),
 *           0x1A along the bottom from x plus 8 to x plus 72, 0x1B at (x plus
 *           0x50, y plus 0x90), 0x1C from x plus 0x58 to x plus 0x80, 0x1D at
 *           (x plus 0x88, y plus 0x90), and the two corner pieces 0x32 at
 *           (x plus 8, y) and 0x33 at (x plus 0x90, y) only for category 4, all
 *           with flag 1, before the entry list equipmentCategoryIdsTable[+0x0A], the +0x0B
 *           byte, the two coordinates (x plus 0x90, y plus 0x18) and the grid
 *           parameters 9, 0x20 or 0x80 and 0x74 reach func_801AFA1C.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderEquipCategoryAvailability(PanelTask* task) {
  ShopEquipCategoryAvailabilityTask* view;
  u8* rows;
  u8* marks;
  u8 row;
  u8 rowCount;
  u16 rowY;
  u32 offset;
  u8 i;
  u8 unavailable;
  u32 grey;
  u8 shade;
  u8 sel;
  u8 pair;
  u32 len;
  const u8** caption;
  u16 rowTop;
  u8* bank;

  view = (ShopEquipCategoryAvailabilityTask*)task;
  drawFramedTexturedPanel((u16)(view->x + 3), (u16)(view->y + 3), 0x99, 0x9A,
                view->unk_09, clutBank);
  offset = (u8)func_801AFD10(&view->unk_0B, &row, &rowCount,
                             &view->unk_12);
  rows = equipmentCategoryIdsTable[view->unk_0A] + offset;
  marks = equipmentCategoryMarksTable[view->unk_0A] + offset;
  rowY = view->y + (s8)row;
  i = 0;
  while ((u8)i < rowCount + 9) {
    if (*rows != 0) {
      unavailable = 0;
      if (view->unk_09 != 0 ||
          (u8)func_801AF494(view->unk_08,
                            fieldRecordIndexTable[D_80144F5A[(s8)shopWorkBlockState[0]]],
                            view->unk_0A, *rows) == 0) {
        unavailable = 1;
      }
      grey = unavailable;
      shade = (0 - grey) & 7;
      sel = ((s16)view->unk_12 >> 4) == 0xF ? 0 : rowCount;
      if (view->unk_0B + (u8)i == view->unk_0D + (u8)sel) {
        shade = 2;
      }
      pair = view->unk_0A == 4 ? 1 : *marks;
      if (view->unk_0B + (u8)i == view->unk_0D + (u8)sel ||
          view->unk_0B + (u8)i == view->unk_0C + (u8)sel) {
        if (shade != 7) {
          rowTop = rowY + 0x1A;
          func_801AF800((s16)(view->x + 7), (s16)rowTop, 7, view->unk_0A,
                        *rows, pair, 1);
        }
        rowTop = rowY + 0x18;
        func_801AF800((s16)(view->x + 7), (s16)rowTop, shade, view->unk_0A,
                      *rows, pair, grey);
      } else {
        rowTop = rowY + 0x1A;
        func_801AF800((s16)(view->x + 7), (s16)rowTop, shade, view->unk_0A,
                      *rows, pair, grey);
      }
    }
    rows++;
    marks++;
    rowY += 0xD;
    i++;
  }

  bank = &clutBank;
  drawFramedTexturedPanel((u16)(view->x + 3), (u16)(view->y + 3), 0x99, 0x14,
                view->unk_09, *bank);
  drawFramedTexturedPanel((u16)(view->x + 3), (u16)(view->y + 0x92), 0x99, 8,
                view->unk_09, *bank);

  caption = &D_801E5B48[view->unk_0A];
  len = (u8)func_801AF20C(*caption);
  drawEncodedTextAt((s16)(view->x - (len * 4 - 0x4E)), (s16)(view->y + 7),
                (view->unk_09 != 0) ? 7 : 0, 0x10,
                (u32)*caption);
  sprintf((char*)D_80145AD4, D_801D0E20, (u8)func_80166438(view->unk_0A),
          view->unk_0A != 4 ? 0x80 : 0x20);
  drawGlyphString((s16)(view->x + 0x55), (s16)(view->y + 0x92),
                (view->unk_09 != 0) ? 7 : 0, D_80145AD4);

  drawSpriteRecordTable((s16)view->x, (s16)view->y,
                (view->unk_10 & 2) ? D_801E5650 : D_801E5638, 1);
  drawSpriteRecordTable((s16)view->x, (s16)view->y,
                (view->unk_10 & 1) ? D_801E565C : D_801E5644, 1);

  if (!(view->unk_10 & 0xF0)) {
    view->unk_10 = 0;
  } else {
    view->unk_10 = view->unk_10 - 0x10;
  }

  i = 0;
  do {
    func_801AF2A0((s16)(view->x + (i + 5) * 8), (s16)view->y, 1, 1);
    i++;
  } while (i < 0xA);

  i = 0;
  do {
    func_801AF2A0((s16)view->x, (s16)(view->y + (i + 3) * 8), 4, 1);
    i++;
  } while (i < 0xF);

  func_801AF2A0((s16)(view->x + 0x90), (s16)(view->y + 0x18), 0x16, 1);
  i = 0;
  do {
    func_801AF2A0((s16)(view->x + 0x90), (s16)(view->y + (i + 5) * 8), 0x17,
                  1);
    i++;
  } while (i < 0xC);

  func_801AF2A0((s16)(view->x + 0x90), (s16)(view->y + 0x88), 0x18, 1);
  func_801AF2A0((s16)view->x, (s16)(view->y + 0x90), 0x19, 1);
  i = 0;
  do {
    func_801AF2A0((s16)(view->x + (i + 1) * 8), (s16)(view->y + 0x90), 0x1A,
                  1);
    i++;
  } while (i < 9);

  func_801AF2A0((s16)(view->x + 0x50), (s16)(view->y + 0x90), 0x1B, 1);
  i = 0;
  do {
    func_801AF2A0((s16)(view->x + (i + 0xB) * 8), (s16)(view->y + 0x90), 0x1C,
                  1);
    i++;
  } while (i < 6);
  func_801AF2A0((s16)(view->x + 0x88), (s16)(view->y + 0x90), 0x1D, 1);
  if (view->unk_0A == 4) {
    func_801AF2A0((s16)(view->x + 8), (s16)view->y, 0x32, 1);
    func_801AF2A0((s16)(view->x + 0x90), (s16)view->y, 0x33, 1);
  }

  func_801AFA1C(equipmentCategoryIdsTable[view->unk_0A], view->unk_0B,
                (s16)(view->x + 0x90), (s16)(view->y + 0x18), 9,
                view->unk_0A != 4 ? 0x80 : 0x20, 0x74);
}
