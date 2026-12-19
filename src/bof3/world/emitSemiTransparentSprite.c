#include "bof3/world/area01613_internal.h"

/* @behavior emits one semi-transparent sprite using the selected sprite record.
 * @source 0x801F39D8
 * @status exact
 * @match 100.00
 * @residual none
 */
void emitSemiTransparentSprite(s16 arg0, s16 arg1, u8 arg2) {
  SPRT* primitive;
  s32   tpage;
  u32   index;

  if (GetGraphType() == 1) {
    tpage = 0x22c;
  } else if (GetGraphType() == 2) {
    tpage = 0x22c;
  } else {
    tpage = 0x9c;
  }

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, tpage, 0);
  appendRenderPrim(1, 0x0c);

  primitive = (SPRT*)g_PrimCursor;
  SetSprt(primitive);
  SetSemiTrans(primitive, 1);
  setRGB0(primitive, 0x80, 0x80, 0x80);

  index = (arg2 & 0xff) << 2;
  primitive->x0 = arg0;
  primitive->y0 = arg1;
  primitive->clut = 0x7b80;
  primitive->w = spriteMetricTable[index];
  primitive->h = spriteMetricTable[index + 1];
  primitive->u0 = spriteMetricTable[index + 2];
  primitive->v0 = spriteMetricTable[index + 3];

  appendRenderPrim(1, 0x14);
}
