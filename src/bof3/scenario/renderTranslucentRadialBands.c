#include "bof3/scenario/sce10eff_internal.h"
#include "gpu/prim.h"
#include <stdlib.h>

/* @source 0x801D165C
 * @behavior Emits the translucent radial quad bands of the scenario overlay:
 * seeds the scratchpad block size at 0x1F800000 with 0x10, the angular phase
 * cell at 0x1F800004 with the low nibble of work byte 0x0B shifted left eight,
 * the colour cell at 0x1F800008 with seven times work byte 0x0A and the first
 * radial sample at 0x1F800014, then walks seventeen bands. Each band advances
 * the phase by the band index, re-seeds the block size from the caller's
 * halfwidth plus or minus a random fraction of the caller's jitter, copies the
 * previous radial sample into the two far vertices of the eight-halfword band
 * shifted down by the caller's thickness, samples the new radial pair (depth
 * -(index << 6)) through mathSineFixed scaled by the block size, and builds a
 * four-vertex Gouraud quad with SetPolyG4/SetSemiTrans whose colours are the
 * thick-rim shade, the random colour cell and white. After projecting it with
 * RotTransPers4, while its second vertex keeps a positive screen y it emits
 * three more 0x24-byte quads through appendRenderPrim(2, 0x24) from the same
 * scratchpad rotation frame, shifting the band halfwords by the caller's
 * thickness between them (down, up by twice, up) and finishing with a
 * two-thickness shift of the first sampled vertex; on the first band the two
 * previous-sample vertices of every quad are painted white.
 * @status partial
 * @match 96.87
 * @residual At +0x0c this build materializes the work cell address in v0
 * before saving s0. It uses a3 instead of a1 for the work pointer, fills two
 * load delays with the parameter stores and masks the last colour byte.
 * The first-band constant and stage/colour pointer setup are scheduled
 * differently around SetDrawMode.
 */
void renderTranslucentRadialBands(s32 arg0, s16 arg1, s16 arg2) {
  volatile s32* size;
  s32*     stage;
  s32*     color;
  u16*     band;
  SVECTOR* vertices;
  ScenarioSce10effScratch* volatile* workCell;
  volatile u8* scratch;
  POLY_G4* prim;
  s32      graph_value;
  s32      phase;
  s32      shade;
  s32      sample;
  u16      prev_y;
  u16      prev_z;
  s32      i;
  long     depth;
  long     flag;

  workCell = &scratchpadWorkPointer;
  scratch = (u8*)*workCell;
  size = &scratchpadTypeFlagsTable;
  *size = 0x10;
  phase = (s32)(((scratch[0x0b] & 0x0fu) << 8));
  scratchpadAngleState = phase;
  scratchpadWidthState = scratch[0x0a] * 7;
  shade = scratch[0x0a] * 13;
  sample = mathSineFixed(phase);
  scratchpadVectors.vz = 0;
  scratchpadVectors.vy = (sample * *size) >> 12;

  if (GetGraphType() == 1) {
    graph_value = 0xa5;
  } else if (GetGraphType() == 2) {
    graph_value = 0xa5;
  } else {
    graph_value = 0x35;
  }

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, graph_value, 0);
  appendRenderPrim(2, 12);

  stage = (s32*)&scratchpadAngleState;
  for (i = 1; i < 0x12; i++) {
    band = (u16*)&scratchpadVectors + 8;
    vertices = (SVECTOR*)(band - 8);
    color = stage + 1;
    stage[0] = ((((u8*)scratchpadWorkPointer)[0x0b] + i) & 0x0f) << 8;

    if (rand() & 1) {
      stage[-1] = arg1 + (rand() & arg2);
    } else {
      stage[-1] = arg1 - (rand() & arg2);
    }

    prev_y = band[-7];
    prev_z = band[-6];
    band[0] = 0;
    band[4] = 0;
    band[-8] = 0;
    band[1] = prev_y;
    band[2] = prev_z;
    band[5] = prev_y - arg0;
    band[6] = prev_z;
    sample = (mathSineFixed(stage[0]) * stage[-1]) >> 12;
    band[-4] = 0;
    band[-6] = (u16)(-(i << 6));
    band[-2] = (u16)(-(i << 6));
    band[-7] = (u16)sample;
    band[-3] = band[-7] - arg0;

    prim = (POLY_G4*)g_PrimCursor;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);
    prim->r0 = stage[1];
    prim->g0 = stage[1];
    prim->b0 = stage[1];
    prim->r1 = shade;
    prim->g1 = stage[1];
    prim->b1 = 1;
    if (i == 1) {
      prim->r2 = i;
      prim->g2 = i;
      prim->b2 = i;
      prim->r3 = i;
      prim->g3 = i;
      prim->b3 = i;
    } else {
      prim->r2 = stage[1];
      prim->g2 = stage[1];
      prim->b2 = stage[1];
      prim->r3 = shade;
      prim->g3 = stage[1];
      prim->b3 = 1;
    }

    RotTransPers4(vertices, vertices + 1, vertices + 2, vertices + 3,
                  (long*)&prim->x0, (long*)&prim->x1, (long*)&prim->x2,
                  (long*)&prim->x3, &depth, &flag);

    if (prim->y2 > 0) {
      appendRenderPrim(2, 0x24);

      prim = (POLY_G4*)g_PrimCursor;
      scratchpadEdgeYState =
          scratchpadEdgeYState - arg0;
      scratchpadMidYState =
          scratchpadMidYState - arg0;
      scratchpadBandYState =
          scratchpadBandYState - arg0;
      scratchpadFarYState =
          scratchpadFarYState - arg0;
      SetPolyG4(prim);
      SetSemiTrans(prim, 1);
      prim->r0 = shade;
      prim->g0 = color[0];
      prim->b0 = 1;
      prim->r1 = 1;
      prim->g1 = 1;
      prim->b1 = 1;
      if (i == 1) {
        prim->r2 = 1;
        prim->g2 = 1;
        prim->b2 = 1;
        prim->r3 = 1;
        prim->g3 = 1;
        prim->b3 = 1;
      } else {
        prim->r2 = shade;
        prim->g2 = color[0];
        prim->b2 = 1;
        prim->r3 = 1;
        prim->g3 = 1;
        prim->b3 = 1;
      }

      RotTransPers4(vertices, vertices + 1, vertices + 2, vertices + 3,
                    (long*)&prim->x0, (long*)&prim->x1, (long*)&prim->x2,
                    (long*)&prim->x3, &depth, &flag);
      appendRenderPrim(2, 0x24);

      prim = (POLY_G4*)g_PrimCursor;
      scratchpadEdgeYState =
          scratchpadEdgeYState + (s16)arg0 * 2;
      scratchpadMidYState =
          scratchpadMidYState + (s16)arg0 * 2;
      scratchpadBandYState =
          scratchpadBandYState + (s16)arg0 * 2;
      scratchpadFarYState =
          scratchpadFarYState + (s16)arg0 * 2;
      SetPolyG4(prim);
      SetSemiTrans(prim, 1);
      prim->r0 = shade;
      prim->g0 = color[0];
      prim->b0 = 1;
      prim->r1 = color[0];
      prim->g1 = color[0];
      prim->b1 = color[0];
      if (i == 1) {
        prim->r2 = 1;
        prim->g2 = 1;
        prim->b2 = 1;
        prim->r3 = 1;
        prim->g3 = 1;
        prim->b3 = 1;
      } else {
        prim->r2 = shade;
        prim->g2 = color[0];
        prim->b2 = 1;
        prim->r3 = color[0];
        prim->g3 = color[0];
        prim->b3 = color[0];
      }

      RotTransPers4(vertices, vertices + 1, vertices + 2, vertices + 3,
                    (long*)&prim->x0, (long*)&prim->x1, (long*)&prim->x2,
                    (long*)&prim->x3, &depth, &flag);
      appendRenderPrim(2, 0x24);

      prim = (POLY_G4*)g_PrimCursor;
      scratchpadEdgeYState =
          scratchpadEdgeYState + arg0;
      scratchpadMidYState =
          scratchpadMidYState + arg0;
      scratchpadBandYState =
          scratchpadBandYState + arg0;
      scratchpadFarYState =
          scratchpadFarYState + arg0;
      SetPolyG4(prim);
      SetSemiTrans(prim, 1);
      prim->r0 = 1;
      prim->g0 = 1;
      prim->b0 = 1;
      prim->r1 = shade;
      prim->g1 = color[0];
      prim->b1 = 1;
      if (i == 1) {
        prim->r2 = 1;
        prim->g2 = 1;
        prim->b2 = 1;
        prim->r3 = 1;
        prim->g3 = 1;
        prim->b3 = 1;
      } else {
        prim->r2 = 1;
        prim->g2 = 1;
        prim->b2 = 1;
        prim->r3 = shade;
        prim->g3 = color[0];
        prim->b3 = 1;
      }

      RotTransPers4(vertices, vertices + 1, vertices + 2, vertices + 3,
                    (long*)&prim->x0, (long*)&prim->x1, (long*)&prim->x2,
                    (long*)&prim->x3, &depth, &flag);
      appendRenderPrim(2, 0x24);

      scratchpadEdgeYState =
          scratchpadEdgeYState - (s16)arg0 * 2;
    }
  }
}
