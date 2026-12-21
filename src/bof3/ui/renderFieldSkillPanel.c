#include "bof3/ui/shop00_internal.h"

/* Panel task root this EMI overlay entry draws. Its prefix repeats the shared
 * panel layout (the two origin halfwords at +0x04 and +0x06); the bytes the
 * record and selection reads use follow it. Only the offsets this body touches
 * are named, and the roles no byte proves stay address anchored. */
typedef struct ShopFieldSkillTask {
  u8 unk_00[4];
  u16 x;        /* +0x04 panel origin column */
  u16 y;        /* +0x06 panel origin row */
  u8 unk_08;    /* +0x08 */
  u8 unk_09;    /* +0x09 */
  u8 unk_0A;    /* +0x0A field-record index selecting the skill list */
  u8 unk_0B;    /* +0x0B row index emitted as a highlighted row */
  u8 unk_0C;    /* +0x0C row index emitted as a highlighted row */
  u8 unk_0D;    /* +0x0D stream selector byte, stepped down by 0x10 */
} ShopFieldSkillTask;

typedef struct ShopFieldSkillRow {
  u8 skills[10];
  u8 unk_0A[0x9A];
} ShopFieldSkillRow;

/* The four 0xC-byte sprite-record streams of this overlay's trailing data blob,
 * each submitted at the panel origin with flag 1: bits 0x02 and 0x01 of task
 * byte +0x0D select the first and second pairs.
 * @source 0x801E5C78 @kind data */
extern const u8 D_801E5C78[];
/* @source 0x801E5C90 @kind data */
extern const u8 D_801E5C90[];
/* @source 0x801E5CA8 @kind data */
extern const u8 D_801E5CA8[];
/* @source 0x801E5CB4 @kind data */
extern const u8 D_801E5CB4[];

/* Icon query of the main executable: the skill entry byte selects the icon
 * byte the row emitter receives.
 * @source 0x801660DC */
extern u32 func_801660DC(u8 arg0);

/* Row emitter of the main executable: the two signed coordinates, the shade,
 * the ability-kind icon byte, the ability-object entry, its cost byte and the
 * row flag.
 * @source 0x801AF930 */
extern void func_801AF930(s16 arg0, s16 arg1, s32 arg2, u8 arg3,
                          const u8* arg4, u8 arg5, s32 arg6);

/* Sprite-record stream emitter of the main executable: the two signed
 * coordinates, the stream blob and the flag byte it carries.
 * @source 0x801AF390 */
extern void drawSpriteRecordTable(s16 arg0, s16 arg1, const u8* arg2, u8 arg3);

/* Sprite emitter of the main executable: it fills one GT quad from the
 * sprite-record table entry the id selects and appends it at slot 1.
 * @source 0x801AF2A0 */
extern void func_801AF2A0(s16 x, s16 y, u8 sprite_id, u8 flags);

/* @source 0x801E1710
 * @behavior Per-record skill list panel of the shop overlay: it paints the
 *           0x92 by 0xA0 inset at (x+3, y+3) through drawFramedTexturedPanel with the
 *           shade 0 and the shared CLUT-bank byte clutBank, takes the ten
 *           skill bytes at offset +0x7A of the 164-byte field record characterRecordTable
 *           selected by the task byte +0x0A, and walks them 13 pixels apart
 *           from the panel origin. A zero entry emits nothing; every other
 *           entry is one ability kind: the icon func_801660DC returns and the
 *           20-byte ability object abilityRecordTable[kind] reach func_801AF930 at
 *           (x+7, y+0x1A or y+0x18). A row whose index matches the +0x0B or
 *           +0x0C byte is emitted twice - a shadow emission at 0x1A with shade
 *           7 and flag 1, then its own emission at 0x18 with shade 2 when it
 *           matches the +0x0C byte and 0 otherwise - while every other row is
 *           emitted once at 0x1A with shade 0 and flag 0. The 164-byte field
 *           record the +0x0A byte selects then supplies its five-glyph name run
 *           through drawEncodedTextAt at (x+0x48 minus 6 times the name length
 *           capped at 5, y+7) with shade 0 and glyph count 5. The two sprite
 *           streams selected by bits 0x02 and 0x01 of task byte +0x0D follow at
 *           the panel origin and at x minus 8 with flag 1, and the byte is then
 *           stepped down by 0x10 while any bit of its high nibble is set and
 *           cleared otherwise. It closes with the border pieces 1 along the top
 *           from x plus 40 to x plus 104, 4 down the left side from y plus 24
 *           to y plus 152, 0x20 at (x+0x88, y+0x18), 0x21 down the right side
 *           from y plus 32 to y plus 144, 5 at (x, y+0xA0), 0x22 at
 *           (x+0x88, y+0x98) and 6 along the bottom from x plus 8 to x plus
 *           128, all with flag 1.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderFieldSkillPanel(PanelTask* task) {
  ShopFieldSkillTask* view;
  u8* base;
  u8* rows;
  u8* record;
  u16 rowY;
  u8 i;
  u32 icon;
  u8* entry;
  u8 shade;
  u32 len;
  s32 xOffset;

  view = (ShopFieldSkillTask*)task;
  base = &clutBank;
  drawFramedTexturedPanel((u16)(view->x + 3), (u16)(view->y + 3), 0x92, 0xA0, 0,
                base[0]);
  rows = (u8*)((ShopFieldSkillRow*)(&clutBank + 0x90) + view->unk_0A);
  rowY = view->y;
  i = 0;
  do {
    if (*rows != 0) {
      icon = func_801660DC(*rows);
      shade = (i == view->unk_0C) ? 2 : 0;
      entry = (u8*)&abilityObjects[*rows];
      if (i == view->unk_0B || i == view->unk_0C) {
        func_801AF930((s16)(view->x + 7), (s16)(rowY + 0x1A), 7, (u8)icon,
                      entry, entry[0xE], 1);
        func_801AF930((s16)(view->x + 7), (s16)(rowY + 0x18), shade, (u8)icon,
                      entry, entry[0xE], 0);
      } else {
        func_801AF930((s16)(view->x + 7), (s16)(rowY + 0x1A), 0, (u8)icon,
                      entry, entry[0xE], 0);
      }
    }
    i++;
    rowY += 0xD;
    rows++;
  } while ((u8)i < 0xA);

  record = characterRecordTable + view->unk_0A * 164;
  len = func_801AF20C(record);
  if ((u8)len >= 6) {
    len = 5;
  }
  xOffset = (s32)((u8)len * 6) - 0x48;
  drawEncodedTextAt((s16)(view->x - xOffset), (s16)(view->y + 7), 0, 5,
                (u32)record);

  drawSpriteRecordTable((s16)view->x, (s16)view->y,
                (view->unk_0D & 2) ? D_801E5C90 : D_801E5C78, 1);
  drawSpriteRecordTable((s16)(view->x - 8), (s16)view->y,
                (view->unk_0D & 1) ? D_801E5CB4 : D_801E5CA8, 1);

  if ((view->unk_0D & 0xF0) == 0) {
    view->unk_0D = 0;
  } else {
    view->unk_0D = view->unk_0D - 0x10;
  }

  i = 0;
  do {
    func_801AF2A0((s16)(view->x + (i + 5) * 8), (s16)view->y, 1, 1);
    i++;
  } while (i < 9);

  i = 0;
  do {
    func_801AF2A0((s16)view->x, (s16)(view->y + (i + 3) * 8), 4, 1);
    i++;
  } while (i < 0x11);

  func_801AF2A0((s16)(view->x + 0x88), (s16)(view->y + 0x18), 0x20, 1);
  i = 0;
  do {
    func_801AF2A0((s16)(view->x + 0x88), (s16)(view->y + (i + 4) * 8), 0x21,
                  1);
    i++;
  } while (i < 0xF);

  func_801AF2A0((s16)view->x, (s16)(view->y + 0xA0), 5, 1);
  func_801AF2A0((s16)(view->x + 0x88), (s16)(view->y + 0x98), 0x22, 1);

  i = 0;
  do {
    func_801AF2A0((s16)(view->x + (i + 1) * 8), (s16)(view->y + 0xA0), 6, 1);
    i++;
  } while (i < 0x10);
}
