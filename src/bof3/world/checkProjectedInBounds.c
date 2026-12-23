#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell. Every access re-reads this cell,
 * because a byte store through the record may alias it. */
extern u8* D_1F800044;

/* The scratchpad vector at 0x1F800014 the body fills before projecting. The vx
 * lane is reached at this base, which is also the vector the projection takes,
 * and the vy and vz lanes through the two constant halfword cells below.
 * @source 0x1F800014 @kind data
 */
extern SVECTOR scratchpadVectors[];

extern s16 scratchpadEdgeYState; /* @source 0x1F800016 @kind data */
extern s16 scratchpadEdgeZState; /* @source 0x1F800018 @kind data */

/* Scratchpad screen pair RotTransPers fills: the projected x at 0x1F800034 and
 * the projected y at 0x1F800036. The body takes the address of the first cell
 * for the projector and reads both halfwords by name. */
extern u16 projectedScreenPairState; /* @source 0x1F800034 @kind data */
extern u16 workScreenY; /* @source 0x1F800036 @kind data */

/* @source 0x801F3194
 * @behavior Projection bounds test called by this overlay's two idle select
 *           handlers 0x801F2D04 and 0x801F3388, which hand a nonzero answer to
 *           the shared service 0x8015DF18 with argument 0x200. It reads the
 *           work record published by the scratchpad pointer cell 0x1F800044
 *           and fills the scratchpad vector at 0x1F800014: the vx lane takes
 *           the record's signed halfword +0x36 minus 0x80 shifted left seven,
 *           the vy lane the same transform of the signed halfword +0x3A, and
 *           the vz lane the negated half of the unsigned record halfword at
 *           +0x3E, whose low halfword the body sign-extends before halving it
 *           with the sign-fixup sequence. It then projects that vector through
 *           RotTransPers into the scratchpad screen pair 0x1F800034 and
 *           0x1F800036; the pointer to the pair stays live in a saved register
 *           across the call and is re-read for the x halfword, while the y
 *           halfword is read by its own cell name. Each projected halfword is
 *           biased by 0x14, reduced to a halfword again and compared unsigned
 *           against 0x169, so the answer is one exactly when both coordinates
 *           lie in that window and zero otherwise. Takes no arguments and
 *           returns that answer through a zero-initialized byte, which keeps
 *           the original's direct return-one branch and shared zero fall-through;
 *           the 0x20-byte frame keeps $ra at 0x1C, $s0 at 0x18 and the
 *           projector's two output words at 0x10 and 0x14.
 * @status partial
 * @match 82.69
 * @residual 43 of 52 instructions match at 208 bytes. The projection setup
 *           now has the original instruction order, but uses a1 for the x span
 *           and v1 for the negated half-depth instead of v1 and a1 respectively.
 */
u8 checkProjectedInBounds(void) {
  SVECTOR* vec;
  long* sxy;
  u8* work;
  s32 xSpan;
  s32 ySpan;
  s16 depth;
  u8 blocked;
  long p;
  long flag;

  work = D_1F800044;
  depth = (s16)*(u16*)(work + 0x3E);
  xSpan = (*(s16*)(work + 0x36) - 0x80) << 7;
  ySpan = (*(s16*)(work + 0x3A) - 0x80) << 7;
  vec = scratchpadVectors;
  scratchpadEdgeZState = -(depth / 2);
  scratchpadEdgeYState = ySpan;
  vec[0].vx = xSpan;
  sxy = (long*)&projectedScreenPairState;
  RotTransPers(vec, sxy, &p, &flag);
  blocked = 0u;
  if ((u16)(*(u16*)sxy + 0x14) < 0x169) {
    if ((u16)(workScreenY + 0x14) < 0x169) {
      return 1u;
    }
  }
  return blocked;
}
