#include "bof3/bof3.h"
#include "gpu/prim.h"
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* The four scratchpad vectors at 0x1F800014 that RotTransPers4 projects. The
 * body indexes them directly with the inner vertex counter.
 * @source 0x1F800014 @kind data
 */
extern SVECTOR scratchpadVectors[];

/* Shared rotation matrix at 0x801492E8 that the local transform is composed
 * under through MulMatrix2.
 * @source 0x801492E8 @kind unknown
 */
extern MATRIX workRotationMatrix;

/* Vertex template table at 0x801F3EE8: four template entries of twelve bytes
 * each, every entry four vertices of three component bytes. The template id
 * row byte selects the entry, the inner vertex counter the triple and the
 * final index the component.
 * @source 0x801F3EE8 @kind data
 */
extern u8 D_801F3EE8[][4][3];

/* Quad template row table at 0x801F3F18: two four-byte rows of template ids,
 * indexed by the caller's template selector and the outer quad counter.
 * @source 0x801F3F18 @kind data
 */
extern u8 D_801F3F18[][4];

/* Texture-state word table at 0x801F3F20, one base word per vertex template
 * id, passed to the shared texture-state filler.
 * @source 0x801F3F20 @kind data
 */
extern u32 D_801F3F20[];

/* Signed rotation multiplier table at 0x801F3F30, one scale per vertex
 * template id, multiplied by the caller's angle to offset the texture state.
 * @source 0x801F3F30 @kind data
 */
extern s8 D_801F3F30[];

s32 GetGraphType(void);
void func_80155560(u32 arg0, void* arg1, s32 arg2);

/* @source 0x801F2F38
 * @behavior Rotated textured quad band renderer of the overlay. It opens the
 *           GetGraphType draw mode on g_PrimCursor (0x225 for graph types 1
 *           and 2, 0x95 otherwise) and links the 0xC-byte draw-mode packet
 *           under ordering-table slot 5. It stores the fixed translation
 *           (-0x37C0, -0x2DC0, -0x480) and the rotation (0, -arg1, 0) in
 *           frame triplets, pushes the GTE matrix stack, projects the
 *           translation with RotTrans into a local matrix, builds the
 *           rotation with RotMatrix, composes the shared matrix at
 *           0x801492E8 under it with MulMatrix2 and installs the result with
 *           SetRotMatrix and SetTransMatrix. It then walks the four template
 *           ids of row D_801F3F18[arg0]: for each id it stamps g_PrimCursor as
 *           a POLY_FT4 with SetPolyFT4 and clears SetShadeTex, fills the four
 *           scratchpad vectors at 0x1F800014 from the four vertex triples of
 *           template D_801F3EE8[id], scaling each component left seven bits
 *           and negating the third component, and projects them with
 *           RotTransPers4 into the primitive x0 to x3 slots. The primitive
 *           then takes the texture-state word D_801F3F20[id] plus the upper
 *           bits of (arg1 * D_801F3F30[id]) << 8 through func_80155560 with
 *           mode 1, and is queued as a 0x28-byte quad under ordering-table slot
 *           5. After the four quads it pops the matrix stack. Takes the
 *           template selector and the signed angle and returns nothing; the
 *           0x78-byte frame keeps the return address at 0x70, the four saved
 *           registers at 0x60 through 0x6C, the translation at 0x28, the
 *           rotation at 0x30, the matrix at 0x38, the GTE flag at 0x58 and the
 *           projection depth at 0x5C.
 *
 * Evidence: the range opens on its own prologue and ends on its own jr ra, so
 * it is neither data nor a fragment; the target-wide data-candidates report
 * ranks no candidate, each selector starts and ends on its own declared
 * boundary, and a scan of the 794 other extracted payloads under out/binaries
 * found no byte-identical twin of the span. The in-payload caller
 * stateTableCallsReset passes template selector 1 and tableStepRamp[step] << 4
 * as the angle. Shape donors renderRotatedQuadBand and renderCellTexturedQuad
 * carry the same PushMatrix, RotTrans, RotMatrix, MulMatrix2 at 0x801492E8,
 * SetRotMatrix, SetTransMatrix sequence and the same RotTransPers4 into
 * POLY_FT4 vertices plus func_80155560 mode-1 texture fill. The row and vertex
 * tables are modelled as the multi-dimensional views D_801F3F18[][4] and
 * D_801F3EE8[][4][3], whose indexing keeps the original per-access
 * lui/addu-fold base materialization for both tables and the scratchpad deck;
 * a single-dimension subscript hoisted a table base into a saved register and
 * widened the frame.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRotatedTemplateQuads(s32 arg0, s32 arg1) {
  SVECTOR src;
  SVECTOR rotation;
  MATRIX matrix;
  long flag;
  long depth;
  POLY_FT4* prim;
  s32 tpage;
  s32 i;
  s32 j;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    tpage = 0x225;
  } else {
    tpage = 0x95;
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, tpage, 0);
  GpuAppendPrim(5, 0xC);

  rotation.vy = -arg1;
  rotation.vz = 0;
  rotation.vx = 0;
  src.vx = -0x37C0;
  src.vy = -0x2DC0;
  src.vz = -0x480;
  PushMatrix();
  RotTrans(&src, (VECTOR*)matrix.t, &flag);
  RotMatrix(&rotation, &matrix);
  MulMatrix2(&workRotationMatrix, &matrix);
  SetRotMatrix(&matrix);
  SetTransMatrix(&matrix);

  for (j = 0; j < 4; j++) {
    prim = (POLY_FT4*)g_PrimCursor;
    SetPolyFT4(prim);
    SetShadeTex(prim, 0);
    for (i = 0; i < 4; i++) {
      scratchpadVectors[i].vx = D_801F3EE8[D_801F3F18[arg0][j]][i][0] << 7;
      scratchpadVectors[i].vy = D_801F3EE8[D_801F3F18[arg0][j]][i][1] << 7;
      scratchpadVectors[i].vz = -D_801F3EE8[D_801F3F18[arg0][j]][i][2] << 7;
    }
    RotTransPers4(scratchpadVectors, scratchpadVectors + 1, scratchpadVectors + 2,
                  scratchpadVectors + 3, (long*)&prim->x0, (long*)&prim->x1,
                  (long*)&prim->x2, (long*)&prim->x3, &depth, &flag);
    func_80155560(D_801F3F20[D_801F3F18[arg0][j]] +
                      ((arg1 * D_801F3F30[D_801F3F18[arg0][j]] << 8) & 0xFFF80000),
                  (void*)prim, 1);
    GpuAppendPrim(5, 0x28);
  }
  PopMatrix();
}
