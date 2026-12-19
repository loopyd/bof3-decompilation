#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad vector deck the four quad corners are built in and handed to
 * RotTransPers4, at the four 8-byte vectors starting at 0x1F800014.
 * @source 0x1F800014 @kind unknown
 */
extern SVECTOR scratchpadVectors[];

/* Scratchpad work-record pointer cell bound by this target's map; the first
 * argument of the original is stored in the rotation vector and scales the
 * texture word's high byte.
 * @source 0x1F800044 @kind bss
 */
extern u8* workRecordCursor1F800044;

/* Shared screen matrix composed under the freshly built transform.
 * @source 0x801492E8 @kind unknown
 */
extern MATRIX workRotationMatrix;

/* Packed vertex triples of this overlay's tile table: four vertices per tile
 * row, three signed bytes per vertex, so each tile row is twelve bytes. The
 * three bytes of a triple bind at their own addresses, which are the three
 * loads the base reaches with offset +0, +1 and +2.
 * @source 0x801F4D94 @kind data
 */
extern s8 D_801F4D94[][4][3];

/* Texture-state words of this overlay's tile table: eight tile rows of two
 * words each, the low bit of the selection index picking the column. A zero
 * word skips that tile.
 * @source 0x801F4DF4 @kind data
 */
extern u32 D_801F4DF4[][2];

/* Signed page/kind bytes of this overlay's tile table: eight tile rows of two
 * parity columns and two high-index columns, indexed by tile, index low bit
 * and index >> 4.
 * @source 0x801F4E34 @kind data
 */
extern s8 D_801F4E34[][2][2];

/* Shared primitive texture-state filler of the main executable. */
extern void func_80155560(u32 arg0, void* arg1, s32 arg2); /* @source 0x80155560 */

/* Shared primitive linker of the main executable: the passed position pair,
 * fixed-point second coordinate, ordering kind and 0x28-byte packet size. */
extern void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* @source 0x801F3AE4
 * @behavior Overlay tile-quad emitter of this payload, called with a signed
 *           position offset, a page/position word and a selection index. It
 *           builds a 3D view vector from the second argument shifted right
 *           nine minus 0x4000, -0x3A40 and -0x80, and a rotation vector whose
 *           x and y are zero and whose z is the first argument; it pushes the
 *           GTE matrix stack, runs RotTrans on the view vector into the
 *           scratch matrix translation, builds the matrix with RotMatrix,
 *           composes the shared matrix at 0x801492E8 under it through
 *           MulMatrix2 and installs the result with SetRotMatrix and
 *           SetTransMatrix. It then iterates eight tile rows: each loads the
 *           shared primitive cursor g_PrimCursor, seeds a POLY_FT4 with
 *           SetPolyFT4 and clears its shade texture, and skips the row when
 *           the texture-state word D_801F4DF4[row][index & 1] reads zero.
 *           Otherwise it fills the four 8-byte scratchpad vectors at
 *           0x1F800014 from the signed bytes of D_801F4D94[row] — x and y
 *           bytes shifted left seven and the third byte multiplied by 0x140
 *           and negated — projects them through RotTransPers4 into the four
 *           primitive vertex pairs, and fills the texture state through
 *           func_80155560 from the same table word, adding
 *           ((((u32)position >> 5) & 0x38) + 0x50) << 16 when bits 0xF80000 of
 *           the word are clear. Each live row is finally linked through
 *           linkGridPrimitive with the second argument, 0xB8000, the signed byte
 *           D_801F4E34[row][index & 1][index >> 4] and size 0x28. After the
 *           loop it pops the GTE matrix stack and returns nothing; the
 *           0x90-byte frame keeps $ra at +0x8C, $fp and $s7..$s0 below it, the
 *           two input vectors at +0x28/+0x30, the scratch matrix at +0x38 and
 *           the stored flag and projection outputs at +0x58/+0x5C.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderProjectedTileQuads(
    s16 position, s32 texturePage, s32 index) {
  s32 i;
  s32 j;
  POLY_FT4* prim;
  u32 tex;
  long depth;
  long flag;
  SVECTOR view;
  SVECTOR rotation;
  MATRIX object_work;

  view.vx = (s16)(texturePage >> 9) - 0x4000;
  view.vy = -0x3A40;
  rotation.vy = 0;
  rotation.vx = 0;
  rotation.vz = position;
  view.vz = -0x80;
  PushMatrix();
  RotTrans(&view, (VECTOR*)object_work.t, &flag);
  RotMatrix(&rotation, &object_work);
  MulMatrix2(&workRotationMatrix, &object_work);
  SetRotMatrix(&object_work);
  SetTransMatrix(&object_work);
  for (i = 0; i < 8; i++) {
    prim = (POLY_FT4*)g_PrimCursor;
    SetPolyFT4(prim);
    SetShadeTex(prim, 0);
    if (D_801F4DF4[i][index & 1] == 0) {
      continue;
    }
    for (j = 0; j < 4; j++) {
      scratchpadVectors[j].vx = (s16)D_801F4D94[i][j][0] * 128;
      scratchpadVectors[j].vy = (s16)D_801F4D94[i][j][1] * 128;
      scratchpadVectors[j].vz = -((D_801F4D94[i][j][2] * 0x140));
    }
    RotTransPers4(&scratchpadVectors[0], &scratchpadVectors[1], &scratchpadVectors[2],
                  &scratchpadVectors[3], (long*)&prim->x0, (long*)&prim->x1,
                  (long*)&prim->x2, (long*)&prim->x3, &depth, &flag);
    tex = D_801F4DF4[i][index & 1];
    if ((tex & 0xF80000) == 0) {
      tex |= (((((u32)position >> 5) & 0x38) + 0x50) << 16);
    }
    func_80155560(tex, prim, 1);
    linkGridPrimitive(texturePage, 0xB8000,
                  D_801F4E34[i][index & 1][index >> 4], 0x28);
  }
  PopMatrix();
}
