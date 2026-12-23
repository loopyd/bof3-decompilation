#include "bof3/bof3.h"

extern s32 sharedPositionXState; /* @source 0x80145EC4 @kind data */
extern s32 sharedPositionYState; /* @source 0x80145EC8 @kind data */
extern u8 overlayDrawMode;  /* @source 0x8014933B @kind data */

/* @source 0x801F31BC @kind function */
extern void renderSignedScaleQuads(void);

/* @source 0x801F38F0
 * @behavior Entry 3 of the state-byte-2 handler run based at 0x801F4AB0 of
 *           this payload, whose dispatcher is 0x801F3764. Returns straight to
 *           the payload render helper 0x801F31BC while the shared overlay
 *           state byte overlayDrawMode holds 0x20. On every other value it reads
 *           the scratchpad work record through the pointer cell 0x1F800044
 *           once and advances work byte +2 at most once per run: the record
 *           halfword +0x36 and the shared camera word sharedPositionXState are compared
 *           first through the cell centre (((halfword + 1) << 16) | 0x8000),
 *           and only when that absolute difference stays within 0x20000 is the
 *           halfword +0x3A and the shared camera word sharedPositionYState compared the
 *           same way, once against the cell start (halfword << 16) and once
 *           against the next cell start ((halfword + 1) << 16). Calls the
 *           render helper 0x801F31BC on every path. Takes no arguments and
 *           returns nothing. The shared state byte and camera words are
 *           outside this payload.
 *
 *           The first absolute difference uses the compiler's in-place
 *           negation, leaving the window constant in the load delay slot
 *           of the work pointer. On this target negating 0x80000000 leaves
 *           the same negative word.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateCameraOutsideOverlay(
    void) {
  u8* work;
  s32 value;
  s32 base;
  s32 limit;

  if (overlayDrawMode != 0x20) {
    work = SPAD_ADDR(u8, 0x44u);
    work = *(u8**)work;
    limit = 0x20000;

    {
      s32 d;

      d = (s32)((u32)sharedPositionXState -
          ((((u32)FIELD_REF(s16, work, 0x36) + 1u) << 16) | 0x8000u));
      d = __builtin_abs(d);
      d = d > limit;
      if (d) {
        goto advance;
      }
      value = FIELD_REF(s16, work, 0x3A);
      base = sharedPositionYState;
    }

    {
      s32 d;

      d = (s32)((u32)base - ((u32)value << 16));
      if (d < 0) {
        d = (s32)(0u - (u32)d);
      }
      d = d > limit;
      if (d) {
        d = (s32)((u32)base - (((u32)value + 1u) << 16));
        if (d < 0) {
          d = (s32)(0u - (u32)d);
        }
        d = d > limit;
        if (d) {
advance:
          work[2]++;
        }
      }
    }
  }

  renderSignedScaleQuads();
}
