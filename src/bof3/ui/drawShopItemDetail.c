#include "bof3/ui/shop00_internal.h"

/* Local view of the panel task root this step reads. Its prefix repeats the
 * shared panel layout (the two origin halfwords at +0x04 and +0x06); the bytes
 * the row and value work reads follow it and the row-list pointer closes the
 * run at +0x20. Only the offsets this body reads are named, and the roles no
 * byte proves stay address anchored. */
typedef struct ShopItemDetailTask {
  u8 unk_00[4];
  u16 x;        /* +0x04 panel origin column */
  u16 y;        /* +0x06 panel origin row */
  u8 unk_08;    /* +0x08 */
  u8 unk_09;    /* +0x09 */
  u8 unk_0A;    /* +0x0A percent the row value is scaled by */
  u8 unk_0B;    /* +0x0B index of the row the panel details */
  u8 unk_0C;    /* +0x0C multiplier formatted with the value */
  u8 unk_0D[0x13];
  u8* rows;     /* +0x20 count-prefixed row list */
} ShopItemDetailTask;

/* Icon-cell table of the shop row panels: `lbu`-indexed by the low byte of
 * func_80165E04's result for one row's (kind, index) pair and handed to
 * func_801AEA80 as the cell id of that row's icon.
 * @source 0x801E5E1C @kind table */
extern const u8 D_801E5E1C[];

/* Value format of this overlay's leading data blob at payload byte 0x290: the
 * run "%7dZ" the scaled row value times the task multiplier uses.
 * @source 0x801D0E90 @kind data */
extern const char D_801D0E90[];
/* Row-count format at byte 0x298: the run "*%2d" the multiplier and the two
 * lookup answers use.
 * @source 0x801D0E98 @kind data */
extern const char D_801D0E98[];

u16 lookupShopValueRecord(u8 mode, u8 index);
u32 scaleByPercentFloor(u32 arg0, u32 arg1);

/* Command-code mapper of the main executable: the table selector, the code and
 * the mode byte; both results here reach sprintf masked to a halfword.
 * @source 0x8016628C */
extern s32 func_8016628C(s32 table, s32 code, s32 mode);

/* Sprite emitter of the main executable: it fills one GT quad from the
 * sprite-record table entry the id selects and appends it at slot 1.
 * @source 0x801AF2A0 */
extern void func_801AF2A0(s16 x, s16 y, u8 sprite_id, u8 flags);

extern int sprintf(char* buffer, const char* format, ...);

/* @source 0x801E3284
 * @behavior Shop row detail panel of the overlay: it resolves the row selected
 *           by task byte +0x0B from the count-prefixed row list at +0x20, scales
 *           its lookupShopValueRecord value by task byte +0x0A through
 *           scaleByPercentFloor, and paints the 0xAA by 0x3C inset at (x+3, y+3)
 *           with shade 0 and the shared CLUT-bank byte clutBank. It draws the
 *           row icon cell D_801E5E1C[func_80165E04(kind, index) & 0xFF]
 *           through func_801AEA80 at (x+4, y+7), the record pointer
 *           getEquipRecordBase(kind, index) through drawEncodedTextAt at (x+0xE, y+4)
 *           with the mask func_801AF20C returns, then the scaled value times
 *           task byte +0x0C through sprintf into the shared buffer D_80145AD4
 *           with "%7dZ" and drawGlyphString at (x+0x69, y+0x12), and the
 *           multiplier through "*%2d" at (x+0x89, y+7). Two more rows follow:
 *           each submits a texture handle from resolveTextHandle (0x27 then 0x28)
 *           through drawEncodedTextAt at (x+0xE, y+0x20 then y+0x2D) with the 0xFF
 *           mask, then formats func_8016628C(kind, index, 0 then 1) with
 *           "*%2d" into the shared buffer and draws it through drawGlyphString at
 *           (x+0x89, y+0x23 then y+0x30). It installs the texture page
 *           GetTPage(0, 0, 0x380, 0x100) as a draw-mode packet at g_PrimCursor
 *           appended at slot 1 as 0xC bytes, then draws the 0xAA-by-0x3C border
 *           with pieces 0x29 and 0x3B per column, 0x2B and 0x2C per row and the
 *           corners 0x28, 0x2A, 0x3A and 0x3C.
 * @status exact
 * @match 100.00
 * @residual none
 */
void drawShopItemDetail(PanelTask* task) {
  ShopItemDetailTask* view;
  u8* row;
  u16 base;
  u32 value;
  u32 icon;
  u8* record;
  u8 kind;
  u8 index;
  u8 i;

  view = (ShopItemDetailTask*)task;
  row = view->rows + view->unk_0B * 2;
  kind = row[1];
  index = row[2];
  base = lookupShopValueRecord(kind, index);
  value = scaleByPercentFloor(base, view->unk_0A);
  record = getEquipRecordBase(kind, index);
  drawFramedTexturedPanel((u16)(view->x + 3), (u16)(view->y + 3), 0xAA, 0x3C, 0,
                clutBank);
  icon = func_80165E04(kind, index);
  func_801AEA80((u16)(view->x + 4), (u16)(view->y + 7),
                D_801E5E1C[icon & 0xFF], 0);
  drawEncodedTextAt((s16)(view->x + 0xE), (s16)(view->y + 4), 0,
                (u8)func_801AF20C(record), (u32)record);
  sprintf((char*)D_80145AD4, D_801D0E90, value * view->unk_0C);
  drawGlyphString((s16)(view->x + 0x69), (s16)(view->y + 0x12), 0, D_80145AD4);
  sprintf((char*)D_80145AD4, D_801D0E98, view->unk_0C);
  drawGlyphString((s16)(view->x + 0x89), (s16)(view->y + 7), 0, D_80145AD4);
  drawEncodedTextAt((s16)(view->x + 0xE), (s16)(view->y + 0x20), 0, 0xFF,
                resolveTextHandle(0x27));
  sprintf((char*)D_80145AD4, D_801D0E98, (u16)func_8016628C(kind, index, 0));
  drawGlyphString((s16)(view->x + 0x89), (s16)(view->y + 0x23), 0, D_80145AD4);
  drawEncodedTextAt((s16)(view->x + 0xE), (s16)(view->y + 0x2D), 0, 0xFF,
                resolveTextHandle(0x28));
  sprintf((char*)D_80145AD4, D_801D0E98, (u16)func_8016628C(kind, index, 1));
  drawGlyphString((s16)(view->x + 0x89), (s16)(view->y + 0x30), 0, D_80145AD4);

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, GetTPage(0, 0, 0x380, 0x100), 0);
  GpuAppendPrim(1, 0xC);

  i = 0;
  do {
    func_801AF2A0((s16)(view->x + (i + 1) * 8), (s16)view->y, 0x29, 0);
    func_801AF2A0((s16)(view->x + (i + 1) * 8), (s16)(view->y + 0x38), 0x3B,
                  0);
    i++;
  } while (i < 0x14);

  i = 0;
  do {
    func_801AF2A0((s16)view->x, (s16)(view->y + (i + 1) * 8), 0x2B, 0);
    func_801AF2A0((s16)(view->x + 0xA8), (s16)(view->y + (i + 1) * 8), 0x2C,
                  0);
    i++;
  } while (i < 6);

  func_801AF2A0((s16)view->x, (s16)view->y, 0x28, 0);
  func_801AF2A0((s16)(view->x + 0xA8), (s16)view->y, 0x2A, 0);
  func_801AF2A0((s16)view->x, (s16)(view->y + 0x38), 0x3A, 0);
  func_801AF2A0((s16)(view->x + 0xA8), (s16)(view->y + 0x38), 0x3C, 0);
}
