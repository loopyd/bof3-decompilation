#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Shared engines this per-record drawer reaches: the grid-cell primitive
 * linker, the libgpu POLY_F3 setter verified in the shipped executable, and
 * the projector from a three-word point to a screen halfword pair. */
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */
void initFlatTrianglePacket(void* arg0); /* @source 0x8017A954 */
void func_801AFF04(const void* arg0, void* arg1);

/* The overlay-local four-halfword jitter table the record frame byte selects:
 * one 8-byte entry per frame value, four signed halfwords per entry. The eight
 * entries sit at payload offsets 0x1728 to 0x1767, starting with (-3, 4, 3, 6)
 * and (0, 7, 8, 0). */
extern u16 D_801F4328[];
extern u16 D_801F432A[];
extern u16 D_801F432C[];
extern u16 D_801F432E[];

/* @source 0x801F2E74
 * @behavior Per-record drawer of this overlay, the helper the work-table
 *   sweep stepWorkTableCountdowns (0x801F2FC4) calls for every record whose
 *   lead byte is set through its jal at 0x801F309C. It first arms the sprite
 *   draw mode for the record: GetTPage(0, 1, 0x3C0, 0) yields the texture
 *   page, that page is handed to SetDrawMode with the primitive published at
 *   g_PrimCursor and both dither fields clear, and the 0x0C-byte DR_MODE
 *   packet is then linked through the shared grid-cell primitive linker
 *   linkGridPrimitive at the record position words 0x18 and 0x1C with kind -2 and
 *   size class 0x0C. The cursor slot that follows is seeded as a POLY_F3
 *   through initFlatTrianglePacket, turned semi-transparent, and the record position
 *   triple at 0x18 is projected into that flat triangle first corner by
 *   func_801AFF04. The second and third corners are that projection plus the
 *   four signed halfwords of the 8-byte jitter entry the record frame byte at
 *   +0x04 selects from the overlay tables at 0x801F4328, 0x801F432A,
 *   0x801F432C and 0x801F432E, so x1 = x0 + halfword 0, y1 = y0 + halfword 1,
 *   x2 = x0 + halfword 2 and y2 = y0 + halfword 3; the triangle takes r0 = 0
 *   with g0 and b0 both from the record fade byte at +0x03, and its 0x14
 *   bytes are linked at the same cell position with kind -2 and size class
 *   0x14. It takes the record base as its only argument, returns nothing and
 *   writes no record field; the 0x58-byte frame holds the outgoing argument
 *   slot of SetDrawMode, the review-flagged reservation below and the saved
 *   registers of the calls that outlive $v0.
 *
 * Name evidence: the only payload word or jal that names 0x801F2E74 is the
 *   jal at 0x801F309C inside the work-table sweep stepWorkTableCountdowns
 *   (0x801F2FC4), which calls it once per live record with the record base.
 *   The body emits exactly one flat triangle primitive, sized by the record
 *   frame byte through the overlay jitter table above, so the name states the
 *   emitted primitive and the per-record argument. The table addresses
 *   0x801F4328 to 0x801F432E are overlay-local and already bound by the
 *   generated undefined-symbol rows of this target.
 *
 * Shape evidence: a payload scan over all 398 extracted binaries under
 *   out/binaries found this 336-byte body once, at file offset 0x274 of this
 *   target, so no byte-identical sibling exists and the clone lever is
 *   declined. The four jitter-table immediates are overlay-local, so each
 *   candidate twin differs in those absolute words in any case. A second scan
 *   that compares opcode, register and sequence fields found one other member,
 *   the 0x150-byte per-record emitter at offset 0x824 of
 *   emi/scenario/scena09/00 (0x801F7424, whose lifted source is already
 *   exact): 83 of its 84 instructions are identical to this body, and the one
 *   remaining word is the kind argument of the first linkGridPrimitive call
 *   (kind 0 there, -2 here). That disassembly is original bytes, so it
 *   supplied the statement order, the operand forms, the record-local reads at
 *   0x18/0x1C, 0x04 and 0x03, the declaration style and the SetDrawMode
 *   argument shape; the four jitter-table addresses and the stored kind -2
 *   come from this span's own bytes.
 *
 *   The frame byte at +0x04 and the fade byte at +0x03 are spelled at each
 *   site rather than cached, because every halfword store through the
 *   primitive aliases them and the original reloads both. The record is
 *   reached only as the engine linker two coordinate words and the projector
 *   source, so the leading 0x28-byte record model the caller keeps stays
 *   callers-local and this source reads the bytes it touches.
 *
 * Frame reservation: the original frame is 0x30 bytes larger than this body
 * owns - 0x58 against the 0x28 its own locals need - and every instruction
 * outside the prologue and epilogue already matches, so the reservation comes
 * from a declaration the original translation unit carried that emitted no
 * code. The bytes constrain only that size, so `reserved_frame` is a
 * reconstruction choice flagged for review and not recovered source: the same
 * reservation and the same 0x58-byte frame measured exact in the shape
 * sibling 0x801F7424, and dropping it leaves an otherwise exact body with a
 * 0x28-byte frame whose first difference is the prologue `addiu sp,sp,-0x28`
 * at offset 0x0000.
 * @status exact
 * @match 100.00
 * @residual none
 */
void emitFlatTriangleRecord(
    u8* record) {
  POLY_F3* prim;
  u16      tpage;
  u8       reserved_frame[0x30];

  tpage = GetTPage(0, 1, 0x3C0, 0);
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, tpage, 0);
  linkGridPrimitive(FIELD_REF(s32, record, 0x18u), FIELD_REF(s32, record, 0x1Cu),
                -2, 0xC);

  prim = (POLY_F3*)g_PrimCursor;
  initFlatTrianglePacket(prim);
  SetSemiTrans(prim, 1);
  func_801AFF04(record + 0x18, &prim->x0);

  prim->x1 = prim->x0 + D_801F4328[record[4] * 4];
  prim->y1 = prim->y0 + D_801F432A[record[4] * 4];
  prim->x2 = prim->x0 + D_801F432C[record[4] * 4];
  prim->y2 = prim->y0 + D_801F432E[record[4] * 4];

  prim->r0 = 0;
  prim->g0 = record[3];
  prim->b0 = record[3];

  linkGridPrimitive(FIELD_REF(s32, record, 0x18u), FIELD_REF(s32, record, 0x1Cu),
                -2, 0x14);
}
