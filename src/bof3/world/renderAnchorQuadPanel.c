#include "bof3/world/area01613_internal.h"

/* @behavior builds one transformed local G4 panel around the supplied screen
 * anchor using the rotation seed at `0x801492d8`.
 * @source 0x801F3ECC
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderAnchorQuadPanel(s16 anchorX, s16 anchorY) {
  MATRIX   matrix;
  long     depth;
  long     flag;
  POLY_G4* prim;
  SVECTOR* left;
  SVECTOR* top;
  SVECTOR* bottom;
  SVECTOR* right;

  PushMatrix();
  RotMatrix(&D_801492D8, &matrix);
  matrix.t[0] = 0;
  matrix.t[1] = 0;
  matrix.t[2] = 0;
  SetRotMatrix(&matrix);
  SetTransMatrix(&matrix);

  left = scratchpadVectors;
  prim = (POLY_G4*)WORLD00_AREA016_PRIMITIVE_PTR;

  left->vx = -10;
  left->vy = 0;
  left->vz = 0;
  top = left + 1;
  top->vx = 0;
  top->vy = -4;
  top->vz = 0;
  bottom = left + 2;
  bottom->vx = 0;
  bottom->vy = 4;
  bottom->vz = 0;
  right = left + 3;
  right->vx = 10;
  right->vy = 0;
  right->vz = 0;

  SetPolyG4(prim);
  RotTransPers4(left, top, bottom, right,
                (long*)&prim->x0, (long*)&prim->x1, (long*)&prim->x2,
                (long*)&prim->x3, &depth, &flag);

  prim->r0 = 0xff;
  prim->g0 = 0;
  prim->b0 = 0;
  prim->r1 = 0x80;
  prim->g1 = 0;
  prim->b1 = 0x80;
  prim->r2 = 0x80;
  prim->g2 = 0;
  prim->b2 = 0x80;
  prim->r3 = 0;
  prim->g3 = 0;
  prim->b3 = 0xff;

  prim->x0 = (s16)(prim->x0 - 0x9e) + anchorX;
  prim->y0 = (s16)(prim->y0 - 0x76) + anchorY;
  prim->x1 = (s16)(prim->x1 - 0x9e) + anchorX;
  prim->y1 = (s16)(prim->y1 - 0x76) + anchorY;
  prim->x2 = (s16)(prim->x2 - 0x9e) + anchorX;
  prim->y2 = (s16)(prim->y2 - 0x76) + anchorY;
  prim->x3 = (s16)(prim->x3 - 0x9e) + anchorX;
  prim->y3 = (s16)(prim->y3 - 0x76) + anchorY;

  appendRenderPrim(1u, 0x24u);
  PopMatrix();
}
