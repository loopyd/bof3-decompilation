#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Main-executable flat-line primitive initialiser at 0x8017AA80: it stamps the
 * tag of one 0x10-byte LINE_F2 packet taken from the primitive cursor. No
 * target map names that address, so it keeps its raw name here, the same way
 * this overlay's exact siblings bind the shared primitive helpers they call. */
void func_8017AA80(void *primitive); /* @source 0x8017AA80 */

/* Two consecutive projected trail samples of the overlay burst draw 0x801EF4E0:
 * the previous sample at 0x801EFAF8 and the newly computed one at its +0x1C.
 * The draw writes the point words at +0x00/+0x04/+0x08 of each sample and the
 * helper 0x801EF2C0 publishes the three screen pairs at +0x10 (the projection of
 * the point with 0x8000 subtracted from x), +0x14 (the centre projection) and
 * +0x18 (the projection with 0x8000 added to x). The word at +0x0C is copied
 * with the sample but read by no statement of this body. */
typedef struct BmagicMagic15003TrailSample {
  s32 x;
  s32 y;
  s32 z;
  s32 unk_0C;
  u16 leftX;
  u16 leftY;
  u16 centreX;
  u16 centreY;
  u16 rightX;
  u16 rightY;
} BmagicMagic15003TrailSample;

typedef struct BmagicMagic15003TrailSamples {
  BmagicMagic15003TrailSample previous;
  BmagicMagic15003TrailSample current;
} BmagicMagic15003TrailSamples;

/* @source 0x801EF324
 * @behavior Draws one trail segment of this overlay's burst effect from the two
 *   consecutive projected samples in the 0x38-byte buffer at 0x801EFAF8, whose
 *   pointer is its only argument. Its only in-image caller is the burst draw
 *   0x801EF4E0, which passes that buffer address in $a0 once per step so the
 *   previous step and the newly projected step are linked.
 *   It first takes the cursor packet from g_PrimCursor, stamps it with
 *   SetPolyG4 and marks it semi-transparent with SetSemiTrans(prim, 1), then
 *   fills a 0x24-byte POLY_G4 whose vertex 0 is the previous centre projection
 *   (+0x14), vertex 1 the previous left projection (+0x10), vertex 2 the
 *   current centre projection (+0x30) and vertex 3 the current left projection
 *   (+0x2C). Vertices 0 and 2 take 0x40 in red and green with blue zero, while
 *   vertices 1 and 3 clear all three colour bytes. The packet is queued with
 *   GpuAppendPrim(1, 0x24).
 *   It then reloads the advanced cursor, copies the 0x24-byte quad just queued
 *   into it, replaces vertex 1 with the previous right projection (+0x18) and
 *   vertex 3 with the current right projection (+0x34), and queues the second
 *   quad with GpuAppendPrim(1, 0x24).
 *   Finally it reloads the cursor into a LINE_F2, initialises that packet
 *   through func_8017AA80 and SetSemiTrans(line, 1), runs the line from the
 *   previous centre projection (+0x14) to the current centre projection
 *   (+0x30) with red and green 0x20 and blue zero, and queues it with
 *   GpuAppendPrim(1, 0x10).
 *   It writes no state outside the primitives and returns nothing. Its 0x20-byte
 *   frame saves $s0 and $s1 at +0x10 and +0x14 and $ra at +0x18.
 *   Levers: the data lever is declined because the span opens on its own
 *   prologue, closes on jr $ra and is absent from this target's data-candidate
 *   report; the carve lever is declined because it is one declared row from its
 *   own entry to the next declared entry 0x801EF4E0; the clone lever is declined
 *   because no window of the payloads under out/binaries equals these 444 bytes
 *   and none differs in sixteen bytes or fewer.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderTrailSegment(BmagicMagic15003TrailSamples *samples) {
  POLY_G4 *quad;
  LINE_F2 *line;

  quad = (POLY_G4 *)g_PrimCursor;
  SetPolyG4(quad);
  SetSemiTrans(quad, 1);
  quad->x0 = samples->previous.centreX;
  quad->y0 = samples->previous.centreY;
  quad->x1 = samples->previous.leftX;
  quad->y1 = samples->previous.leftY;
  quad->x2 = samples->current.centreX;
  quad->y2 = samples->current.centreY;
  quad->x3 = samples->current.leftX;
  quad->y3 = samples->current.leftY;
  quad->r0 = 0x40;
  quad->g0 = 0x40;
  quad->b0 = 0;
  quad->r1 = 0;
  quad->g1 = 0;
  quad->b1 = 0;
  quad->r2 = 0x40;
  quad->g2 = 0x40;
  quad->b2 = 0;
  quad->r3 = 0;
  quad->g3 = 0;
  quad->b3 = 0;
  GpuAppendPrim(1, 0x24);
  quad = (POLY_G4 *)g_PrimCursor;
  *quad = *(quad - 1);
  quad->x1 = samples->previous.rightX;
  quad->y1 = samples->previous.rightY;
  quad->x3 = samples->current.rightX;
  quad->y3 = samples->current.rightY;
  GpuAppendPrim(1, 0x24);
  line = (LINE_F2 *)g_PrimCursor;
  func_8017AA80(line);
  SetSemiTrans(line, 1);
  line->x0 = samples->previous.centreX;
  line->y0 = samples->previous.centreY;
  line->x1 = samples->current.centreX;
  line->y1 = samples->current.centreY;
  line->r0 = 0x20;
  line->g0 = 0x20;
  line->b0 = 0;
  GpuAppendPrim(1, 0x10);
}
