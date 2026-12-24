#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-object pointer cell at 0x1F800044. This body reads the cell
 * once, after the draw-mode packet is linked and the phase cell address is
 * formed, and reaches the work record through that one load: the radius and
 * tint byte reads, the two centre halfwords at 0x2E and 0x30 all use the same
 * register. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad radius cell at 0x1F800000, the band inner radius, and phase cell
 * at 0x1F800004. The body publishes the inner radius and the phase once before
 * the loop and materialises the phase cell address once, carrying it into the
 * loop where it reads, stores and re-reads the phase around the second vertex
 * pair. The outer radius at 0x1F800002 and the tint cells at 0x1F800008,
 * 0x1F80000A and 0x1F80000C are reached from a base one cell below the phase,
 * so the radius pair stays two live named rows and the loop works through
 * them. */
extern u16 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */
extern u16 scratchpadAngleState; /* @source 0x1F800004 @kind data */

/* Shared phase samplers of the main executable, bound by this target's
 * generated undefined_funcs_auto.txt. Both take a 12-bit phase and return a
 * fixed-point sample in the scale the `>> 12` products below divide by; the
 * bmagic fan siblings declare the same pair with the same prototypes. */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

/* Shared graphic-type query feeding the draw-mode texture page argument. */
s32 GetGraphType(void);

/* @source 0x801EFFE8
 * @behavior Overlay draw step called by bare jal from the local draw
 *           dispatcher at 0x801EEE7C, which calls it immediately after the
 *           sibling step at 0x801EFD04; it reads no incoming register, so it
 *           takes no arguments and returns nothing. It picks the draw-mode
 *           texture page, 0xA5 when GetGraphType returns 1 and again 0xA5 when a
 *           second call returns 2, 0x35 otherwise, calling the query once per
 *           test with no cached result, arms SetDrawMode on the primitive cursor
 *           g_PrimCursor with dfe 0, dtd 1 and a null RECT, and links that
 *           0xC-byte packet under ordering-table slot 3. It then publishes the
 *           band state in scratchpad: the phase 0 at 0x1F800004, the inner
 *           radius twice work byte 0xB at 0x1F800000, the outer radius four
 *           times that byte at 0x1F800002, the constant 1 at 0x1F800008, and the
 *           tints at 0x1F80000A and 0x1F80000C holding work byte 0xA scaled by
 *           five and by eight.
 *           It emits sixteen translucent Gouraud quads into ordering-table slot
 *           3 at 0x24 bytes each, all four vertices measured from the work
 *           record's unsigned halfwords 0x2E and 0x30. Vertices 0 and 1 sit on
 *           the inner radius and vertices 2 and 3 on the outer radius; the
 *           first pair is sampled at the phase published on the previous pass
 *           and the second at the phase advanced by 0x100 per pass, so the
 *           sixteen passes 0x100 to 0x1000 close the ring. The inner pair,
 *           vertices 0 and 1, takes its colour from the three stored cells at
 *           0x1F800008, 0x1F80000A and 0x1F80000C, while the outer pair,
 *           vertices 2 and 3, takes the constant 1 in every channel.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderGouraudInnerTint(void) {
  u8 *work;
  POLY_G4 *prim;
  u16 *cells;
  s16 *phase;
  s16 *startPhase;
  u16 centreX;
  u16 centreY;
  s32 graph;
  s32 i;

  if (GetGraphType() == 1) {
    graph = 0xA5;
  } else if (GetGraphType() == 2) {
    graph = 0xA5;
  } else {
    graph = 0x35;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, graph, 0);
  GpuAppendPrim(3, 0xC);

  startPhase = (s16 *)&scratchpadAngleState;
  work = g_battle_work;
  *startPhase = 0;
  SPAD_REF(u16, 0x00) = work[0xB] * 2;
  SPAD_REF(u16, 0x02) = work[0xB] * 4;
  SPAD_REF(u16, 0x08) = 1;
  SPAD_REF(u16, 0x0A) = work[0xA] * 5;
  SPAD_REF(u16, 0x0C) = work[0xA] * 8;
  centreX = *(u16 *)(work + 0x2E);
  centreY = *(u16 *)(work + 0x30);

  i = 0;
  phase = startPhase;
  cells = (u16 *)(phase - 2);
  do {
    prim = (POLY_G4 *)g_PrimCursor;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);

    {
      s32 sample = mathSineFixed(*phase);
      s32 offset = (sample * phase[-2]) >> 12;
      s32 position = centreX + offset;

      prim->x0 = position;
    }
    {
      s32 sample = mathCosineFixed(*phase);
      s32 offset = (sample * phase[-2]) >> 12;
      s32 position = centreY + offset;

      prim->y0 = position;
    }
    {
      s32 sample = mathSineFixed(*phase);
      s32 offset = (sample * ((s16 *)cells)[1]) >> 12;
      s32 position = centreX + offset;

      prim->x2 = position;
    }
    {
      s32 sample = mathCosineFixed(*phase);
      s32 offset = (sample * ((s16 *)cells)[1]) >> 12;
      s32 position = centreY + offset;

      prim->y2 = position;
    }
    *phase = (i + 1) << 8;
    {
      s32 sample = mathSineFixed(*phase);
      s32 offset = (sample * phase[-2]) >> 12;
      s32 position = centreX + offset;

      prim->x1 = position;
    }
    {
      s32 sample = mathCosineFixed(*phase);
      s32 offset = (sample * phase[-2]) >> 12;
      s32 position = centreY + offset;

      prim->y1 = position;
    }
    {
      s32 sample = mathSineFixed(*phase);
      s32 offset = (sample * ((s16 *)cells)[1]) >> 12;
      s32 position = centreX + offset;

      prim->x3 = position;
    }
    {
      s32 sample = mathCosineFixed(*phase);
      s32 offset = (sample * ((s16 *)cells)[1]) >> 12;
      s32 position = centreY + offset;

      prim->y3 = position;
    }

    prim->r0 = cells[4];
    prim->g0 = cells[5];
    prim->b0 = cells[6];
    prim->r1 = cells[4];
    prim->g1 = cells[5];
    prim->b1 = cells[6];
    prim->r2 = 1;
    prim->g2 = 1;
    prim->b2 = 1;
    prim->r3 = 1;
    prim->g3 = 1;
    prim->b3 = 1;

    GpuAppendPrim(3, 0x24);
  } while (++i < 0x10);
}
