#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work. The body loads the cell once and takes unsigned byte 9
 * through it twice as the grey tint source. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle work record of the main executable at 0x801EB4E0. Only byte 8
 * is read here, as the mirror selector; the generated undefined_syms_auto.txt
 * row already binds the address, so no target-map row is needed. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Scratchpad halfword cell at 0x1F800000. The body takes this cell's address
 * once, which is why the original keeps the full address in a register (lui /
 * addiu) and then uses offset 0 for the store and both byte re-reads of the
 * unscaled tint, so the spelling below works through a halfword pointer. The
 * generated undefined_syms_auto.txt row already binds the address. */
extern u16 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */

/* Scratchpad byte cell at 0x1F800002, the scaled tint the body publishes. The
 * three byte re-reads take this cell through its own address symbol while the
 * halfword store keeps the plain constant address 0x1F800002, so the store
 * expands as lui $at / sh %lo($at) and each re-read as lui / lbu %lo; spelling
 * both through one materialized address register costs four instructions. A
 * D_<ADDRESS> declaration binds on its own. */
extern u8 scratchpadParamState; /* @source 0x1F800002 @kind data */

/* Shared main-executable graph-type query bound by this target's generated
 * support file; it takes no arguments and returns the integer graph type. */
s32 GetGraphType(void);
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* @source 0x801F00C4
 * @behavior Full-screen translucent quad drawer of this overlay, the handler
 *           the work step at 0x801EFF24 reaches through its jal while work
 *           byte 0 is set. It takes no arguments and returns nothing. It first
 *           picks a draw-mode word by graph type: 0xA5 when GetGraphType
 *           returns 1, 0xA5 again when the second call returns 2, and 0x35 for
 *           every other type; the arms share one store, so the first
 *           comparison hoists its constant into the branch delay slot. It
 *           seeds SetDrawMode at g_PrimCursor with dfe 0, dtd 1 and that word,
 *           and appends the 0xC-byte draw-mode packet with
 *           GpuAppendPrim(2, 0xC).
 *           It then takes a POLY_G4 at g_PrimCursor, seeds it with SetPolyG4,
 *           marks it semi-transparent with the argument 1, and writes the four
 *           vertices of the 320x240 screen rectangle. When bit 0 of byte 8 of
 *           the shared record at 0x801EB4E0 is set the vertices run x0 0, x1
 *           0x13F, x2 0, x3 0x13F; otherwise x0 0x13F, x1 0, x2 0x13F, x3 0,
 *           so that flag mirrors the quad. y0, y1 are 0 and y2, y3 are 0xEF
 *           in both arms, the last one written after the merge.
 *           The tint comes from work byte 9, reached through a single read of
 *           the 0x1F800044 cell. The body publishes that byte as a halfword
 *           through a pointer to 0x1F800000, publishes eight times that byte
 *           as a halfword at 0x1F800002, and then fills the four vertices with
 *           grey, all three channels equal: vertices 0 and 3 take the stored
 *           work byte, vertices 1 and 2 take the low byte of the shifted
 *           scratch halfword. Neither the scratch cells nor the record byte 8
 *           has an established role beyond this use, so both stay
 *           address-anchored. The quad is closed with GpuAppendPrim(2, 0x24).
 *           The tail re-arms the draw mode for whatever the caller emits next:
 *           the same graph-type selection with 0x25 for types 1 and 2 and 0x15
 *           for every other type, SetDrawMode at g_PrimCursor with dfe 0 and
 *           dtd 1, and a second 0xC-byte draw-mode packet.
 *           The 0x20-byte frame keeps $ra at 0x1C and $s0 at 0x18 across the
 *           calls. This span opens with addiu $sp,-0x20 and closes in jr $ra
 *           through its own frame, so it is whole code and the data lever did
 *           not apply. It starts at its own declared entry 0x801F00C4 and ends
 *           where the reviewed callStepPairTable row at 0x801F02A0 starts, so
 *           the carve lever did not apply. An exact byte search over every
 *           payload under out/binaries found exactly one copy of this
 *           0x1DC-byte span, the span's own bytes at offset 0x14C4, so the clone
 *           lever was declined; the sibling renderFullscreenVerticesMirrored
 *           at emi/bmagic/magic223/03 0x801EF1E8 is 0x1D8 bytes and differs in
 *           57 words, so it supplied statement order and operand forms only.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderFullscreenVerticesMirrored(void) {
  POLY_G4 *prim;
  u8 *work;
  u16 *shade;
  u8 tint;
  s32 mode;

  if (GetGraphType() == 1) {
    mode = 0xA5;
  } else if (GetGraphType() == 2) {
    mode = 0xA5;
  } else {
    mode = 0x35;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, mode, 0);
  GpuAppendPrim(2, 0xC);

  prim = (POLY_G4 *)g_PrimCursor;
  SetPolyG4(prim);
  SetSemiTrans(prim, 1);
  if (battleCurrentLocalWork[8] & 1) {
    prim->x0 = 0;
    prim->y0 = 0;
    prim->x1 = 0x13F;
    prim->y1 = 0;
    prim->x2 = 0;
    prim->y2 = 0xEF;
    prim->x3 = 0x13F;
    prim->y3 = 0xEF;
  } else {
    prim->x0 = 0x13F;
    prim->y0 = 0;
    prim->x1 = 0;
    prim->y1 = 0;
    prim->x2 = 0x13F;
    prim->y2 = 0xEF;
    prim->x3 = 0;
    prim->y3 = 0xEF;
  }

  work = g_battle_work;
  shade = &scratchpadTypeFlagsTable;
  tint = work[9];
  *shade = tint;
  SPAD_REF(u16, 0x2u) = work[9] << 3;
  prim->r0 = prim->r3 = tint;
  prim->g0 = prim->g3 = *(u8 *)shade;
  prim->b0 = prim->b3 = *(u8 *)shade;
  prim->r1 = prim->r2 = scratchpadParamState;
  prim->g1 = prim->g2 = scratchpadParamState;
  prim->b1 = prim->b2 = scratchpadParamState;
  GpuAppendPrim(2, 0x24);

  if (GetGraphType() == 1) {
    mode = 0x25;
  } else if (GetGraphType() == 2) {
    mode = 0x25;
  } else {
    mode = 0x15;
  }
  SetDrawMode((DR_MODE *)g_PrimCursor, 0, 1, mode, 0);
  GpuAppendPrim(2, 0xC);
}
