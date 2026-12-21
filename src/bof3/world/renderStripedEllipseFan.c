#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Shared frame counter of the resident main executable, bound by the shared
 * map. The body reads it as an unsigned word, shifts it right by two and tests
 * bit zero. */
extern u32 D_80143E6C;

/* Two fixed-point cell coordinates of the resident main executable, bound by
 * the target generated undefined-symbol rows and passed unchanged as the two
 * coordinate arguments of the grid-cell primitive linker. */
extern s32 workPointXState; /* @source 0x801469EC */
extern s32 workPointYState; /* @source 0x801469F0 */

/* Shared angular helpers of the resident main executable: the cosine sample at
 * 0x801783C8 and the sine sample at 0x801782FC of a 12-bit phase, in the same
 * fixed-point scale as the >> 12 products below. */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */

/* Shared libgpu POLY_F3 setter at 0x8017A954: it writes the four-word packet
 * header and the flat-triangle primitive code before the body fills the
 * vertex and colour fields. */
void initFlatTrianglePacket(void* arg0); /* @source 0x8017A954 */

/* Shared grid-cell primitive linker at 0x80155A08: it links the primitive at
 * g_PrimCursor into the cell list for the two passed coordinate words and kind
 * and advances the cursor by the passed size class. */
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* @source 0x801F3400
 * @behavior Overlay ring drawing routine called by the exact step handlers
 *           stateTickReset at 0x801F3284 and stateTickCountdown at 0x801F333C
 *           with the shared ring centre from their work record (the shared
 *           seeds at 0x801469E6 and 0x801469E8) and the two stepped extents at
 *           record words +0x0C and +0x10. It takes four signed halfword
 *           arguments: the centre coordinates in arg0 and arg1, and the x and
 *           y extents in arg2 and arg3; it returns nothing. It first computes
 *           the phase-zero rim offsets as the cosine sample 0x801783C8 times
 *           the x extent and the sine sample 0x801782FC times the y extent,
 *           each product shifted right by twelve and kept in the two signed
 *           16-bit offset cells. It then runs 32 iterations, one per 0x80 step
 *           of the 0x1000 circle: each iteration reads the primitive cursor
 *           g_PrimCursor, seeds it as a POLY_F3 through 0x8017A954, advances
 *           the phase by 0x80, writes the centre as vertex 0, adds the previous
 *           offsets as vertex 1, computes the offsets of the advanced phase
 *           with the cosine and sine samples scaled by the two extents and
 *           shifted right by twelve, writes the centre plus those offsets as
 *           vertex 2, fills the colour bytes with 0xFF in all three channels
 *           when bit two of the shared frame counter 0x80143E6C equals the
 *           low bit of the iteration index and with red 0xFF, green 0 and
 *           blue 0 otherwise, increments the index, and links the
 *           0x14-byte primitive at the shared cell coordinates 0x801469EC and
 *           0x801469F0 with kind 0xC through 0x80155A08. The loop ends once the
 *           unsigned 16-bit index reaches 0x20. Its 0x40-byte frame holds the
 *           two 16-bit offsets at 0x10 and 0x12, the ten saved registers and
 *           $ra.
 *
 * Evidence from the original bytes at 0x801F3400: the whole 0x1B0-byte span
 * opens with addiu sp,sp,-0x40 and closes with jr $ra, so the data lever is
 * ineligible; it is one declared row from 0x801F3400 to the next declared
 * entry at 0x801F35B0, so the carve lever is ineligible. A scan of every
 * extracted payload under out/binaries for this span found only this target at
 * offset 0x800 both byte for byte and with every jal and j immediate masked,
 * and an opcode/register-normalized scan over the same payloads found no
 * matching block of 16 instructions, so the clone lever is ineligible. The
 * prologue saves s0 to s7, fp and ra; the phase-zero pair jal 0x801783C8 and
 * jal 0x801782FC gets a zero argument through the branch delay slots and
 * stores the shifted products with sh to stack offsets 0x10 and 0x12; the
 * loop reloads g_PrimCursor each iteration, passes it to jal 0x8017A954 with
 * a0 set in the delay slot, advances the phase by 0x80 with andi 0xFFFF at its
 * use, writes primitive offsets 0x8/0xA/0xC/0xE, calls the two angular helpers
 * with the masked phase, writes the shifted products to the stack slots and
 * primitive offsets 0x10/0x12, reads the primitive offsets with lhu, loads
 * 0x80143E6C with srl 2 and andi 1, compares it with the andi 1 index through
 * beq to the all-0xFF arm, increments the index, and links kind 0xC size 0x14
 * at the two loaded cell words. The signed-halfword parameter types reproduce
 * the entry save order and the centre-first addu operand order of the original
 * bytes, and the two-offset array reproduces the lhu reloads of the two
 * halfword stack cells; the initial s32-parameter scalar seeds measured
 * 45/108 and 100/108 with a swapped prologue and reversed addu operands before
 * these two placement facts were applied.
 *
 * Name evidence: the two callers pass the work record centre seeds and stepped
 * extents, the 32 iterations complete the 0x1000 phase circle in 0x80 steps,
 * and the colour arm alternates between white and red on the index parity, so
 * the routine renders a striped elliptical triangle fan.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderStripedEllipseFan(s16 centerX, s16 centerY, s16 radiusX,
                             s16 radiusY) {
  POLY_F3* primitive;
  s16 offsets[2];
  u16 angle;
  u16 index;

  offsets[0] = (radiusX * mathCosineFixed(0)) >> 12;
  offsets[1] = (radiusY * mathSineFixed(0)) >> 12;
  angle = 0;
  index = 0;
  do {
    primitive = (POLY_F3*)g_PrimCursor;
    initFlatTrianglePacket(primitive);
    angle += 0x80u;
    primitive->x0 = centerX;
    primitive->y0 = centerY;
    primitive->x1 = centerX + offsets[0];
    primitive->y1 = centerY + offsets[1];
    offsets[0] = (radiusX * mathCosineFixed(angle)) >> 12;
    offsets[1] = (radiusY * mathSineFixed(angle)) >> 12;
    primitive->x2 = centerX + offsets[0];
    primitive->y2 = centerY + offsets[1];
    if (((D_80143E6C >> 2) & 1u) != (index & 1u)) {
      primitive->r0 = 0xFF;
      primitive->g0 = 0;
      primitive->b0 = 0;
    } else {
      primitive->r0 = 0xFF;
      primitive->g0 = 0xFF;
      primitive->b0 = 0xFF;
    }
    index += 1u;
    linkGridPrimitive(workPointXState, workPointYState, 0xC, 0x14);
  } while (index < 0x20u);
}
