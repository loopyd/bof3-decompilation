#include "bof3/bof3.h"
#include "gpu/prim.h"
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

typedef struct RadialFanScreenPoint {
  u16 x;
  u16 y;
  u16 unk_04;
  u16 unk_06;
} RadialFanScreenPoint;

/* Shared frame counter of the resident main executable, bound by the generated
 * undefined_syms_auto row. Only its low bit is read. */
extern s32 D_80143E6C;

/* Shared projection scratch filler of the main executable. */
void func_801AFE18(void* arg0);

/* Shared projector of the main executable: projects the three-word point at
 * arg0 into the halfword pair at arg1. */
void func_801AFF04(const void* arg0, void* arg1);

/* Shared size-pair converter of the main executable: converts the halfword pair
 * at arg1 through the transform of arg0 into the pair at arg2. */
void func_801AFFD8(const void* arg0, void* arg1, void* arg2);

/* Shared rotation pair of the main executable: 12-bit angle samples in the
 * fixed-point scale the >> 12 products below divide out. */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */

/* Shared primitive opener of the main executable: seeds the cursor primitive
 * as a POLY_G3 before this body fills its three vertices. */
void seedTrianglePrimitive(void* arg0); /* @source 0x8017A97C */

/* @source 0x801F2DB4
 * @behavior Translucent Gouraud triangle fan of this overlay: fills its
 *           0x20-byte projection scratch through func_801AFE18, projects the
 *           three-word world position handed as arg0 into the first screen
 *           entry through func_801AFF04, stores the signed halfword extent arg1
 *           into the first halfword of the second entry and converts that size
 *           pair at the same depth into the third entry through func_801AFFD8.
 *           The fan radius is the converted unsigned halfword of that third
 *           entry plus twice the low bit of the shared frame counter
 *           D_80143E6C, taken as a signed halfword because the rotation
 *           products below are signed multiplies. It then runs 32 passes of one
 *           semi-transparent POLY_G3 at the g_PrimCursor primitive: each pass
 *           seeds the primitive through seedTrianglePrimitive, turns semi-transparency
 *           on, writes the projected centre as vertex 0, takes vertex 1 at the
 *           unsigned halfword phase and vertex 2 at the already advanced phase
 *           masked to 0xFFF through mathCosineFixed for x and mathSineFixed for y
 *           with both products shifted down by twelve and added to the
 *           projected centre, writes arg2 in all three channels of the first
 *           colour triplet and arg3 in all three channels of the other two
 *           triplets, and queues the 0x1C-byte packet under ordering-table slot
 *           1 through GpuAppendPrim. The phase advances by 0x80 per pass and the
 *           loop ends once the unsigned halfword phase reaches 0x1000. Takes
 *           four arguments, returns nothing and keeps a 0x68-byte frame holding
 *           three 8-byte screen entries at 0x10, the 0x20-byte projection
 *           scratch at 0x28 and $ra with $s0-$s6 from 0x48 to 0x64.
 *
 * Evidence: the 0x1AC-byte span at 0x801F2DB4 equals the whole 0x1A4-byte body
 * of world02/area103/13 at 0x801F352C word for word once one extra word at
 * 0x801F2E24 (`sll $v1, $v1, 1`, the doubled frame-parity term of the radius)
 * is inserted. That sibling is lifted at
 * src/bof3/world/renderRadialTriangleFan.c, whose statement order, operand
 * forms, cast placement and declaration style this seed takes, while this
 * function's radius increment and its func_801AFE18 scratch call come from its
 * own bytes. A payload scan for the 428-byte span over out/binaries returned
 * only this target at offset 0x1B4, so the clone lever is declined. The data
 * lever is declined because the range opens with `addiu $sp, $sp, -0x68`, holds
 * ten `jal` sites and closes with `jr $ra`; the carve lever is declined because
 * the span is one declared row from offset 0x1B4 to the next declared entry
 * renderFadingGouraudRing at 0x360. The only in-payload caller is
 * renderPositionGouraudDisc at 0x801F31F4, which hands it the frame VECTOR
 * descriptor, its signed halfword extent and the centre and rim colours 0x60
 * and 0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRadialTriangleFan(
    VECTOR* pos, s16 extent, u8 centre_colour, u8 rim_colour) {
  RadialFanScreenPoint screen[3];
  u8 scratch[0x20];
  POLY_G3* prim;
  s16 radius;
  u16 phase;
  u16 next;

  func_801AFE18(scratch);
  func_801AFF04(pos, &screen[0]);
  screen[1].x = extent;
  func_801AFFD8(pos, &screen[1], &screen[2]);
  radius = (s16)(screen[2].x + ((D_80143E6C & 1) << 1));
  phase = 0;
  do {
    prim = (POLY_G3*)g_PrimCursor;
    seedTrianglePrimitive(prim);
    SetSemiTrans(prim, 1);
    next = (phase + 0x80) & 0xFFF;
    prim->x0 = screen[0].x;
    prim->y0 = screen[0].y;
    prim->x1 = (u16)(screen[0].x + ((radius * mathCosineFixed(phase)) >> 12));
    prim->y1 = (u16)(screen[0].y + ((radius * mathSineFixed(phase)) >> 12));
    phase += 0x80;
    prim->x2 = (u16)(screen[0].x + ((radius * mathCosineFixed(next)) >> 12));
    prim->y2 = (u16)(screen[0].y + ((radius * mathSineFixed(next)) >> 12));
    prim->r0 = centre_colour;
    prim->g0 = centre_colour;
    prim->b0 = centre_colour;
    prim->r1 = rim_colour;
    prim->g1 = rim_colour;
    prim->b1 = rim_colour;
    prim->r2 = rim_colour;
    prim->g2 = rim_colour;
    prim->b2 = rim_colour;
    GpuAppendPrim(1u, 0x1Cu);
  } while (phase < 0x1000);
}
