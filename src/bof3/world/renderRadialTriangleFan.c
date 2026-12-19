#include "bof3/bof3.h"
#include "gpu/prim.h"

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
s32 mathCosineFixed(s32 arg0);
s32 mathSineFixed(s32 arg0);

/* Shared primitive opener of the main executable: seeds the cursor primitive
 * as a POLY_G3 before this body fills its three vertices. */
void seedTrianglePrimitive(void* arg0);

void appendRenderPrim(u8 arg0, u8 arg1);

/* @source 0x801F352C
 * @behavior Draws a semi-transparent Gouraud triangle fan around the projection
 *           of arg0 with the converted extent arg1. It fills the 0x20-byte
 *           projection scratch through func_801AFE18, projects arg0 into the
 *           first screen pair through func_801AFF04, converts the size pair
 *           whose first halfword is arg1 through func_801AFFD8 and takes that
 *           converted first halfword plus the low bit of the shared frame
 *           counter 0x80143E6C as the signed radius. It then runs 32 passes of
 *           one semi-transparent POLY_G3 emission at the g_PrimCursor primitive:
 *           each pass seeds the primitive through seedTrianglePrimitive, turns
 *           semi-transparency on, writes the projected centre as vertex 0,
 *           turns the phase by 0x80, takes vertex 1 at the current phase and
 *           vertex 2 at the already advanced phase through mathCosineFixed for x
 *           and mathSineFixed for y with all products shifted down by twelve and
 *           added to the projected centre, writes arg2 as the first colour
 *           triplet and arg3 as the other two, and queues the 0x1C-byte packet
 *           under ordering-table slot 1. The loop ends once the unsigned 16-bit
 *           phase reaches 0x1000. Takes four arguments, returns nothing and
 *           uses a 0x68-byte frame that keeps $ra and $s0-$s6; the screen pairs
 *           and scratch hold the projected centre, the size conversion and the
 *           projection scratch. The roles of the callees and of the two colour
 *           bytes stay described by address and operand.
 * @status partial
 * @match 98.11
 * @residual The remaining two instruction positions are a scheduling reorder in
 *           the first vertex block: the original computes the u16 angle cast
 *           and call argument move before the first screen load and store,
 *           while this candidate issues the first load before the cast and
 *           delays the argument move to the second load delay slot. The
 *           instruction count and size match the original exactly.
 */
void renderRadialTriangleFan(
    const void* origin, s16 extent, u8 centre_colour, u8 rim_colour) {
  RadialFanScreenPoint screen[3];
  u8 scratch[0x20];
  POLY_G3* prim;
  s32 temp_lo_1;
  s32 temp_lo_2;
  s32 wrapped;
  s32 next;
  s32 angle;
  s16 radius;

  func_801AFE18(scratch);
  func_801AFF04(origin, &screen[0]);
  screen[1].x = extent;
  func_801AFFD8(origin, &screen[1], &screen[2]);
  angle = 0;
  radius = (s16)(screen[2].x + (D_80143E6C & 1));
  do {
    prim = (POLY_G3*)g_PrimCursor;
    seedTrianglePrimitive(prim);
    SetSemiTrans(prim, 1);
    do {
      next = angle + 0x80;
    } while (0);
    wrapped = next & 0xFFF;
    {
      u16 current = angle;

      prim->x0 = screen[0].x;
      prim->y0 = screen[0].y;
      prim->x1 = screen[0].x + ((radius * mathCosineFixed(current)) >> 12);
      prim->y1 = screen[0].y + ((radius * mathSineFixed(current)) >> 12);
    }
    temp_lo_1 = radius * mathCosineFixed((u16)wrapped);
    angle = next;
    prim->x2 = screen[0].x + (temp_lo_1 >> 12);
    temp_lo_2 = radius * mathSineFixed((u16)wrapped);
    prim->y2 = screen[0].y + (temp_lo_2 >> 12);
    prim->r0 = centre_colour;
    prim->g0 = centre_colour;
    prim->b0 = centre_colour;
    prim->r1 = rim_colour;
    prim->g1 = rim_colour;
    prim->b1 = rim_colour;
    prim->r2 = rim_colour;
    prim->g2 = rim_colour;
    prim->b2 = rim_colour;
    appendRenderPrim(1, 0x1C);
  } while ((u16)angle < 0x1000u);
}
