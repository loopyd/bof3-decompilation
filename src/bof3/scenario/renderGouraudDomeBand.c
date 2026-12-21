#include "bof3/bof3.h"
#include "gpu/prim.h"
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* Shared EXE helpers this overlay drawing helper reaches: the sine/cosine pair
 * used for the dome offsets, the projection scratch initializer and the point
 * projector that writes a two-halfword screen pair. */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
void func_801AFE18(void* arg0);
void func_801AFF04(const void* arg0, void* arg1);

/* @source 0x801F7660
 * @behavior Overlay-local drawing helper reached only from
 * renderCursorTickProgress (0x801F745C), which passes the work object's cursor
 * triple and its unsigned halfword timer. It first arms the GPU emitter the way
 * this overlay's drawing entry points do: GetTPage(0, 1, 0x3C0, 0) yields the
 * texture page installed on the packet published at g_PrimCursor through
 * SetDrawMode with dfe 0 and dtd 1, GpuAppendPrim(1, 0xC) queues the 0xC-byte
 * DR_MODE under OT slot 1, and func_801AFE18 initialises the 0x20-byte sort
 * scratch at sp+0x28. It derives a top polar angle, a bottom polar angle and
 * two grey vertex shades from the timer: while the low halfword stays below
 * 0x401 the top angle is the timer itself and its shade is 0x80, otherwise the
 * top angle clamps to 0x400 and its shade becomes (0x500 - timer) / 2; the
 * bottom angle is timer - 0x100 when that signed halfword is non-negative and
 * zero otherwise, with its shade (0x100 - timer) / 2 while the difference is
 * negative and zero after. It then runs sixteen azimuth steps from 0 in steps
 * of 0x100, emitting one semi-transparent 0x24-byte POLY_G4 per step at
 * g_PrimCursor: each quad's four vertices are projected with func_801AFF04
 * onto the vertex pairs at cursor offsets 0x08, 0x10, 0x18 and 0x20, the first
 * and third using the top polar angle and shade at the current and next
 * azimuth and the second and fourth using the bottom polar angle and shade at
 * those same two azimuths, each vertex offsetting the z argument and the x/y
 * arguments by the product of the sine/cosine pair at those angles times
 * three. Every quad is appended through GpuAppendPrim(1, 0x24).
 *
 * Evidence: the only in-image jal to 0x801F7660 is in
 * renderCursorTickProgress (0x801F745C), which hands it the work cursor words
 * at 0x34, 0x38 and 0x3C plus the unsigned halfword at 0x0C. The body opens
 * with GetTPage(0, 1, 0x3C0, 0), SetDrawMode on g_PrimCursor,
 * GpuAppendPrim(1, 0xC) and func_801AFE18(scratch), matching the drawing
 * prologues of the other overlay lifts; the quad size 0x24, the
 * SetPolyG4/SetSemiTrans pair and the x0/x1/x2/x3 cursor offsets match the
 * POLY_G4 layout used by the exact renderTranslucentGouraudQuad lift. The
 * timer parameter is unsigned 16-bit and the top-angle local is also unsigned
 * 16-bit: that pairing produces the original copy chain (v0 = s0, a0 = v0) and
 * the two separate 0xffff masks, one before the 0x401 bound and one after the
 * clamp, with the bottom sign extension leaving the raw halfword in v1 and the
 * shade division emitting the logical right shift the byte store observes.
 *
 * Levers: the data lever is ineligible because the span opens on its own
 * prologue, closes on jr $ra and holds 31 jal sites with no data blob; the
 * carve lever is ineligible because 0x801F7660 is one declared row ending at
 * the next declared entry 0x801F7A78; the clone lever is ineligible because a
 * masked and unmasked twin scan over all 396 extracted payloads under
 * out/binaries found no byte-identical twin for this span.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderGouraudDomeBand(
    s32 x, s32 y, s32 z, u16 timer) {
  POLY_G4* prim;
  VECTOR point;
  u8 scratch[0x20];
  u16 angleA;
  u16 angleB;
  u8 count;
  u16 topAngleValue;
  u16 topAngle;
  u16 bottomAngle;
  u8 topShade;
  u8 bottomShade;
  u16 tpage;

  tpage = GetTPage(0, 1, 0x3c0, 0);
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, tpage, 0);
  GpuAppendPrim(1, 0xc);
  func_801AFE18(scratch);

  topShade = 0x80;
  topAngleValue = timer;
  if ((u16)topAngleValue >= 0x401) {
    topShade = (0x500 - (u16)topAngleValue) / 2;
    topAngleValue = 0x400;
  }
  bottomAngle = timer - 0x100;
  bottomShade = 0;
  if ((s16)(timer - 0x100) < 0) {
    bottomShade = -((s16)(timer - 0x100)) / 2;
    bottomAngle = 0;
  }
  topAngle = (u16)topAngleValue;

  angleA = 0;
  angleB = 0x100;
  count = 0;
  do {
    prim = (POLY_G4*)g_PrimCursor;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);

    point.vx = x + (((mathSineFixed(topAngle) * 3 *
                         mathCosineFixed(angleA)) >> 12) << 4);
    point.vy = y + (((mathSineFixed(topAngle) * 3 *
                         mathSineFixed(angleA)) >> 12) << 4);
    point.vz = z + ((mathCosineFixed(topAngle) * 3) << 12);
    func_801AFF04(&point, &prim->x0);
    prim->r0 = topShade;
    prim->g0 = topShade;
    prim->b0 = topShade;

    point.vx = x + (((mathSineFixed(bottomAngle) * 3 *
                         mathCosineFixed(angleA)) >> 12) << 4);
    point.vy = y + (((mathSineFixed(bottomAngle) * 3 *
                         mathSineFixed(angleA)) >> 12) << 4);
    point.vz = z + ((mathCosineFixed(bottomAngle) * 3) << 12);
    func_801AFF04(&point, &prim->x1);
    prim->r1 = bottomShade;
    prim->g1 = bottomShade;
    prim->b1 = bottomShade;

    point.vx = x + (((mathSineFixed(topAngle) * 3 *
                         mathCosineFixed(angleB)) >> 12) << 4);
    point.vy = y + (((mathSineFixed(topAngle) * 3 *
                         mathSineFixed(angleB)) >> 12) << 4);
    point.vz = z + ((mathCosineFixed(topAngle) * 3) << 12);
    func_801AFF04(&point, &prim->x2);
    prim->r2 = topShade;
    prim->g2 = topShade;
    prim->b2 = topShade;

    point.vx = x + (((mathSineFixed(bottomAngle) * 3 *
                         mathCosineFixed(angleB)) >> 12) << 4);
    point.vy = y + (((mathSineFixed(bottomAngle) * 3 *
                         mathSineFixed(angleB)) >> 12) << 4);
    point.vz = z + ((mathCosineFixed(bottomAngle) * 3) << 12);
    func_801AFF04(&point, &prim->x3);
    prim->r3 = bottomShade;
    prim->g3 = bottomShade;
    prim->b3 = bottomShade;

    GpuAppendPrim(1, 0x24);
    angleA += 0x100;
    angleB += 0x100;
    count++;
  } while (count < 16);
}
