#include "bof3/bof3.h"
#include "gpu/prim.h"

#include <stdlib.h>

/* Active work record of this overlay, published through the scratchpad pointer
 * cell 0x1F800044. The cell is a variable rather than a constant address so that
 * each block reloads it, as the original does before the entry gate, before the
 * scroll/clamp block and before the projected quad pair.
 * @source 0x1F800044 @kind unknown
 */
extern u8* scratchpadWorkRecord;

/* Shared effect bank byte at 0x8014832E: bit 0x04 lets this panel draw at all.
 * @source 0x8014832E @kind unknown
 */
extern u8 D_8014832E;

/* Shared frame counter at 0x80143E6C. Its low nibble is the per-frame scroll
 * step of the entry block and its low five bits are the phase of the second
 * quad's size pulse.
 * @source 0x80143E6C @kind unknown */
extern u32 D_80143E6C;

/* Shared map row byte at 0x80104001, the vertical bound the entry clamp tests.
 * @source 0x80104001 @kind unknown */
extern u8 mapHeightState; /* @source 0x80104001 */

/* Shared overlay-focus halfwords at 0x8014930A/0x8014930E, the point the work
 * record halfwords 0x36/0x3A are compared against.
 * @source 0x8014930A @kind unknown */
extern s16 renderCellXState;
/* @source 0x8014930E @kind unknown */
extern s16 renderCellYState;

/* Four scratchpad vectors at 0x1F800014 that RotTransPers4 projects; the
 * original keeps their base in a saved register and writes the halfword lanes
 * through fixed addresses.
 * @source 0x1F800014 @kind data */
extern SVECTOR scratchpadVectors[]; /* @source 0x1F800014 */

/* Local helper at 0x80155560: stamps the texture window of the primitive from
 * its command word and layer index. */
/* @source 0x80155560 */
extern void func_80155560(u32 arg0, void* arg1, s32 arg2);

/* @source 0x801F477C
 * @behavior Two-layer scrolling textured panel of the work record published at
 * the scratchpad pointer cell 0x1F800044. The entry block runs once: while work
 * byte 0x02 is still zero it adds the low four bits of the shared frame counter
 * 0x80143E6C to the work halfword 0x3A and then stores the advanced byte, so the
 * two reads of byte 0x02 and the store order are that block's own.
 * The body returns unless bit 0x04 of the shared effect bank byte 0x8014832E is
 * set. It then derives the layer as work byte 0x0B minus 2, advances the scroll
 * word 0x38 by 0x800 plus the layer shifted left ten, and clamps the work
 * halfword 0x3A to -8 once the shared map byte 0x80104001 plus 8 no longer
 * exceeds it. A second gate follows on the reloaded record: the body returns
 * when both |0x8014930A - halfword 0x36| and |0x8014930E - halfword 0x3A| are
 * at least 0x1A, so it draws only near the shared overlay focus point.
 * It projects two POLY_FT4 quads over the scratchpad vectors at 0x1F800014,
 * both centred on the work words 0x34/0x38 shifted right nine and biased by
 * -0x3FC0, with a halfsize of (2 - layer) shifted left eight. The first quad
 * sits on z 0 and the second one repeats the same screen footprint on
 * z -0x300 with the halfsize grown by |0x0F - (frame counter & 0x1F)|, so the
 * two layers pulse apart. Each quad is stamped with SetPolyFT4 and SetShadeTex
 * with a zero argument, projected through RotTransPers4 into the primitive's
 * four sxy slots, has its texture window written by func_80155560 with the layer
 * in the low bits (0xBB28A100 for the z-0 layer, 0xBB509100 for the z-0x300
 * layer) and is appended by appendRenderPrim at 0x28 bytes, to ordering table slot
 * 5 for the far layer and slot 4 for the near one. Takes no arguments and
 * returns nothing. Its 0x58-byte frame holds the set-up RotTransPers4 arguments
 * and the two long projection results at +0x10 through +0x2F and keeps
 * $ra,$fp,$s0-$s7 across the calls.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderLayerNearFocus(void) {
  u8*       work;
  POLY_FT4* prim;
  SVECTOR*  vertices;
  SVECTOR*  topRight;
  SVECTOR*  bottomLeft;
  SVECTOR*  bottomRight;
  s32       layer;
  u32       scroll;
  s32       half;
  s32       pulsedHalf;
  s32       x;
  s32       y;
  long      depth;
  long      flag;

  work = scratchpadWorkRecord;
  if (FIELD_REF(volatile u8, work, 0x02u) == 0) {
    u8 count;
    u8 next;

    count = FIELD_REF(volatile u8, work, 0x02u);
    next = count + 1;
    FIELD_REF(u16, work, 0x3au) += D_80143E6C & 0xfu;
    FIELD_REF(volatile u8, work, 0x02u) = next;
  }
  if ((D_8014832E & 4) == 0) {
    return;
  }

  {
    u8* scrollWork;
    u32 biasedScroll;

    scrollWork = scratchpadWorkRecord;
    layer = (s32)FIELD_REF(u8, scrollWork, 0x0bu) - 2;
    scroll = FIELD_REF(u32, scrollWork, 0x38u);
    biasedScroll = scroll + 0x800;
    FIELD_REF(u32, scrollWork, 0x38u) = biasedScroll + ((u32)layer << 10);
    if (mapHeightState + 8 < FIELD_REF(s16, scrollWork, 0x3au)) {
      FIELD_REF(s16, scrollWork, 0x3au) = -8;
    }
  }

  work = scratchpadWorkRecord;
  if (abs(renderCellXState - FIELD_REF(s16, work, 0x36u)) >= 0x1a &&
      abs(renderCellYState - FIELD_REF(s16, work, 0x3au)) >= 0x1a) {
    return;
  }

  prim = (POLY_FT4*)g_PrimCursor;
  x = (FIELD_REF(s32, work, 0x34u) >> 9) - 0x3fc0;
  y = (FIELD_REF(s32, work, 0x38u) >> 9) - 0x3fc0;
  SetPolyFT4(prim);
  SetShadeTex(prim, 0);

  vertices = scratchpadVectors;
  topRight = vertices + 1;
  bottomLeft = vertices + 2;
  bottomRight = vertices + 3;
  half = (2 - layer) << 8;
  vertices[0].vx = x - half;
  scratchpadVectors[0].vy = y - half;
  scratchpadVectors[0].vz = 0;
  vertices[1].vx = x + half;
  scratchpadVectors[1].vy = y - half;
  scratchpadVectors[1].vz = 0;
  vertices[2].vx = x - half;
  scratchpadVectors[2].vy = y + half;
  scratchpadVectors[2].vz = 0;
  vertices[3].vx = x + half;
  scratchpadVectors[3].vy = y + half;
  scratchpadVectors[3].vz = 0;

  RotTransPers4(vertices, topRight, bottomLeft, bottomRight,
                (long*)((u8*)prim + 8), (long*)((u8*)prim + 0x10),
                (long*)((u8*)prim + 0x18), (long*)((u8*)prim + 0x20), &depth,
                &flag);
  func_80155560(layer | 0xbb28a100u, (void*)prim, 1);
  GpuAppendPrim(5, 0x28);

  prim = (POLY_FT4*)g_PrimCursor;
  SetPolyFT4(prim);
  SetShadeTex(prim, 0);

  scratchpadVectors[0].vz = -0x300;
  scratchpadVectors[1].vz = -0x300;
  scratchpadVectors[2].vz = -0x300;
  scratchpadVectors[3].vz = -0x300;
  pulsedHalf = half + abs(0xf - (D_80143E6C & 0x1fu));
  vertices[0].vx = x - pulsedHalf;
  scratchpadVectors[0].vy = y - pulsedHalf;
  vertices[1].vx = x + pulsedHalf;
  scratchpadVectors[1].vy = y - pulsedHalf;
  vertices[2].vx = x - pulsedHalf;
  scratchpadVectors[2].vy = y + pulsedHalf;
  vertices[3].vx = x + pulsedHalf;
  scratchpadVectors[3].vy = y + pulsedHalf;

  RotTransPers4(vertices, topRight, bottomLeft, bottomRight,
                (long*)((u8*)prim + 8), (long*)((u8*)prim + 0x10),
                (long*)((u8*)prim + 0x18), (long*)((u8*)prim + 0x20), &depth,
                &flag);
  func_80155560(layer | 0xbb509100u, (void*)prim, 1);
  GpuAppendPrim(4, 0x28);
}
