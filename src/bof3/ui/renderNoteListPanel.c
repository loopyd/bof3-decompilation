#include "bof3/ui/shop00_internal.h"

/* Panel task root this EMI overlay entry draws. Its prefix repeats the shared
 * panel layout (the two origin halfwords at +0x04 and +0x06); the bytes the
 * entry walk and the strip paints read follow it, and the byte at +0x0D is the
 * low byte of the row-window halfword the query updates. Only the offsets this
 * body touches are named, and the roles no byte proves stay address anchored. */
typedef struct ShopNoteListTask {
  u8 unk_00[4];
  u16 x;        /* +0x04 panel origin column */
  u16 y;        /* +0x06 panel origin row */
  u8 unk_08;    /* +0x08 */
  u8 unk_09;    /* +0x09 shade selector byte of the two strip paints */
  u8 unk_0A;    /* +0x0A selected note index and row-window first index */
  u8 unk_0B;    /* +0x0B row index emitted as a highlighted row */
  u8 unk_0C;    /* +0x0C row index emitted as a highlighted row */
  u8 unk_0D;    /* +0x0D low byte of the row-window halfword */
  u8 unk_0E;    /* +0x0E high byte of the row-window halfword */
} ShopNoteListTask;

/* Format of this overlay's leading data blob at payload byte 0x27C: the run
 * "%3d/%3d", filled with the note counter and the fixed bound 0x80.
 * @source 0x801D0E7C @kind data */
extern const char D_801D0E7C[];

/* Caption string of this overlay's trailing data blob, the run "NOTE" that the
 * body measures with func_801AF20C and draws right-aligned inside the panel.
 * @source 0x801E5D1C @kind data */
extern const u8 D_801E5D1C[];

/* The two 0xC-byte sprite-record streams of the same blob, each submitted at
 * the panel origin with the flag 1.
 * @source 0x801E5C78 @kind data */
extern const u8 D_801E5C78[];
/* @source 0x801E5C84 @kind data */
extern const u8 D_801E5C84[];

/* Row-window query of the main executable: the task byte pointer, the two
 * stack bytes it fills and the row-window halfword pointer.
 * @source 0x801AFD10 */
extern u32 func_801AFD10(u8* arg0, u8* arg1, u8* arg2, u16* arg3);

/* Icon query of the main executable: the note entry byte selects the icon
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

/* Note counter of the main executable: only its low byte reaches the sprintf
 * call.
 * @source 0x801664A0 */
extern u32 func_801664A0(u32 arg0, u32 arg1, u32 arg2);

/* Inset grid painter of the main executable: the note bank, the selected index,
 * the two signed coordinates and the grid parameters.
 * @source 0x801AFA1C */
extern void func_801AFA1C(const u8* arg0, u8 arg1, s16 arg2, s16 arg3,
                          s32 arg4, s32 arg5, s32 arg6);

extern int sprintf(char* buffer, const char* format, ...);

/* @source 0x801E112C
 * @behavior Note-list panel of the shop overlay: it paints the 0x99 by 0x9A
 *           inset at (x+3, y+3) through drawFramedTexturedPanel with the shade 0 and the
 *           shared CLUT-bank byte clutBank, asks func_801AFD10 for the row
 *           window with the +0x0A byte, the two stack bytes and the halfword at
 *           +0x0D, and offsets the 128-slot skill-notes bank skillNotesBankTable by that
 *           answer. The returned visible row count plus nine rows are emitted
 *           13 pixels apart from y plus the signed byte the query returned. A
 *           zero entry emits nothing; every other entry is one ability kind:
 *           the icon func_801660DC returns and the 20-byte ability object
 *           abilityRecordTable[kind] reach func_801AF930 at (x+7, y+0x1A or y+0x18).
 *           A row whose +0x0A byte plus the walk index matches either the
 *           +0x0B or the +0x0C byte plus the window offset is emitted twice - a
 *           shadow emission with shade 7 and flag 1 at 0x1A below the row
 *           origin, then its own emission at 0x18 with flag 0 and shade 2 when
 *           the match is the +0x0C byte plus the offset or 0 otherwise - while
 *           a row matching neither is emitted once at 0x1A with shade 0 and
 *           flag 0; the window offset is zero when the high
 *           nibble of the +0x0D byte is 0xF and the visible row count
 *           otherwise. The 0x99 by 0x14 strip at (x+3, y+3) and the 0x99 by 8
 *           strip at (x+3, y+0x92) follow with the +0x09 byte as shade and the
 *           shared CLUT byte, then the caption run D_801E5D1C is measured with
 *           func_801AF20C and drawn at (x+0x4E minus 4 times its length, y+7)
 *           with shade 0 and glyph width 0x10. The note counter func_801664A0
 *           answers is formatted through sprintf into the shared buffer
 *           D_80145AD4 with the format "%3d/%3d" and the capacity 0x80, and
 *           drawn through drawGlyphString at (x+0x55, y+0x92) with shade 0. The
 *           two sprite streams D_801E5C78 and D_801E5C84 follow at the panel
 *           origin with flag 1, then the border pieces 1 along the top from
 *           x plus 40 to x plus 112, 4 down the left side from y plus 24 to
 *           y plus 136, 0x16 at (x+0x90, y+0x18), 0x17 down the right side from
 *           y plus 40 to y plus 128, 0x18 at (x+0x90, y+0x88), 0x19 at
 *           (x, y+0x90), 0x1A along the bottom from x plus 8 to x plus 72,
 *           0x1B at (x+0x50, y+0x90), 0x1C from x plus 0x58 to x plus 0x80 and
 *           0x1D at (x+0x88, y+0x90), all with flag 1, before the note bank
 *           skillNotesBankTable, the +0x0A byte, the two coordinates (x+0x90, y+0x18)
 *           and the grid parameters 9, 0x80 and 0x74 reach func_801AFA1C.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderNoteListPanel(PanelTask* task) {
  ShopNoteListTask* view;
  u8* base;
  u8* tableBase;
  u8* rows;
  u8 row;
  u8 rowCount;
  u16 rowY;
  u8 offset;
  u8 i;
  u32 icon;
  u8* entry;
  u8 sel;
  u8 shade;
  u32 len;
  s32 xOffset;

  view = (ShopNoteListTask*)task;
  tableBase = &clutBank;
  drawFramedTexturedPanel((u16)(view->x + 3), (u16)(view->y + 3), 0x99, 0x9A, 0,
                tableBase[0]);
  offset = (u8)func_801AFD10(&view->unk_0A, &row, &rowCount,
                             (u16*)&view->unk_0D);
  rows = &clutBank + 0xB1A + offset;
  rowY = view->y + (s8)row;
  i = 0;
  while ((u8)i < rowCount + 9) {
    if (*rows != 0) {
      entry = (u8*)&abilityObjects[*rows];
      sel = ((view->unk_0D >> 4) != 0xF) ? rowCount : 0;
      icon = func_801660DC(*rows);
      shade = (view->unk_0A + (u8)i == view->unk_0C + (u8)sel) ? 2 : 0;
      if (view->unk_0A + (u8)i == view->unk_0B + (u8)sel ||
          view->unk_0A + (u8)i == view->unk_0C + (u8)sel) {
        func_801AF930((s16)(view->x + 7), (s16)(rowY + 0x1A), 7, (u8)icon,
                      entry, entry[0xE], 1);
        func_801AF930((s16)(view->x + 7), (s16)(rowY + 0x18), shade, (u8)icon,
                      entry, entry[0xE], 0);
      } else {
        func_801AF930((s16)(view->x + 7), (s16)(rowY + 0x1A), 0, (u8)icon,
                      entry, entry[0xE], 0);
      }
    }
    rows++;
    i++;
    rowY += 0xD;
  }

  base = &clutBank;
  drawFramedTexturedPanel((u16)(view->x + 3), (u16)(view->y + 3), 0x99, 0x14,
                view->unk_09, base[0]);
  drawFramedTexturedPanel((u16)(view->x + 3), (u16)(view->y + 0x92), 0x99, 8,
                view->unk_09, base[0]);

  len = (u8)func_801AF20C(D_801E5D1C);
  xOffset = (s32)(len * 4) - 0x4E;
  drawEncodedTextAt((s16)(view->x - xOffset), (s16)(view->y + 7), 0, 0x10,
                (u32)D_801E5D1C);
  sprintf((char*)D_80145AD4, D_801D0E7C, (u8)func_801664A0(0, 0xFF, 0), 0x80);
  drawGlyphString((s16)(view->x + 0x55), (s16)(view->y + 0x92), 0, D_80145AD4);

  drawSpriteRecordTable((s16)view->x, (s16)view->y, D_801E5C78, 1);
  drawSpriteRecordTable((s16)view->x, (s16)view->y, D_801E5C84, 1);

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
  func_801AFA1C(skillNotesBankTable, view->unk_0A, (s16)(view->x + 0x90),
                (s16)(view->y + 0x18), 9, 0x80, 0x74);
}
