#include "bof3/bof3.h"

extern int rand(void);

/* Origin and grid-bound pair of this target's own payload header at
 * 0x801F43B8: the first two unsigned halfwords are the screen-space origin
 * the projected cells are placed against, the signed halfword at +4 is the
 * inner column count (0x50) and the signed halfword at +6 the outer row count
 * (0x48). The same pair feeds the work-byte-1 claim handler at 0x801F2E28.
 * @source 0x801F43B8 @kind data
 */
typedef struct Area12013PatternGridLayout {
  u16 baseX;
  u16 baseY;
  s16 columns;
  s16 rows;
} Area12013PatternGridLayout;

extern Area12013PatternGridLayout patternGridData;

/* Per-column maximum reference table of this overlay's payload tail: the body
 * clears its 0x50 signed halfwords, then stores the highest signed cell row
 * coordinate seen for each column. The work-byte-2 renderer at 0x801F3298
 * reads the same table.
 * @source 0x801F4F34 @kind data
 */
extern s16 D_801F4F34[];

/* Live pattern-record count of this overlay's payload tail: the body seeds it
 * with zero and raises it by one for every nonzero grid cell it packs into the
 * 0x0C-byte records at 0x800E7500. The handler at 0x801F3224 and the renderer
 * at 0x801F3298 walk the same count. The generated undefined-syms map binds
 * this D_<ADDRESS> name.
 * @source 0x801F4FD4 @kind data
 */
extern u16 D_801F4FD4;

/* Shared work-block words of the main executable at 0x801469EC/0x801469F0/
 * 0x801469F4, the three-word point the body projects into the grid origin. */
extern s32 workPointXState; /* @source 0x801469EC */
extern s32 workPointYState; /* @source 0x801469F0 */
extern s32 D_801469F4;

/* Scratchpad work-record pointer cell; the body advances its published
 * record's work byte 0x01 at the end. */
extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

/* One 0x0C-byte pattern record of the shared 0x800E7500 table these handlers
 * own: the lead flag the work-byte-1 handler sets, the frame countdown, the
 * packed 15-bit colour word, the placed screen pair, the per-frame step and
 * the source column the renderer uses as the maximum-table index. */
typedef struct Area12013PatternRecord {
  u8 flags_00;
  u8 timer_01;
  u16 color_02;
  u16 x_04;
  u16 y_06;
  u16 step_08;
  s16 column_0a;
} Area12013PatternRecord;

/* Four-halfword projected screen pair: the resident projector 0x801AFF04
 * writes the halfword pair at +0x00/+0x02 and the trailing two halfwords stay
 * unwritten, the layout the exact world05/scenario lifts declare for the same
 * call. */
typedef struct Area12013PatternScreen {
  u16 x;
  u16 y;
  u16 unk_04;
  u16 unk_06;
} Area12013PatternScreen;

/* Resident projection setup at 0x801AFE18: it fills the 0x20-byte scratch
 * block passed in $a0 and returns nothing. Resolved from this target's
 * generated undefined-function rows. */
extern void func_801AFE18(void* arg0);

/* Resident projector at 0x801AFF04: it projects the three-word point given in
 * $a0 into the halfword pair at the second argument. */
extern void func_801AFF04(const void* arg0, void* arg1);

/* @source 0x801F3010
 * @behavior Step 2 of the work-byte-1 handler run at 0x801F43D0, reached
 *           through that table alone and taking no arguments. It clears the
 *           0x50 signed halfwords of the per-column maximum table at
 *           0x801F4F34, fills the 0x20-byte projection scratch with
 *           func_801AFE18, loads the shared work-block words 0x801469EC,
 *           0x801469F0 and 0x801469F4 into a local point and projects them
 *           through func_801AFF04 into a local screen pair, then clears the
 *           live count at 0x801F4FD4. It walks the header's row-by-column grid
 *           of unsigned halfword cells at 0x800E4800; every nonzero cell appends
 *           one 0x0C-byte record at 0x800E7500 with the cell as its colour
 *           word, its x/y ordinates as (projected origin less the header base
 *           plus the column/row) shifted left four, its countdown as the
 *           header row count less the row plus a random 0..7, its step a
 *           random 0..0x1F and its column the inner index. For each emitted
 *           record it raises the column's maximum table hit when the signed
 *           ordinate exceeds it and increments the live count. Finally it
 *           advances the published work record's work byte 0x01 and returns
 *           nothing. The 0x68-byte frame holds the outgoing argument area, the
 *           local point at +0x10, the screen pair at +0x20, the 0x20-byte
 *           projection scratch at +0x28 and the saved $s0-$s6 plus $ra.
 *           Name evidence: the only reference to this span is word 2 of the
 *           work-byte-1 handler table at 0x801F43D0, and the body packs the
 *           cells the neighbouring handler at 0x801F3224 activates and
 *           0x801F3298 steps and renders.
 * @status exact
 * @match 100.00
 * @residual none
 */
void seedPatternGridRecords(
    void) {
  s32 point[4];
  Area12013PatternScreen screen;
  u8 scratch[0x20];
  Area12013PatternRecord* record;
  u16* cell;
  u16 cellValue;
  u8 i;
  u8 column;

  for (i = 0; i < 0x50; i++) {
    D_801F4F34[i] = 0;
  }

  func_801AFE18(scratch);
  point[0] = workPointXState;
  point[1] = workPointYState;
  point[2] = D_801469F4;
  func_801AFF04(point, &screen);

  D_801F4FD4 = 0;
  cell = PSX_PTR(u16, 0x800E4800u);
  record = PSX_PTR(Area12013PatternRecord, 0x800E7500u);
  for (i = 0; i < patternGridData.rows; i++) {
    for (column = 0; column < patternGridData.columns; column++) {
      cellValue = *cell;
      if (cellValue != 0) {
        record->color_02 = cellValue;
        record->x_04 = (screen.x - patternGridData.baseX + column) << 4;
        record->y_06 = (screen.y - patternGridData.baseY + i) << 4;
        if (D_801F4F34[column] < (s16)record->y_06) {
          D_801F4F34[column] = record->y_06;
        }
        record->timer_01 = (u8)patternGridData.rows - i + (rand() & 7);
        record->step_08 = rand() & 0x1F;
        record->column_0a = column;
        D_801F4FD4 = D_801F4FD4 + 1;
        record++;
      }
      cell++;
    }
  }

  scratchpadWorkPointer[1] = scratchpadWorkPointer[1] + 1;
}
