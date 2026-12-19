#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * own map row. The original loads it once ahead of the frame setup and reuses
 * that base for the three position words. */
/* @source 0x1F800044 @kind unknown */
extern u8* workRecordCursor1F800044;

/* Resident helpers and services of the main executable, declared the way this
 * payload's diagram and line emitters declare them. */
extern int rand(void);
void func_801AFE18(void* arg0);
void func_801AFF04(const void* arg0, void* arg1);
void func_8017AA80(void* arg0);
void appendRenderPrim(u32 ot_index, u32 primitive_size);

/* @source 0x801F4B80
 * @behavior Overlay effect line drawer called by the countdown handler
 *   stepCountdownQueueEffect (0x801F40D4) while the signed countdown word at
 *   work offset 0x0C modulo 30 stays below 15. It reads the scratchpad work
 *   pointer from cell 0x1F800044, copies the work position words
 *   +0x34/+0x38/+0x3C into two local VECTOR points, then jitters each point's
 *   x and y words by -0x8000 + ((rand() & 0xFF) << 8) with four rand() calls
 *   (the first point's x, the first point's y, the second point's x and the
 *   second point's y). Between PushMatrix and PopMatrix it fills the 0x20-byte
 *   projection scratch through func_801AFE18, stamps the shared primitive
 *   cursor g_PrimCursor as a flat line through func_8017AA80 with
 *   SetSemiTrans cleared, projects both points through func_801AFF04 into one
 *   local halfword pair and writes their coordinates into the packet at
 *   +0x08/+0x0A and +0x0C/+0x0E, sets the red, green and blue colour bytes at
 *   +0x04..+0x06 to 0xC0, and appends the 0x10-byte packet under
 *   ordering-table slot 1 through appendRenderPrim. Takes no arguments and
 *   returns nothing; the 0x68-byte frame keeps $ra at 0x60, $s1 at 0x5C and
 *   $s0 at 0x58 above the projection scratch at +0x38.
 *
 *   Shape evidence: no exact sibling holds this body; the nearest exact line
 *   emitters (renderLinePointsShade, renderLineQuadsBetween) supply the
 *   primitive stamp, projection and colour statement order while the two
 *   VECTOR copies and their random word jitters are written from this span's
 *   own bytes.
 *
 *   Representation notes: the first seed wrote the jitter inline as
 *   `p1.vx = p1.vx - 0x8000u + ((rand() & 0xff) << 8);` and measured 78/87 at
 *   348->348 bytes with first difference +0x4C, where the build grouped the
 *   shifted sample with the constant instead of the original's
 *   `(p + bias) + shifted` order. Casting the inner subtraction (78/87),
 *   reversing the groups (69/87), a signed constant (78/87), reordered sum
 *   terms (80/87, 78/87 and 78/87) and sequential in-place updates (64/92 at
 *   368 bytes) stayed non-exact. Naming the bias once as a `s32 bias` local
 *   assigned -0x8000 before the jitters closes that association and measured
 *   87/87 exact.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderJitteredWorkLine(void) {
  u8* work;
  VECTOR p1;
  VECTOR p2;
  u16 sxy[2];
  u8 scratch[0x20];
  LINE_F2* prim;
  s32 bias;

  work = workRecordCursor1F800044;
  bias = -0x8000;
  p1.vx = p2.vx = FIELD_REF(s32, work, 0x34u);
  p1.vy = p2.vy = FIELD_REF(s32, work, 0x38u);
  p1.vz = p2.vz = FIELD_REF(s32, work, 0x3cu);

  p1.vx = p1.vx + bias + ((rand() & 0xff) << 8);
  p1.vy = p1.vy + bias + ((rand() & 0xff) << 8);
  p2.vx = p2.vx + bias + ((rand() & 0xff) << 8);
  p2.vy = p2.vy + bias + ((rand() & 0xff) << 8);

  PushMatrix();
  func_801AFE18(scratch);
  prim = (LINE_F2*)g_PrimCursor;
  func_8017AA80(prim);
  SetSemiTrans(prim, 0);
  func_801AFF04(&p1, sxy);
  prim->x0 = sxy[0];
  prim->y0 = sxy[1];
  func_801AFF04(&p2, sxy);
  prim->x1 = sxy[0];
  prim->y1 = sxy[1];
  prim->r0 = prim->g0 = prim->b0 = 0xc0;
  appendRenderPrim(1, 0x10);
  PopMatrix();
}
