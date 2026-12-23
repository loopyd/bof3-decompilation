#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-record pointer cell. Each use group re-materialises the cell
 * through its fixed address, as the original reloads the record after every
 * primitive-link call. */
extern u8 *scratchpadWorkPointer; /* @source 0x1F800044 @kind unknown */

/* Shared overlay state byte. This step runs only while it is nonzero and
 * clears it once the final ring shade reaches zero. */
extern u8 overlayDrawMode; /* @source 0x8014933B @kind data */

/* Shared frame counter whose low nibble scaled by sixteen sets the ring-mark
 * phase offsets. */
extern s32 D_80143E6C; /* @source 0x80143E6C @kind unknown */

/* Overlay signed phase-scale table at 0x801F3BA4, indexed by the outer pass
 * counter. */
extern s8 D_801F3BA4[]; /* @source 0x801F3BA4 @kind data */

/* Scratchpad projection vector at 0x1F800014 and the projected screen pair at
 * 0x1F800034. */
extern SVECTOR scratchpadVectors; /* @source 0x1F800014 @kind data */
extern u16 projectedScreenPairState[]; /* @source 0x1F800034 @kind data */
extern s16 scratchpadEdgeYState; /* @source 0x1F800016 @kind data */
extern s16 scratchpadEdgeZState; /* @source 0x1F800018 @kind data */

/* Shared primitive helpers and primitive linker. */
/* @source 0x80155A08 */
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
/* @source 0x8017AA30 */
void prepareCursorPrimitive(void *arg0);
void func_8017AA80(void *arg0);
/* @source 0x801782FC */
s32 mathSineFixed(s32 arg0);
/* @source 0x801783C8 */
s32 mathCosineFixed(s32 arg0);
s32 GetGraphType(void);

/* @source 0x801F35F4
 * @behavior Runs only while the shared overlay state byte 0x8014933B is
 *           nonzero. It projects the work record position pair read from
 *           pointer cell 0x1F800044 at +0x34/+0x38, each shifted right nine
 *           and biased by -0x4000, alongside z 0x80 into the scratchpad vertex
 *           at 0x1F800014 through RotTransPers into the screen pair
 *           0x1F800034, selects draw-mode page 0x2A5 for graph types 1 and 2
 *           and 0xB5 otherwise, arms SetDrawMode on g_PrimCursor with dither 1,
 *           links a 0xC-byte packet at the record pair with kind 2, and
 *           advances record byte +9 by 4. It then runs three outer passes. On
 *           each pass it derives the ring scale max(0, record[9] - pass * 0x20)
 *           and the shade clamp(0xC8 - (record[9] - pass * 0x10), 0, 0xFF) and
 *           emits sixty-four semi-transparent line primitives through
 *           func_8017AA80, each joining consecutive phase samples i << 6 and
 *           (i + 1) << 6 of mathSineFixed x and mathCosineFixed y scaled by the
 *           ring scale and shifted right 14 for x and 15 for y, coloured with
 *           half shade in red+green and the full shade in blue, linked as
 *           0x10-byte packets. It next emits sixteen semi-transparent
 *           primitives through prepareCursorPrimitive at phase (i << 8) plus the low
 *           nibble of the frame counter shifted left four multiplied by
 *           signed table byte 0x801F3BA4[pass], writing x from the projected
 *           pair plus the x sample scaled by the ring scale shifted right 13,
 *           y as the projected y plus the y sample scaled by the ring scale
 *           shifted right 14 minus half the ring scale, all three colour
 *           channels set to the pass shade and linked as 0xC-byte packets.
 *           After the three passes it re-selects the draw-mode page with
 *           dither 0, links a final 0xC-byte packet, and clears the shared
 *           overlay state byte when the final pass shade is zero. Takes no
 *           arguments and returns nothing; the 0x48-byte frame keeps ra and
 *           s0 through s7, with the projection scalars at 0x18 and 0x1C.
 * @status partial
 * @match 94.94
 * @residual 244 of 257 instructions match; both spans are 1028 bytes. At
 *           +0x0188 the ring phase shift precedes the primitive helpers.
 *           The mark loop exchanges s0 and s1 for the cursor and phase.
 */
void renderFadingRadialRings(void) {
  u8 *prim;
  u8 *work;
  s32 pass;
  s32 i;
  s32 scale;
  s32 shade;
  s32 half;
  s32 page;
  s32 phase;
  s32 phase1;
  s32 sample;
  s32 frame;
  long projected;
  long flags;

  if (overlayDrawMode == 0) {
    return;
  }
  scratchpadVectors.vx =
      (s16)((*(s32 *)(scratchpadWorkPointer + 0x34) >> 9) - 0x4000);
  scratchpadEdgeYState =
      (s16)((*(s32 *)(scratchpadWorkPointer + 0x38) >> 9) - 0x4000);
  scratchpadEdgeZState = 0x80;
  RotTransPers((SVECTOR *)&scratchpadVectors, (long *)projectedScreenPairState, &projected,
               &flags);

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    page = 0x2A5;
  } else {
    page = 0xB5;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, page, 0);
  linkGridPrimitive(*(s32 *)(scratchpadWorkPointer + 0x34),
                *(s32 *)(scratchpadWorkPointer + 0x38), 2, 0xC);
  scratchpadWorkPointer[9] = scratchpadWorkPointer[9] + 4;

  for (pass = 0; pass < 3; pass++) {
    scale = scratchpadWorkPointer[9] - pass * 0x20;
    scale = scale < 0 ? 0 : scale;
    shade = 0xC8 - (scratchpadWorkPointer[9] - pass * 0x10);
    shade = shade > 0xFF ? 0xFF : shade;
    shade = shade < 0 ? 0 : shade;
    i = 0;
    half = shade / 2;
    do {
      prim = g_PrimCursor;
      func_8017AA80(prim);
      SetSemiTrans(prim, 1);
      phase1 = i << 6;
      prim[4] = (u8)half;
      prim[5] = (u8)half;
      prim[6] = (u8)shade;
      sample = mathSineFixed(phase1);
      *(s16 *)(prim + 8) =
          projectedScreenPairState[0] + ((sample * scale) >> 14);
      sample = mathCosineFixed(phase1);
      *(s16 *)(prim + 0xA) =
          projectedScreenPairState[1] + ((sample * scale) >> 15);
      i++;
      phase1 = i << 6;
      sample = mathSineFixed(phase1);
      *(s16 *)(prim + 0xC) =
          projectedScreenPairState[0] + ((sample * scale) >> 14);
      sample = mathCosineFixed(phase1);
      work = scratchpadWorkPointer;
      *(s16 *)(prim + 0xE) =
          projectedScreenPairState[1] + ((sample * scale) >> 15);
      linkGridPrimitive(*(s32 *)(work + 0x34), *(s32 *)(work + 0x38), 2, 0x10);
    } while (i < 0x40);

    i = 0;
    half = scale / 2;
    do {
      u8 *markWork;

      prim = g_PrimCursor;
      prepareCursorPrimitive(prim);
      SetSemiTrans(prim, 1);
      prim[4] = (u8)shade;
      prim[5] = (u8)shade;
      prim[6] = (u8)shade;
      phase = i << 8;
      sample = mathSineFixed(
          phase + (((D_80143E6C << 4) & 0xFF) * D_801F3BA4[pass]));
      frame = D_80143E6C;
      *(s16 *)(prim + 8) =
          projectedScreenPairState[0] + ((sample * scale) >> 13);
      sample = mathCosineFixed(
          phase + (((frame << 4) & 0xFF) * D_801F3BA4[pass]));
      i++;
      markWork = scratchpadWorkPointer;
      *(s16 *)(prim + 0xA) =
          (projectedScreenPairState[1] + ((sample * scale) >> 14)) - half;
      linkGridPrimitive(*(s32 *)(markWork + 0x34),
                        *(s32 *)(markWork + 0x38), 2, 0xC);
    } while (i < 0x10);
  }

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    page = 0x2A5;
  } else {
    page = 0xB5;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 0, page, 0);
  linkGridPrimitive(*(s32 *)(scratchpadWorkPointer + 0x34),
                *(s32 *)(scratchpadWorkPointer + 0x38), 2, 0xC);
  if (shade == 0) {
    overlayDrawMode = 0;
  }
}
