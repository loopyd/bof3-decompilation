#include "bof3/bof3.h"
#include "gpu/prim.h"

/* The four scratchpad vectors at 0x1F800014 that RotTransPers4 projects. The
 * body keeps their base in a saved register and writes the halfword lanes
 * through it. */
extern SVECTOR scratchpadVectors[]; /* @source 0x1F800014 @kind data */

/* Scratchpad work-record pointer cell. The position words and the depth
 * halfword are read through this cell, and the queue arguments are recomputed
 * from a fresh read after the texture-state call. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

/* Shared rotation matrix at 0x801492E8 that the local transform is composed
 * under through MulMatrix2. */
extern MATRIX workRotationMatrix; /* @source 0x801492E8 @kind unknown */

/* Texture-state word pair: the two words 0xBD500128 and 0xBD500129 at
 * 0x801F42D4, selected by the band index through this body's one loop. */
extern u32 D_801F42D4[]; /* @source 0x801F42D4 @kind data */

/* Shared primitive texture-state filler of the main executable. */
void func_80155560(u32 arg0, void* arg1, s32 arg2);

/* Shared primitive linker of the main executable: the passed position pair in
 * fixed point, the ordering kind and the 0x28-byte packet size. */
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* @source 0x801F387C
 * @behavior Rotated textured quad band drawer of the overlay, called with one
 *           signed turn angle. It stores the negated angle as the y element of
 *           a rotation triplet at frame offset 0x30 with z then x zero, and the
 *           work-record position as a translation triplet at frame offset 0x28:
 *           the low halfword of record word 0x34, the low halfword of record
 *           word 0x38 and the unsigned halfword at 0x3E, each truncated into
 *           its short lane. It then pushes the GTE matrix stack, projects that
 *           translation with RotTrans into the translation field of a local
 *           matrix, builds the rotation with RotMatrix, composes the shared
 *           matrix at 0x801492E8 under it with MulMatrix2 and installs the
 *           result with SetRotMatrix and SetTransMatrix. The one loop runs two
 *           band steps: each loads the shared primitive cursor g_PrimCursor as
 *           a POLY_FT4, stamps it with SetPolyFT4 and clears SetShadeTex, fills
 *           the four scratchpad vectors at 0x1F800014 with all x lanes zero,
 *           y lanes (i + 1) * 128 for vectors 0 and 2 and i * 128 for vectors 1
 *           and 3, z lane -0x180 for vectors 0 and 1 and zero for vectors 2 and
 *           3, and projects them with RotTransPers4 into the primitive vertex
 *           words at +0x08, +0x10, +0x18 and +0x20 using frame locals for the
 *           projection depth and the GTE flag. The primitive then takes the
 *           texture-state word D_801F42D4[i] through func_80155560 with mode 1
 *           and is queued through linkGridPrimitive at ((record word 0x34 + 0x4000)
 *           << 9, (record word 0x38 + i * 128 + 0x4040) << 9) with ordering kind
 *           2 and size 0x28, reading the pointer cell once for both words. After
 *           the loop it pops the matrix stack. Takes one argument and returns
 *           nothing; its 0x78-byte frame keeps the return address at 0x74, the
 *           five saved registers at 0x60 through 0x70, the translation at 0x28,
 *           the rotation at 0x30, the matrix at 0x38, the flag at 0x58 and the
 *           projection depth at 0x5C.
 * @status partial
 * @match 94.78
 * @residual 109 of 115 instructions at 460 of 460 bytes. Every opcode, store
 *           order, memory access, call, frame slot and byte count agrees with
 *           the original; the six differing rows are operand-only swaps of the
 *           two callee-saved temporaries s1 and s2 (the loop step i + 1 and the
 *           band offset i * 128 exchange registers). More than thirty measured
 *           clean-C shapes, including named step and offset locals, alternate
 *           loop forms, declaration orders, direct and named pointer-cell reads
 *           and alternate vector statement orders, keep those two temporaries
 *           swapped while holding the same 109/115 and 460-byte result, and the
 *           nearest exact sibling renderStepBandQuads at 0x801F2EFC uses the
 *           opposite assignment for the same two values.
 *
 * Naming evidence: both in-overlay callers name this span as the rotated quad
 * band helper - renderTickQuadSpread passes the band selector byte from
 * D_801F4334 shifted left four, and func_801F3400 passes the byte table
 * D_801F4308 entry directly - while exact sibling renderStepBandQuads at
 * 0x801F2EFC carries the same two-step band loop with the same vector layout,
 * primitive stamps and queue calls without the rotation matrix, and the exact
 * sibling projectRotationHalfNegated in emi/bmagic/magic144/03 carries the same
 * PushMatrix, RotTrans, RotMatrix, MulMatrix2 at 0x801492E8, SetRotMatrix,
 * SetTransMatrix sequence. The range opens on its own prologue, ends on its own
 * jr ra at 0x801F3A40, and the next declared function starts at 0x801F3A48.
 */
void renderRotatedQuadBand(s32 arg0) {
  SVECTOR src;
  SVECTOR rotation;
  MATRIX matrix;
  long flag;
  long p;
  SVECTOR* vec;
  POLY_FT4* prim;
  s32 i = 0;

  rotation.vy = -arg0;
  rotation.vz = 0;
  rotation.vx = 0;
  src.vx = *(s32*)(D_1F800044 + 0x34);
  src.vy = *(s32*)(D_1F800044 + 0x38);
  src.vz = *(u16*)(D_1F800044 + 0x3E);
  PushMatrix();
  RotTrans(&src, (VECTOR*)matrix.t, &flag);
  RotMatrix(&rotation, &matrix);
  MulMatrix2(&workRotationMatrix, &matrix);
  SetRotMatrix(&matrix);
  SetTransMatrix(&matrix);
  vec = scratchpadVectors;
  for (; i < 2; i++) {
    prim = (POLY_FT4*)g_PrimCursor;
    SetPolyFT4(prim);
    SetShadeTex(prim, 0);
    vec[0].vy = vec[2].vy = (i + 1) << 7;
    vec[1].vy = vec[3].vy = i << 7;
    vec[0].vz = vec[1].vz = -0x180;
    vec[0].vx = vec[1].vx = vec[2].vx = vec[3].vx = 0;
    vec[2].vz = vec[3].vz = 0;
    RotTransPers4(vec, vec + 1, vec + 2, vec + 3, (long*)&prim->x0,
                  (long*)&prim->x1, (long*)&prim->x2, (long*)&prim->x3, &p,
                  &flag);
    func_80155560(D_801F42D4[i], (void*)prim, 1);
    linkGridPrimitive((*(s32*)(D_1F800044 + 0x34) + 0x4000) << 9,
                  ((*(s32*)(D_1F800044 + 0x38) + (i << 7)) + 0x4040) << 9, 2,
                  0x28);
  }
  PopMatrix();
}
