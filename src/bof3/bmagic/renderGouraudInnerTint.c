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
 * @status partial
 * @match 73.12
 * @residual One allocation-and-ordering residual, measured live on this source whose
 *           statement order, call order, constants and stores match the original
 *           at 744 of 736 bytes (136 of 184 instructions match). The loop
 *           optimizer moves the constant 1 that the six inner colour stores share
 *           out of the pass loop: the loop pass dump records the loop as 137 real
 *           instructions and prints the movable moved to the preheader, while the
 *           original keeps addiu v0,zero,1 inside the loop. The moved value takes
 *           the callee-saved $s6 for the whole pass, adding the s6 save/restore
 *           pair (the eight extra bytes once the phase pointer copy is included)
 *           and shifting the phase pointer, cell base and counter from the
 *           original registers to the adjacent ones. Live compiler dumps bound the
 *           cost test: with the loop at 137 real instructions a six-use constant
 *           is moved, four consecutive uses are not, and the same lifetime-6
 *           movable stops being moved only once the loop reaches 175 real
 *           instructions; chained colour stores, a held colour local, a shared
 *           sample local and explicit casts each compiled to the same 137
 *           instructions and the same move.
 */
void renderGouraudInnerTint(void) {
  u8 *work;
  POLY_G4 *prim;
  u16 *cells;
  s16 *phase;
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

  phase = (s16 *)&scratchpadAngleState;
  work = g_battle_work;
  *phase = 0;
  SPAD_REF(u16, 0x00) = work[0xB] * 2;
  SPAD_REF(u16, 0x02) = work[0xB] * 4;
  SPAD_REF(u16, 0x08) = 1;
  SPAD_REF(u16, 0x0A) = work[0xA] * 5;
  SPAD_REF(u16, 0x0C) = work[0xA] * 8;
  centreX = *(u16 *)(work + 0x2E);
  centreY = *(u16 *)(work + 0x30);

  i = 0;
  cells = (u16 *)(phase - 2);
  do {
    prim = (POLY_G4 *)g_PrimCursor;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);

    i++;
    prim->x0 = centreX + ((mathSineFixed(*phase) * phase[-2]) >> 12);
    prim->y0 = centreY + ((mathCosineFixed(*phase) * phase[-2]) >> 12);
    prim->x2 = centreX + ((mathSineFixed(*phase) * ((s16 *)cells)[1]) >> 12);
    prim->y2 = centreY + ((mathCosineFixed(*phase) * ((s16 *)cells)[1]) >> 12);
    *phase = i << 8;
    prim->x1 = centreX + ((mathSineFixed(*phase) * phase[-2]) >> 12);
    prim->y1 = centreY + ((mathCosineFixed(*phase) * phase[-2]) >> 12);
    prim->x3 = centreX + ((mathSineFixed(*phase) * ((s16 *)cells)[1]) >> 12);
    prim->y3 = centreY + ((mathCosineFixed(*phase) * ((s16 *)cells)[1]) >> 12);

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
  } while (i < 0x10);
}
