#include "bof3/bof3.h"
#include "gpu/prim.h"
#include <stdlib.h>

/* Effect transform of this overlay's data run at 0x801EFA9C, read here through
 * one typed view: the three origin words at +0x00/+0x04/+0x08 that the overlay
 * init 0x801EECA4 publishes, the unnamed word at +0x0C, the ring radius at
 * +0x10, the burst radius at +0x12 that this body loads signed and multiplies
 * by both phase sampler answers, and the fan angle at +0x14 that this body
 * loads unsigned as the initial phase of its 128-step trail. */
typedef struct BmagicMagic15003EffectState {
  s32 x;
  s32 y;
  s32 z;
  s32 unk_0C;
  s16 radius;
  s16 burstRadius;
  u16 fanAngle;
} BmagicMagic15003EffectState;

extern BmagicMagic15003EffectState effectOriginState; /* @source 0x801EFA9C @kind data */

/* Two consecutive projected trail samples at 0x801EFAF8, the buffer this body
 * shifts down by one 0x1C-byte sample each step and hands to the segment draw
 * 0x801EF324. Each sample holds the three point words the projector consumes
 * at +0x00/+0x04/+0x08, the word at +0x0C that the copy carries along, and the
 * three projected screen pairs at +0x10 (x - 0x8000), +0x14 (x) and +0x18
 * (x + 0x8000) that the helper 0x801EF2C0 writes. */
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

extern BmagicMagic15003TrailSamples D_801EFAF8; /* @source 0x801EFAF8 @kind data */

/* Shared projection scratch initialiser at 0x801AFE18, called with no argument
 * here: its incoming register value is passed through untouched. */
void func_801AFE18(void); /* @source 0x801AFE18 */

/* Shared phase samplers at 0x801783C8 and 0x801782FC: the cosine and sine of a
 * 12-bit phase in the fixed-point scale the >> 4 and << 4 products below undo,
 * the same pairing this overlay's ring and side passes use. */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */

/* Projection helper of this overlay at 0x801EF2C0: it projects the three point
 * words at arg0 and the same point with 0x8000 subtracted and added to x into
 * the three screen pairs at arg0+0x10, arg0+0x14 and arg0+0x18. */
void callWithShiftedOffsets(void *point); /* @source 0x801EF2C0 */

/* Segment draw of this overlay at 0x801EF324, lifted in
 * src/bof3/bmagic/renderTrailSegment.c: it emits the two translucent quads and
 * the centre line linking the previous and current samples of arg0. */
void renderTrailSegment(BmagicMagic15003TrailSamples *samples); /* @source 0x801EF324 */

/* @source 0x801EF4E0
 * @behavior Draws the burst trail pass of this overlay's effect frame, the
 *   second draw pass of renderOverlayFrame 0x801EF254 after the ring pass
 *   0x801EF040. It primes the shared projector through func_801AFE18, then
 *   computes one projected sample at 0x801EFB14 from the effect transform:
 *   x is the origin word 0x801EFA9C, y is the origin word 0x801EFAA0 plus
 *   the signed burst radius 0x801EFAAE times mathCosineFixed of the initial fan
 *   angle 0x801EFAB0 shifted right four, and z is the origin word 0x801EFAA4
 *   plus that radius times mathSineFixed of the same angle shifted left four.
 *   The helper 0x801EF2C0 projects that point into the three screen pairs of
 *   the current sample.
 *   It then runs 128 iterations, each shifting the current sample into the
 *   previous sample buffer at 0x801EFAF8, advancing the angle by 0x80 and the
 *   drifting x coordinate by a step that starts at 0x1000 and grows by 0x40
 *   per iteration, and writing the next current x as that coordinate plus
 *   (rand() & 0xFFF) << 4 minus 0x8000. The current y and z repeat the radius
 *   products around the fresh angle and the origin words, the helper
 *   0x801EF2C0 projects the point again, and renderTrailSegment 0x801EF324
 *   emits the segment between the previous and current samples. The loop ends
 *   when the unsigned counter reaches 0x80. It takes no arguments, returns
 *   nothing and its 0x30-byte frame saves $ra and $s0 through $s6.
 *   Levers: the data lever is declined because the span opens on its own
 *   prologue, closes on jr $ra and is absent from this target's data-candidate
 *   report; the carve lever is declined because it is one declared row from its
 *   own entry to the next declared entry 0x801EF6B0; the clone lever is declined
 *   because no window of the payloads under out/binaries equals these 464 bytes
 *   and none differs in sixteen bytes or fewer.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderBurstTrail(void) {
  s32 x;
  s32 step;
  u16 angle;
  u16 count;

  func_801AFE18();
  angle = effectOriginState.fanAngle;
  x = effectOriginState.x;
  D_801EFAF8.current.x = x;
  D_801EFAF8.current.y = effectOriginState.y +
      ((effectOriginState.burstRadius * mathCosineFixed(angle)) >> 4);
  D_801EFAF8.current.z = effectOriginState.z +
      ((effectOriginState.burstRadius * mathSineFixed(angle)) << 4);
  callWithShiftedOffsets(&D_801EFAF8.current);
  step = 0x1000;
  count = 0;
  do {
    D_801EFAF8.previous = D_801EFAF8.current;
    angle += 0x80;
    x += step;
    D_801EFAF8.current.x = x + ((rand() & 0xFFF) << 4) - 0x8000;
    D_801EFAF8.current.y = effectOriginState.y +
        ((effectOriginState.burstRadius * mathCosineFixed(angle)) >> 4);
    D_801EFAF8.current.z = effectOriginState.z +
        ((effectOriginState.burstRadius * mathSineFixed(angle)) << 4);
    step += 0x40;
    count++;
    callWithShiftedOffsets(&D_801EFAF8.current);
    renderTrailSegment(&D_801EFAF8);
  } while (count < 0x80);
}
