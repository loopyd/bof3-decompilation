#include "bof3/bof3.h"
#include "gpu/prim.h"

#include <stdlib.h>

void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* Scratchpad vector deck at 0x1F800014: the four quad corners the inner loop
 * builds and the per-layer center projection. The four vx halfwords are
 * written through this symbol base while the vy and vz lanes are stored
 * through the fixed scratchpad addresses below, so both access forms appear
 * in the original. */
extern SVECTOR scratchpadVectors[]; /* @source 0x1F800014 @kind data */

extern volatile u16 workScreenY; /* @source 0x1F800036 @kind data */

/* Scratchpad screen pair at 0x1F800034 written by the per-layer RotTransPers.
 * The x halfword is read through this array while the y halfword at 0x36 is
 * read through its absolute fixed address. */
extern u16 projectedScreenPairState[]; /* @source 0x1F800034 @kind data */

/* Shared frame counter whose low three bits select the per-layer angle seed
 * and whose unsigned division by three feeds the center quad half size. */
extern u32 D_80143E6C; /* @source 0x80143E6C @kind data */

/* Shared fixed-point phase rotator of the main executable: returns the signed
 * sine sample of a 12-bit phase. */
extern s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */

/* Shared primitive linker at 0x80155A08: links the primitive at the shared
 * cursor and advances it by the given size. */
extern void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* Shared graphic-type query used for the texture page selection. */
s32 GetGraphType(void);

/* @source 0x801F369C
 * @behavior Overlay draw routine called by advanceRampCounter with the ramp
 *           intensity in its single argument. It draws three layers; each
 *           layer runs eight textured quads and then one centered quad. The
 *           outer loop reads the shared frame counter D_80143E6C, keeps its
 *           low three bits as the per-layer phase seed and walks a layer base
 *           from -0x2120 upward by 0x60. For each inner step it takes a fresh
 *           POLY_FT4 at g_PrimCursor, seeds it with SetPolyFT4, clears
 *           SetShadeTex and sets SetSemiTrans, computes the quad half size
 *           2*(frame & 7) + 16*i + 0x18 and the row index (frame & 7) + 8*i,
 *           calls the shared phase rotator mathSineFixed on that row index
 *           shifted left four and keeps its arithmetic shift right five as the
 *           tilt sample. The four scratchpad vectors at 0x1F800014 take the
 *           corners x spanning -0x1F40 +- half size and y spanning the layer
 *           base +- half size, both tilted by the sample (the y corner also by
 *           sample * (layer - 1)), at depth -0x190 - 8*(frame & 7) - 64*i; the
 *           four vx lanes are written through the array base and the vy/vz
 *           lanes through absolute scratchpad addresses. RotTransPers4
 *           projects them into the quad vertices, the UV rectangle is
 *           0xE0/0x30 to 0xFF/0x4F, the texture page is 0xAB when
 *           GetGraphType answers 1 or 2 and 0x3B otherwise, clut is 0x78CA,
 *           and the red and blue bytes take (0x3F - row) * 2 * arg / 128 while
 *           green takes (0x3F - row) * arg / 128. Each 0x28-byte primitive is
 *           appended through GpuAppendPrim on ordering slot 4. After the eight
 *           quads each layer projects the point (-0x1F40, layer base, -0x1C0)
 *           through RotTransPers into the screen pair at 0x1F800034, takes a
 *           fresh POLY_FT4, seeds it with SetPolyFT4 and SetShadeTex, writes
 *           the four corners as squares of half size abs(3 - ((frame / 3 +
 *           layer) & 7)) + 0x10 around that projected point, sets SetSemiTrans,
 *           the same UV rectangle, texture page 0xAB/0x3B selection and clut
 *           0x78CA, sets red and blue to (3 * arg << 5) / 128 and green to
 *           (3 * arg << 4) / 128, and links the 0x28-byte primitive with
 *           linkGridPrimitive passing 0x3F0000, 0x3D0000 and kind 1. Takes the
 *           signed ramp value and returns nothing; its 0x70-byte frame holds
 *           the two projection longs at +0x28/+0x2C and the argument at +0x30.
 *
 *           Shape evidence, not clone proof: a payload scan of all 398 blobs
 *           under out/binaries with the jal/j immediates masked in both byte
 *           orders finds only this payload's own offset 0xA9C, so the clone
 *           lever has no representative. The per-quad SetPolyFT4/SetShadeTex/
 *           SetSemiTrans/RotTransPers4 sequence and the GetGraphType 0xAB/0x3B
 *           page choice with clut 0x78CA follow the same-overlay draw family
 *           of renderRotatedPanelGrid and stateRotatedTexturedDiamond; this
 *           body's own constants, loops and scratchpad access forms come from
 *           its original bytes.
 * @status partial
 * @match 68.57
 * @residual 192/280 original instructions and 1076 of 1120 bytes match; first
 *           mismatch is at +0x003c, the prologue argument spill slot at 0x40
 *           against the original 0x30 while the 16-byte unused stack reservation
 *           above it restores the original 0x70-byte frame and 0x48 save base;
 *           other residual classes are the inner loop scratchpad store
 *           scheduling, the half-size term register order, the center x halfword
 *           reuse and the texture-page/colour temporary allocation.
 */
void renderRampQuadLayers(s32 arg0) {
  POLY_FT4* prim;
  SVECTOR* v;
  u16* sxy;
  s32 layer;
  s32 i;
  s32 fc;
  s32 sel;
  s32 row;
  s32 depth;
  s32 half;
  s32 sample;
  s32 x0;
  s32 x1;
  s32 y0;
  s32 y1;
  s32 mid;
  s32 size;
  s32 tpage;
  s32 n;
  s32 r;
  s32 g;
  s32 base;
  s32 c;
  long p;
  long flag;

  c = -0x1F40;
  layer = 0;
  v = scratchpadVectors;
  base = -0x2120;
  for (; layer < 3; layer++) {
    fc = D_80143E6C;
    sel = fc & 7;
    depth = -0x190 - (sel << 3);
    for (i = 0; i < 8; i++) {
      prim = (POLY_FT4*)g_PrimCursor;
      SetPolyFT4(prim);
      SetShadeTex(prim, 0);
      SetSemiTrans(prim, 1);
      half = (i << 4) + 0x18 + (sel << 1);
      row = sel + (i << 3);
      sample = mathSineFixed(row << 4) >> 5;
      x0 = c - half + sample;
      x1 = c + half + sample;
      v[0].vx = x0;
      SPAD_REF(s16, 0x18u) = depth;
      v[1].vx = x1;
      SPAD_REF(s16, 0x20u) = depth;
      v[2].vx = x0;
      SPAD_REF(s16, 0x28u) = depth;
      v[3].vx = x1;
      mid = sample * (layer - 1);
      SPAD_REF(s16, 0x30u) = depth;
      y0 = base - half + mid;
      SPAD_REF(s16, 0x16u) = y0;
      SPAD_REF(s16, 0x1Eu) = y0;
      y1 = base + half + mid;
      SPAD_REF(s16, 0x26u) = y1;
      SPAD_REF(s16, 0x2Eu) = y1;
      RotTransPers4(v, v + 1, v + 2, v + 3, (long*)&prim->x0,
                    (long*)&prim->x1, (long*)&prim->x2, (long*)&prim->x3, &p,
                    &flag);
      prim->u0 = 0xE0;
      prim->v0 = 0x30;
      prim->u1 = 0xFF;
      prim->v1 = 0x30;
      prim->u2 = 0xE0;
      prim->v2 = 0x4F;
      prim->u3 = 0xFF;
      prim->v3 = 0x4F;
      if (GetGraphType() == 1 || GetGraphType() == 2) {
        tpage = 0xAB;
      } else {
        tpage = 0x3B;
      }
      prim->tpage = tpage;
      prim->clut = 0x78CA;
      n = 0x3F - row;
      r = (n * (arg0 << 1)) / 128;
      prim->r0 = r;
      prim->g0 = (n * arg0) / 128;
      prim->b0 = r;
      GpuAppendPrim(4, 0x28);
      depth -= 0x40;
    }
    {
      /* Unused reservation restoring the original 0x70-byte frame size. */
      s32 pad[4];
    }
    sxy = projectedScreenPairState;
    v->vx = -0x1F40;
    SPAD_REF(s16, 0x16u) = base;
    SPAD_REF(s16, 0x18u) = -0x1C0;
    RotTransPers(v, (long*)sxy, &p, &flag);
    size = abs(3 - (s32)(((D_80143E6C / 3) + layer) & 7)) + 0x10;
    prim = (POLY_FT4*)g_PrimCursor;
    SetPolyFT4(prim);
    SetShadeTex(prim, 0);
    prim->x0 = sxy[0] - size;
    prim->y0 = workScreenY - size;
    prim->x1 = sxy[0] + size;
    prim->y1 = workScreenY - size;
    prim->x2 = sxy[0] - size;
    prim->y2 = workScreenY + size;
    prim->x3 = sxy[0] + size;
    prim->y3 = workScreenY + size;
    SetSemiTrans(prim, 1);
    prim->u0 = 0xE0;
    prim->v0 = 0x30;
    prim->u1 = 0xFF;
    prim->v1 = 0x30;
    prim->u2 = 0xE0;
    prim->v2 = 0x4F;
    prim->u3 = 0xFF;
    prim->v3 = 0x4F;
    if (GetGraphType() == 1 || GetGraphType() == 2) {
      tpage = 0xAB;
    } else {
      tpage = 0x3B;
    }
    prim->tpage = tpage;
    prim->clut = 0x78CA;
    n = arg0 * 3;
    r = (n << 5) / 128;
    g = (n << 4) / 128;
    prim->r0 = r;
    prim->g0 = g;
    prim->b0 = r;
    linkGridPrimitive(0x3F0000, 0x3D0000, 1, 0x28);
    base += 0x60;
  }
}
