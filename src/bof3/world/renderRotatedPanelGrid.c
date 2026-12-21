#include "bof3/bof3.h"

#include <stdlib.h>

/* Scratchpad work-record pointer cell at 0x1F800044. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

/* Scratchpad vector deck at 0x1F800014 that the first loop fills with the four
 * corners of each textured panel before RotTransPers4 projects them. */
extern SVECTOR scratchpadVectors[]; /* @source 0x1F800014 @kind data */

/* Scratchpad screen pair at 0x1F800034: the center x in entry 0, the center y
 * in entry 1, and the projected screen pair of the second loop in entries 6
 * and 7. */
extern u16 projectedScreenPairState[]; /* @source 0x1F800034 @kind data */

/* Scratchpad rotated quad vector at 0x1F800024 that the second loop fills and
 * RotTransPers projects into the center scratch pair at 0x1F800040. */
extern SVECTOR D_1F800024; /* @source 0x1F800024 @kind data */

/* Shared frame counter at 0x80143E6C, used by the second loop to select the
 * per-record tint phase. */
extern s32 D_80143E6C; /* @source 0x80143E6C @kind data */

/* Shared signed halfword at 0x8014932C, the divisor base of the second loop
 * panel size calculation. */
extern s16 D_8014932C; /* @source 0x8014932C @kind data */

/* Overlay panel colour table at 0x801F412C: twelve unsigned animation bytes
 * walked by stateStepPhaseDraw and read here in adjacent pairs for the panel
 * and highlight colours. */
extern u8 panelColourTable[]; /* @source 0x801F412C @kind table */

/* Overlay scale table at 0x801F4150: ten unsigned cumulative values read in
 * adjacent pairs for the two projected quad rings. */
extern u8 D_801F4150[]; /* @source 0x801F4150 @kind table */

/* Overlay depth table at 0x801F415C: ten unsigned quarter-frame values read in
 * adjacent pairs for the z of the two rings, and entry 8 at 0x801F4164 for
 * the second loop vector z. */
extern u8 D_801F415C[]; /* @source 0x801F415C @kind table */

/* Overlay panel kind table at 0x801F4168: sixteen unsigned band kind bytes,
 * one per outer layer, used as the primitive link kind. */
extern u8 D_801F4168[]; /* @source 0x801F4168 @kind table */

/* Shared primitive cursor published by the main executable. It is declared in
 * this target's own source because the pointer is read and published here. */
extern u8* g_PrimCursor; /* @source 0x8014598C @kind bss */

/* Shared primitive seed for the 0x34-byte POLY_GT4 packet; it initialises the
 * packet tag and command fields before this body writes the vertices, colours
 * and texture state. */
void func_8017A9E0(POLY_GT4* arg0);

/* Shared fixed-point rotator pair: mathSineFixed returns the sine sample and
 * mathCosineFixed the cosine sample of a 12-bit phase. */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
/* @source 0x801783C8 */
s32 mathCosineFixed(s32 arg0);

/* Shared primitive linker at 0x80155A08: takes the work record projection
 * words, the band kind and the packet size, links the primitive at the shared
 * cursor and advances it by that size. */
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* Shared graphic-type query used for the panel texture page selection. */
s32 GetGraphType(void);

/* @source 0x801F3030
 * @behavior Overlay rotated panel grid drawer, called by the overlay state
 *           handlers with a signed mode used as the second loop panel tint.
 *           Its 0x88-byte frame keeps the mode at +0x30, the outer layer index
 *           at +0x38, the two accumulated phase words at +0x50 and +0x58, and
 *           the two projection scratch words at +0x28 and +0x2C. It first
 *           loads the scratch work record through the pointer cell 0x1F800044
 *           once and seeds the scratch center pair at 0x1F800034 from the
 *           record words +0x34 and +0x38, each shifted right nine and biased by
 *           -0x4000. It then runs sixteen outer layers; each layer walks the
 *           panel index from 7 down to 0 and, for every index, takes a fresh
 *           POLY_GT4 from g_PrimCursor, seeds it with func_8017A9E0 and marks
 *           it semi-transparent, fills the four scratch vectors at
 *           0x1F800014 from the two accumulated phases and the adjacent scale
 *           entries of D_801F4150, with the adjacent depth entries of
 *           D_801F415C negated and shifted left five as z, projects them with
 *           RotTransPers4 into the packet vertex pairs, sets the four UV pairs
 *           to the fixed 0xB0/0x20, 0xCF/0x20, 0xB0/0x3F and 0xCF/0x3F
 *           rectangle, picks tpage 0x325 for graphics types 1 and 2 and 0xD5
 *           otherwise, installs clut 0x7940, fills the four vertex colours
 *           from the adjacent colour bytes of panelColourTable, and links the packet
 *           with linkGridPrimitive passing the work projection words and the signed
 *           band kind of D_801F4168 at the current layer. It then takes a second
 *           fresh POLY_GT4, seeds it with func_8017A9E0, clears its shade
 *           texture, marks it semi-transparent, copies the four projected
 *           vertex pairs from the first packet, sets the same UV pairs, picks
 *           tpage 0x2A5 for graphic types 1 and 2 and 0xB5 otherwise, installs
 *           clut 0x7900, fills the four vertex colours from the same adjacent
 *           panelColourTable bytes, and links it the same way. After the eight panel
 *           iterations it walks two rotated quad layers: it builds the scratch
 *           vector at 0x1F800024 from the first accumulated phase plus the
 *           layer shifted left seven, scales the sine and cosine samples by
 *           D_801F4150 entry 8, uses the negated entry 8 depth shifted left five
 *           as z, projects it with RotTransPers into the center scratch pair at
 *           0x1F800040, and takes a fresh POLY_FT4 from g_PrimCursor. It seeds
 *           the quad with SetPolyFT4, clears SetShadeTex, marks it semi-transparent
 *           after placing the four corners as squares of half-size derived from
 *           the absolute difference of three and the low three bits of
 *           0x80143E6C plus half the layer index, scaled by 0x1194 over
 *           0x8014932C plus 0x1194 and biased by the layer shifted left three,
 *           sets the UV pairs to the 0xE0/0x30 and 0xFF/0x30, 0xE0/0x4F and
 *           0xFF/0x4F rectangle, picks tpage 0xAB for graphics types 1 and 2 and
 *           0x3B otherwise, installs clut 0x78CA, fills r0 and g0 with the low
 *           byte of the mode and b0 with the signed mode halved, and links it
 *           with linkGridPrimitive passing the work projection words and the signed
 *           band kind plus one. At the end of each outer layer it advances both
 *           accumulated phases by 0x100 and the outer layer index by one, then
 *           repeats until the index reaches 0x10. The work pointer cell is
 *           re-read before every primitive link because the calls may publish a
 *           new record. Takes the signed mode argument and returns nothing.
 * @status partial
 * @match 89.58
 * @residual The native comparison matches 473 of 520 original instructions at
 *           528 built instructions and 2112 bytes against 2080 original. The
 *           first difference is at +0x004 (prologue scheduling). The two unused
 *           stack reservations restore the original 0x88 frame size and place
 *           both angle slots at +0x50/+0x58, but leave the p/flag and mode/i
 *           slots 16 bytes above the original offsets; the built body emits
 *           eight instructions more than the original, including repeated
 *           constant reloads in the two panel UV field groups because the
 *           register allocation differs. All calls, control flow, memory
 *           accesses, division traps and second-loop arithmetic agree.
 */
void renderRotatedPanelGrid(s32 mode) {
  SVECTOR* v;
  POLY_GT4* prim;
  POLY_GT4* next;
  s32 i;
  s32 j;
  s32 angle1;
  s32 angle2;
  s32 tpage;
  s32 size;
  s32 value;
  long p;
  long flag;
  /* Unused stack reservations carried to match the original frame size; the
   * remaining residual keeps the p/flag and mode/i slots 16 bytes high. */
  s32 pad1[2];
  s32 pad2[2];

  v = scratchpadVectors;
  projectedScreenPairState[0] = (u16)((FIELD_REF(s32, D_1F800044, 0x34) >> 9) - 0x4000);
  projectedScreenPairState[1] = (u16)((FIELD_REF(s32, D_1F800044, 0x38) >> 9) - 0x4000);
  angle1 = 0;
  angle2 = 0x100;
  i = 0;
  do {
    for (j = 7; j >= 0; j--) {
      prim = (POLY_GT4*)g_PrimCursor;
      func_8017A9E0(prim);
      SetSemiTrans(prim, 1);
      v[0].vx = (s16)(projectedScreenPairState[0] +
                      (s16)((mathSineFixed(angle1) >> 8) * D_801F4150[j]));
      v[0].vy = (s16)(projectedScreenPairState[1] +
                      (s16)((mathCosineFixed(angle1) >> 8) * D_801F4150[j]));
      v[0].vz = (s16)(-(D_801F415C[j] << 5));
      v[1].vx = (s16)(projectedScreenPairState[0] +
                      (s16)((mathSineFixed(angle2) >> 8) * D_801F4150[j]));
      v[1].vy = (s16)(projectedScreenPairState[1] +
                      (s16)((mathCosineFixed(angle2) >> 8) * D_801F4150[j]));
      v[1].vz = (s16)(-(D_801F415C[j] << 5));
      v[2].vx = (s16)(projectedScreenPairState[0] +
                      (s16)((mathSineFixed(angle1) >> 8) * D_801F4150[j + 1]));
      v[2].vy = (s16)(projectedScreenPairState[1] +
                      (s16)((mathCosineFixed(angle1) >> 8) * D_801F4150[j + 1]));
      v[2].vz = (s16)(-(D_801F415C[j + 1] << 5));
      v[3].vx = (s16)(projectedScreenPairState[0] +
                      (s16)((mathSineFixed(angle2) >> 8) * D_801F4150[j + 1]));
      v[3].vy = (s16)(projectedScreenPairState[1] +
                      (s16)((mathCosineFixed(angle2) >> 8) * D_801F4150[j + 1]));
      v[3].vz = (s16)(-(D_801F415C[j + 1] << 5));
      RotTransPers4(v, v + 1, v + 2, v + 3, (long*)&prim->x0,
                    (long*)&prim->x1, (long*)&prim->x2, (long*)&prim->x3, &p,
                    &flag);
      prim->u0 = 0xB0;
      prim->v0 = 0x20;
      prim->u1 = 0xCF;
      prim->v1 = 0x20;
      prim->u2 = 0xB0;
      prim->v2 = 0x3F;
      prim->u3 = 0xCF;
      prim->v3 = 0x3F;
      if (GetGraphType() == 1 || GetGraphType() == 2) {
        tpage = 0x325;
      } else {
        tpage = 0xD5;
      }
      prim->tpage = tpage;
      prim->clut = 0x7940;
      prim->r0 = panelColourTable[j];
      prim->g0 = panelColourTable[j];
      prim->b0 = panelColourTable[j];
      prim->r1 = panelColourTable[j];
      prim->g1 = panelColourTable[j];
      prim->b1 = panelColourTable[j];
      prim->r2 = panelColourTable[j + 1];
      prim->g2 = panelColourTable[j + 1];
      prim->b2 = panelColourTable[j + 1];
      prim->r3 = panelColourTable[j + 1];
      prim->g3 = panelColourTable[j + 1];
      prim->b3 = panelColourTable[j + 1];
      linkGridPrimitive(FIELD_REF(s32, D_1F800044, 0x34),
                    FIELD_REF(s32, D_1F800044, 0x38),
                    (s8)D_801F4168[i], 0x34);
      next = (POLY_GT4*)g_PrimCursor;
      func_8017A9E0(next);
      SetShadeTex(next, 0);
      SetSemiTrans(next, 1);
      *(u32*)((u8*)next + 0x8) = *(u32*)((u8*)prim + 0x8);
      *(u32*)((u8*)next + 0x14) = *(u32*)((u8*)prim + 0x14);
      *(u32*)((u8*)next + 0x20) = *(u32*)((u8*)prim + 0x20);
      *(u32*)((u8*)next + 0x2C) = *(u32*)((u8*)prim + 0x2C);
      next->u0 = 0xB0;
      next->v0 = 0x20;
      next->u1 = 0xCF;
      next->v1 = 0x20;
      next->u2 = 0xB0;
      next->v2 = 0x3F;
      next->u3 = 0xCF;
      next->v3 = 0x3F;
      if (GetGraphType() == 1 || GetGraphType() == 2) {
        tpage = 0x2A5;
      } else {
        tpage = 0xB5;
      }
      next->tpage = tpage;
      next->clut = 0x7900;
      next->r0 = panelColourTable[j];
      next->g0 = panelColourTable[j];
      next->b0 = panelColourTable[j];
      next->r1 = panelColourTable[j];
      next->g1 = panelColourTable[j];
      next->b1 = panelColourTable[j];
      next->r2 = panelColourTable[j + 1];
      next->g2 = panelColourTable[j + 1];
      next->b2 = panelColourTable[j + 1];
      next->r3 = panelColourTable[j + 1];
      next->g3 = panelColourTable[j + 1];
      next->b3 = panelColourTable[j + 1];
      linkGridPrimitive(FIELD_REF(s32, D_1F800044, 0x34),
                    FIELD_REF(s32, D_1F800044, 0x38),
                    (s8)D_801F4168[i], 0x34);
    }
    for (j = 0; j < 2; j++) {
      value = angle1;
      value += j << 7;
      D_1F800024.vx =
          (s16)(projectedScreenPairState[0] +
                (s16)((mathSineFixed(value) >> 8) * D_801F4150[8]));
      D_1F800024.vy =
          (s16)(projectedScreenPairState[1] +
                (s16)((mathCosineFixed(value) >> 8) * D_801F4150[8]));
      D_1F800024.vz = (s16)(-(D_801F415C[8] << 5));
      RotTransPers(&D_1F800024, (long*)((u8*)projectedScreenPairState + 0xC), &p, &flag);
      size = (abs(3 - ((D_80143E6C + i / 2) & 7)) + 0x10) * 0x1194 /
                 (D_8014932C + 0x1194) +
             (j << 3);
      prim = (POLY_GT4*)g_PrimCursor;
      SetPolyFT4((POLY_FT4*)prim);
      SetShadeTex((POLY_FT4*)prim, 0);
      ((POLY_FT4*)prim)->x0 = (s16)(projectedScreenPairState[6] - size);
      ((POLY_FT4*)prim)->y0 = (s16)(projectedScreenPairState[7] - size);
      ((POLY_FT4*)prim)->x1 = (s16)(projectedScreenPairState[6] + size);
      ((POLY_FT4*)prim)->y1 = (s16)(projectedScreenPairState[7] - size);
      ((POLY_FT4*)prim)->x2 = (s16)(projectedScreenPairState[6] - size);
      ((POLY_FT4*)prim)->y2 = (s16)(projectedScreenPairState[7] + size);
      ((POLY_FT4*)prim)->x3 = (s16)(projectedScreenPairState[6] + size);
      ((POLY_FT4*)prim)->y3 = (s16)(projectedScreenPairState[7] + size);
      SetSemiTrans((POLY_FT4*)prim, 1);
      ((POLY_FT4*)prim)->u0 = 0xE0;
      ((POLY_FT4*)prim)->v0 = 0x30;
      ((POLY_FT4*)prim)->u1 = 0xFF;
      ((POLY_FT4*)prim)->v1 = 0x30;
      ((POLY_FT4*)prim)->u2 = 0xE0;
      ((POLY_FT4*)prim)->v2 = 0x4F;
      ((POLY_FT4*)prim)->u3 = 0xFF;
      ((POLY_FT4*)prim)->v3 = 0x4F;
      if (GetGraphType() == 1 || GetGraphType() == 2) {
        tpage = 0xAB;
      } else {
        tpage = 0x3B;
      }
      ((POLY_FT4*)prim)->tpage = tpage;
      ((POLY_FT4*)prim)->r0 = mode;
      ((POLY_FT4*)prim)->g0 = mode;
      ((POLY_FT4*)prim)->b0 = mode / 2;
      ((POLY_FT4*)prim)->clut = 0x78CA;
      linkGridPrimitive(FIELD_REF(s32, D_1F800044, 0x34),
                    FIELD_REF(s32, D_1F800044, 0x38),
                    (s8)(D_801F4168[i] + 1), 0x28);
    }
    angle1 += 0x100;
    angle2 += 0x100;
    i++;
  } while (i < 16);
}
