#include "bof3/bof3.h"
#include "gpu/prim.h"
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

extern u8 *workRecordCursor; /* @source 0x801181DC @kind data */

/* Handler pointer run of this overlay: entry 2 of the thirteen in-image
 * pointers the Splat textbin row workStepHandlers places at 0x8011818C, the
 * run the record pass indexes by record byte +1. */
extern void (*D_80118194[])(void); /* @source 0x80118194 @kind data */

void func_801AFE18(void *arg0);
void renderTintedRecordQuad(u8 *record);

/* @source 0x80117410
 * @behavior Per-frame pass over this overlay's sixteen 0x28-byte work records
 * at 0x800E4800: it first fills the 0x20-byte local projection scratch through
 * func_801AFE18, then GetTPage(0, 1, 0x3C0, 0) yields the texture page, that
 * page goes to SetDrawMode on the primitive at g_PrimCursor with both dither
 * arguments zero and its fifth argument zero, and GpuAppendPrim queues the
 * 0xC-byte packet at ordering-table slot 2. It publishes the table base into
 * workRecordCursor and sweeps it with an unsigned byte counter; for each
 * record whose claim byte reads non-zero it calls the handler from the table
 * at 0x80118194 indexed by the record's byte +1 with no arguments and then
 * runs the record renderer renderTintedRecordQuad on the record. It returns 1
 * once any record was handled and 0 when the whole table is unclaimed; its
 * 0x48-byte frame holds the 0x20-byte projection scratch at +0x18 with the
 * saved $s0, $s1 and $ra.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 runClaimedRecordPass(void) {
  u8 scratch[0x20];
  u16 tpage;
  u8 index;
  s32 active;

  func_801AFE18(scratch);
  tpage = GetTPage(0, 1, 0x3C0, 0);
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 0, tpage, 0);
  index = 0u;
  GpuAppendPrim(2, 0xC);
  active = 0;
  workRecordCursor = PSX_PTR(u8, 0x800E4800u);
  do {
    if (workRecordCursor[0] != 0) {
      D_80118194[workRecordCursor[1]]();
      renderTintedRecordQuad(workRecordCursor);
      active = 1;
    }
    index++;
    workRecordCursor += 0x28u;
  } while (index < 0x10u);
  return active;
}
