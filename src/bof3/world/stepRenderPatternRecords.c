#include "bof3/bof3.h"

/* Shared primitive cursor of the main executable: every tile this body emits
 * is built at the cursor it publishes. */
extern u8* g_PrimCursor; /* @source 0x8014598C @kind bss */

/* Shared work-block byte at 0x801469B8: the body always sets bit 0x40 of its
 * lead byte before walking the pattern records, the same flag the neighbouring
 * world and scenario handlers gate. */
extern u8 D_801469B8[]; /* @source 0x801469B8 @kind data */

/* Per-column maximum reference table of this overlay's payload tail, seeded by
 * the work-byte-1 handler at 0x801F3010 over the same 0x50 signed halfwords.
 * @source 0x801F4F34 @kind data
 */
extern s16 D_801F4F34[];

/* Live pattern-record count of this overlay's payload tail, raised by the
 * handler at 0x801F3010 and read here to bound the walk. The generated
 * undefined-syms map binds this D_<ADDRESS> name.
 * @source 0x801F4FD4 @kind data
 */
extern u16 D_801F4FD4;

/* One 0x0C-byte pattern record of the 0x800E7500 table the work-byte-1
 * handlers fill: the lead flag the renderer tests and the step handler sets
 * to 3, the frame countdown, the packed 15-bit colour word, the placed screen
 * pair, the per-frame step accumulated into the second ordinate and the source
 * column that indexes the maximum table. */
typedef struct Area12013PatternRecord {
  u8 flags_00;
  u8 timer_01;
  u16 color_02;
  u16 x_04;
  u16 y_06;
  u16 step_08;
  s16 column_0a;
} Area12013PatternRecord;

/* Shared primitive helpers of the main executable: prepareCursorPrimitive stamps the
 * fixed 0x0C-byte one-pixel tile packet at the passed cursor and
 * appendRenderPrim links the packet at the cursor with the given kind and size. */
extern void prepareCursorPrimitive(TILE_1* arg0); /* @source 0x8017AA30 */
extern void appendRenderPrim(u32 kind, u32 size); /* @source 0x8014E5A0 */

/* Resident reset helper of the main executable, called with no arguments and
 * no result read. This target's map binds the name at 0x80196070. */
extern void stateClearWorkHead(void);

/* @source 0x801F3298
 * @behavior Step 4 of the work-byte-1 handler run at 0x801F43D0, reached
 *           through that table alone and taking no arguments. It sets bit 0x40
 *           of the shared work-block byte at 0x801469B8 and, while the live
 *           record count at 0x801F4FD4 is nonzero, walks the 0x0C-byte records
 *           at 0x800E7500. Each record whose flag bit 0 is clear is skipped.
 *           A live record whose high flag nibble is zero decrements its
 *           countdown and, when it reaches zero, adds 0x10 to the flag and
 *           reloads the countdown with 0x10; one whose high nibble is 0x10 adds
 *           two to its step, adds that new step to its second ordinate and
 *           clears the record flag when the signed maximum table entry for its
 *           column is below that signed ordinate. Every live record is then
 *           stamped as a one-pixel tile at the primitive cursor with its
 *           ordinates taken as the signed record halfwords shifted right four
 *           and its red/green/blue bytes unpacked from the 15-bit colour word
 *           at 8/8/8, and the tile is linked through appendRenderPrim(2, 0xC).
 *           When no live record was drawn it runs the reset helper
 *           stateClearWorkHead. Returns nothing; its 0x28-byte frame keeps
 *           $ra and the five saved registers. Name evidence: the only
 *           reference to this span is word 4 of the work-byte-1 handler table
 *           at 0x801F43D0, and the body steps and renders the pattern records
 *           the neighbouring handlers seed and activate.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stepRenderPatternRecords(
    void) {
  Area12013PatternRecord* record;
  TILE_1* tile;
  u8 drawn;
  u16 index;
  u8 high;

  drawn = 1;
  record = PSX_PTR(Area12013PatternRecord, 0x800E7500u);
  index = 0;
  D_801469B8[0] |= 0x40;
  if (D_801F4FD4 != 0) {
    do {
      if (record->flags_00 & 1) {
        high = record->flags_00 & 0xF0;
        switch (high) {
        case 0:
          record->timer_01 = record->timer_01 - 1;
          if (record->timer_01 == 0) {
            record->flags_00 = record->flags_00 + 0x10;
            record->timer_01 = 0x10;
          }
          break;
        case 0x10:
          record->step_08 = record->step_08 + 2;
          record->y_06 = record->y_06 + record->step_08;
          if (D_801F4F34[record->column_0a] < (s16)record->y_06) {
            record->flags_00 = 0;
          }
          break;
        }
        tile = (TILE_1*)g_PrimCursor;
        prepareCursorPrimitive(tile);
        tile->x0 = ((s16)record->x_04) >> 4;
        tile->y0 = ((s16)record->y_06) >> 4;
        tile->r0 = (record->color_02 & 0x1F) << 3;
        tile->g0 = (record->color_02 & 0x3E0) >> 2;
        tile->b0 = (record->color_02 & 0x7C00) >> 7;
        appendRenderPrim(2, 0xC);
        drawn = 0;
      }
      record++;
      index++;
    } while (index < D_801F4FD4);
  }

  if (drawn != 0) {
    stateClearWorkHead();
  }
}
