#include "bof3/bof3.h"
#include "gpu/prim.h"

void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

/* @source 0x801F358C
 * @behavior Overlay radial Gouraud quad-ring draw stage: it sets the
 *           0x380/0x100 texture page draw mode at the current primitive cursor
 *           from GetTPage(0, 2, 0x380, 0x100) and links that 0xC-byte packet
 *           through the shared grid-cell linker linkGridPrimitive with the
 *           target-local word pair at 0x801F53A0/0x801F53A4 as its two
 *           coordinates. It then walks eight radial bands indexed by a byte
 *           counter from 0 through 7. Each band reads the signed record +0x4
 *           reach halfword and takes the signed truncated products reach
 *           times the band index divided by eight and reach times the next
 *           index divided by eight as its inner and outer radii, and takes
 *           the record +0x6 phase halfword minus the band index shifted left
 *           seven and minus the next index shifted left seven as its two
 *           starting phases. Within each band it repeats sixteen times: it
 *           reads the primitive cursor, seeds a POLY_G4 through SetPolyG4 and
 *           marks it semi-transparent, then fills vertices 0 and 1 on the
 *           inner and outer radii at the two starting phases and vertices 2
 *           and 3 on those same radii after both phases advance by 0x100.
 *           Every x coordinate adds the record +0x0 halfword to the matching
 *           radius times mathCosineFixed of its phase shifted right 12 and every
 *           y coordinate adds the record +0x2 halfword to the radius times
 *           mathSineFixed of its phase shifted right 13; vertices 0 and 1 take
 *           zero red, green and blue bytes and vertices 2 and 3 take 0x40.
 *           The 0x24-byte packet is linked at the same word pair as grid kind
 *           4 and the sixteen steps complete the full turn. Finally it
 *           restores the same texture page draw mode from GetTPage(0, 1,
 *           0x380, 0x100) with its own 0xC-byte linked packet. Takes the
 *           record pointer and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRadialQuadRing(u8* quad) {
  POLY_G4* prim;
  s16 reach;
  s16 innerRadius;
  s16 outerRadius;
  u16 phaseA;
  u16 phaseB;
  u8 i;
  u8 j;
  s32 next;
  s32 index;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, GetTPage(0, 2, 0x380, 0x100), 0);
  i = 0;
  linkGridPrimitive(PSX_REF(s32, 0x801F53A0u), PSX_REF(s32, 0x801F53A4u), 4, 0xC);
  do {
    index = i;
    reach = FIELD_REF(s16, quad, 0x4u);
    innerRadius = (s16)(reach * index / 8);
    next = index + 1;
    outerRadius = (s16)(reach * next / 8);
    phaseA = FIELD_REF(u16, quad, 0x6u) - (index << 7);
    phaseB = FIELD_REF(u16, quad, 0x6u) - (next << 7);
    j = 0;
    do {
      prim = (POLY_G4*)g_PrimCursor;
      SetPolyG4(prim);
      SetSemiTrans(prim, 1);
      FIELD_REF(s16, prim, 0x8u) = FIELD_REF(u16, quad, 0x0u) +
                 ((innerRadius * mathCosineFixed(phaseA)) >> 12);
      FIELD_REF(s16, prim, 0xAu) = FIELD_REF(u16, quad, 0x2u) +
                 ((innerRadius * mathSineFixed(phaseA)) >> 13);
      FIELD_REF(s16, prim, 0x10u) = FIELD_REF(u16, quad, 0x0u) +
                 ((outerRadius * mathCosineFixed(phaseB)) >> 12);
      FIELD_REF(s16, prim, 0x12u) = FIELD_REF(u16, quad, 0x2u) +
                 ((outerRadius * mathSineFixed(phaseB)) >> 13);
      phaseA += 0x100;
      FIELD_REF(s16, prim, 0x18u) = FIELD_REF(u16, quad, 0x0u) +
                 ((innerRadius * mathCosineFixed(phaseA)) >> 12);
      FIELD_REF(s16, prim, 0x1Au) = FIELD_REF(u16, quad, 0x2u) +
                 ((innerRadius * mathSineFixed(phaseA)) >> 13);
      phaseB += 0x100;
      FIELD_REF(s16, prim, 0x20u) = FIELD_REF(u16, quad, 0x0u) +
                 ((outerRadius * mathCosineFixed(phaseB)) >> 12);
      FIELD_REF(s16, prim, 0x22u) = FIELD_REF(u16, quad, 0x2u) +
                 ((outerRadius * mathSineFixed(phaseB)) >> 13);
      FIELD_REF(u8, prim, 0x4u) = 0;
      FIELD_REF(u8, prim, 0x5u) = 0;
      FIELD_REF(u8, prim, 0x6u) = 0;
      FIELD_REF(u8, prim, 0xCu) = 0;
      FIELD_REF(u8, prim, 0xDu) = 0;
      FIELD_REF(u8, prim, 0xEu) = 0;
      FIELD_REF(u8, prim, 0x14u) = 0x40;
      FIELD_REF(u8, prim, 0x15u) = 0x40;
      FIELD_REF(u8, prim, 0x16u) = 0x40;
      FIELD_REF(u8, prim, 0x1Cu) = 0x40;
      FIELD_REF(u8, prim, 0x1Du) = 0x40;
      FIELD_REF(u8, prim, 0x1Eu) = 0x40;
      linkGridPrimitive(PSX_REF(s32, 0x801F53A0u), PSX_REF(s32, 0x801F53A4u), 4, 0x24);
      j++;
    } while (j < 16);
    i++;
  } while (i < 8);
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, GetTPage(0, 1, 0x380, 0x100), 0);
  linkGridPrimitive(PSX_REF(s32, 0x801F53A0u), PSX_REF(s32, 0x801F53A4u), 4, 0xC);
}
