#include "bof3/ui/shop00_internal.h"

/* Local view of the panel task root this step reads. Its prefix repeats the
 * shared panel layout (the two origin halfwords at +0x04 and +0x06); the row
 * selector, index, multiplier and flag bytes follow. Only the offsets this
 * body reads are named, and the roles no byte proves stay address anchored. */
typedef struct ShopItemValueTask {
  u8 unk_00[4];
  u16 x;        /* +0x04 panel origin column */
  u16 y;        /* +0x06 panel origin row */
  u8 unk_08;    /* +0x08 */
  u8 unk_09;    /* +0x09 */
  u8 unk_0A;    /* +0x0A row selector byte */
  u8 unk_0B;    /* +0x0B row index byte */
  u8 unk_0C;    /* +0x0C multiplier formatted with the value */
  u8 unk_0D;    /* +0x0D third value-query byte */
} ShopItemValueTask;

/* Icon-cell table of the shop row panels: `lbu`-indexed by the low byte of
 * func_80165E04's result for one row's (kind, index) pair and handed to
 * func_801AEA80 as the cell id of that row's icon.
 * @source 0x801E5E38 @kind table */
extern const u8 D_801E5E38[];

/* Value format of this overlay's leading data blob at payload byte 0x290: the
 * run "%7dZ" the value times the task multiplier uses.
 * @source 0x801D0E90 @kind data */
extern const char D_801D0E90[];
/* Row-count format at byte 0x298: the run "*%2d" the multiplier uses.
 * @source 0x801D0E98 @kind data */
extern const char D_801D0E98[];

/* Value query of the main executable: the row selector byte, the index byte
 * and the task flag byte; its answer formats through "%6dZ" and multiplies by
 * the task multiplier.
 * @source 0x801D3688 */
extern s32 func_801D3688(u8 arg0, u8 arg1, u8 arg2);

/* Sprite emitter of the main executable: it fills one GT quad from the
 * sprite-record table entry the id selects and appends it at slot 1.
 * @source 0x801AF2A0 */
extern void func_801AF2A0(s16 x, s16 y, u8 sprite_id, u8 flags);

extern int sprintf(char* buffer, const char* format, ...);

/* @source 0x801E37F4
 * @behavior Shop row value panel of the overlay: it resolves the value
 *           func_801D3688 reports for task bytes +0x0A, +0x0B and +0x0D and the
 *           record pointer getEquipRecordBase returns for the first two, then paints
 *           the 0xAA by 0x1C inset at (x+3, y+3) with shade 0 and the shared
 *           CLUT-bank byte clutBank. It draws the icon cell
 *           D_801E5E38[func_80165E04(kind, index) & 0xFF] through func_801AEA80
 *           at (x+7, y+6), the record through drawEncodedTextAt at (x+0x11, y+4)
 *           with the mask func_801AF20C returns, the value through sprintf into
 *           D_80145AD4 with "%6dZ" and drawGlyphString at (x+0x71, y+7), the value
 *           times task byte +0x0C with "%7dZ" and drawGlyphString at (x+0x69,
 *           y+0x12), and the multiplier with "*%2d" and drawGlyphString at
 *           (x+0xE, y+0x12). It installs the texture page GetTPage(0, 0, 0x380,
 *           0x100) as a draw-mode packet at g_PrimCursor appended at slot 1 as
 *           0xC bytes, then draws the 0xAA-by-0x1C border with pieces 0x29 and
 *           0x3B per column, 0x2B and 0x2C per row and the corners 0x28, 0x2A,
 *           0x3A and 0x3C.
 * @status exact
 * @match 100.00
 * @residual none
 */
void drawShopItemValue(PanelTask* task) {
  ShopItemValueTask* view;
  u8 kind;
  u8 index;
  s32 value;
  u8* record;
  u32 icon;
  u8 i;

  view = (ShopItemValueTask*)task;
  kind = view->unk_0A;
  index = view->unk_0B;
  value = func_801D3688(kind, index, view->unk_0D);
  record = getEquipRecordBase(kind, index);
  drawFramedTexturedPanel((u16)(view->x + 3), (u16)(view->y + 3), 0xAA, 0x1C, 0,
                clutBank);
  icon = func_80165E04(kind, index);
  func_801AEA80((u16)(view->x + 7), (u16)(view->y + 6),
                D_801E5E38[icon & 0xFF], 0);
  drawEncodedTextAt((s16)(view->x + 0x11), (s16)(view->y + 4), 0,
                (u8)func_801AF20C(record), (u32)record);
  sprintf((char*)D_80145AD4, D_801D0E88, value);
  drawGlyphString((s16)(view->x + 0x71), (s16)(view->y + 7), 0, D_80145AD4);
  sprintf((char*)D_80145AD4, D_801D0E90, value * view->unk_0C);
  drawGlyphString((s16)(view->x + 0x69), (s16)(view->y + 0x12), 0, D_80145AD4);
  sprintf((char*)D_80145AD4, D_801D0E98, view->unk_0C);
  drawGlyphString((s16)(view->x + 0xE), (s16)(view->y + 0x12), 0, D_80145AD4);

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, GetTPage(0, 0, 0x380, 0x100), 0);
  GpuAppendPrim(1, 0xC);

  i = 0;
  do {
    func_801AF2A0((s16)(view->x + (i + 1) * 8), (s16)view->y, 0x29, 0);
    func_801AF2A0((s16)(view->x + (i + 1) * 8), (s16)(view->y + 0x18), 0x3B,
                  0);
    i++;
  } while (i < 0x14);

  i = 0;
  do {
    func_801AF2A0((s16)view->x, (s16)(view->y + (i + 1) * 8), 0x2B, 0);
    func_801AF2A0((s16)(view->x + 0xA8), (s16)(view->y + (i + 1) * 8), 0x2C,
                  0);
    i++;
  } while (i < 2);

  func_801AF2A0((s16)view->x, (s16)view->y, 0x28, 0);
  func_801AF2A0((s16)(view->x + 0xA8), (s16)view->y, 0x2A, 0);
  func_801AF2A0((s16)view->x, (s16)(view->y + 0x18), 0x3A, 0);
  func_801AF2A0((s16)(view->x + 0xA8), (s16)(view->y + 0x18), 0x3C, 0);
}
