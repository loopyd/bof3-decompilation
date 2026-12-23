#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell. Naming the cell keeps the original's
 * per-access re-materialization (lui $vN,0x1F80 / lw $vN,68($vN)); the bare
 * constant address makes the compiler CSE 0x1F800044 into one saved register
 * and load through offset zero instead.
 * @source 0x1F800044 @kind data
 */
extern u8* scratchpadWorkPointer;

/* Shared primitive cursor of the main executable. Splat binds the address
 * through this target's generated undefined_syms_auto.txt.
 * @source 0x8014598C @kind bss
 */
extern u8* g_PrimCursor;

/* Drawing pass of the main executable: it links the 0x18-byte packet at the
 * cursor into ordering-table entry six and advances the cursor past it. */
extern void appendRenderPrim(s32 ot_index,
                          s32 packet_size); /* @source 0x8014E5A0 */

/* @source 0x801F482C
 * @behavior Draws the four-block backdrop this overlay hands every closing
 *           drawing pass. It reads the work record published at the scratchpad
 *           pointer cell 0x1F800044 and turns the record's fixed-point position
 *           words 0x34 and 0x38 into two split sizes. The width is bits 12-16
 *           of the x word with bit 4 of the extracted value toggled, then
 *           halved. The height is bits 12-16 of the y word. The blocks partition a
 *           0x10-wide by 0x20-high area at the split point (width, height):
 *           0x170/0x1A0 with size (width, height), 0x170 + width/0x1A0 with
 *           size (0x10 - width, height), 0x170/0x1A0 + height with size
 *           (width, 0x20 - height) and 0x170 + width/0x1A0 + height with size
 *           (0x10 - width, 0x20 - height). Each block is handed to the LIBGPU
 *           draw-area mover SetDrawMove with the primitive published at
 *           g_PrimCursor and the fixed draw-area origins (0x270 - width,
 *           0x120 - height), (0x260, 0x120 - height), (0x270 - width, 0x100)
 *           and (0x260, 0x100), and each 0x18-byte packet is queued through
 *           appendRenderPrim(6, 0x18). The primitive pointer is re-read for every
 *           packet, so the four call groups share no loaded pointer. Takes no
 *           arguments, returns nothing and uses a 0x38-byte frame that keeps
 *           $ra and $s0-$s6: the split sizes stay in $s0 and $s2 across the
 *           call groups and the recurring rect origin and draw-area constants
 *           0x170, 0x1A0, 0x270 and 0x120 sit in $s6, $s3, $s4 and $s1. The
 *           meaning of the draw-area origins and of the five-bit split stays
 *           described by value.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderSplitBlockBackdrop(void) {
  RECT rect;
  u8* work;
  s32 width;
  s32 height;

  work = scratchpadWorkPointer;
  width = ((*(s32*)(work + 0x34) >> 12) & 0x1F ^ 0x10) >> 1;
  height = (*(s32*)(work + 0x38) >> 12) & 0x1F;

  rect.x = 0x170;
  rect.y = 0x1A0;
  rect.w = width;
  rect.h = height;
  SetDrawMove((DR_MOVE*)g_PrimCursor, &rect, 0x270 - rect.w, 0x120 - height);
  appendRenderPrim(6, 0x18);

  rect.x = 0x170 + width;
  rect.y = 0x1A0;
  rect.w = 0x10 - width;
  rect.h = height;
  SetDrawMove((DR_MOVE*)g_PrimCursor, &rect, 0x260, 0x120 - height);
  appendRenderPrim(6, 0x18);

  rect.x = 0x170;
  rect.y = 0x1A0 + height;
  rect.w = width;
  rect.h = 0x20 - height;
  SetDrawMove((DR_MOVE*)g_PrimCursor, &rect, 0x270 - width, 0x100);
  appendRenderPrim(6, 0x18);

  rect.x = 0x170 + width;
  rect.y = 0x1A0 + height;
  rect.w = 0x10 - width;
  rect.h = 0x20 - height;
  SetDrawMove((DR_MOVE*)g_PrimCursor, &rect, 0x260, 0x100);
  appendRenderPrim(6, 0x18);
}
