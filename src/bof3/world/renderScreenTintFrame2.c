#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Graphics-type query of the shared main executable, called twice by this
 * body. This target's generated undefined-funcs map binds the address, so no
 * map row is added. */
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */
/* @source 0x8017B2B4 */
extern s32 GetGraphType(void);

/* POLY_F4 initialiser of the shared main executable: stamps the packet the
 * primitive cursor points at with its tag, code and length. Bound by the
 * generated undefined-funcs map. */
/* @source 0x8017A9A4 */
extern void func_8017A9A4(u32 primitive);

/* Four-byte blue-level table of this overlay's data blob at 0x801F3AB0, read
 * with the work-record byte at offset 0x02 as index. Its entries 0, 1, 2, 1
 * scale left by three to the run 0, 8, 16, 8. */
/* @source 0x801F3AB0 @kind table */
extern u8 D_801F3AB0[];

/* Shared per-frame counter of main RAM, read here masked to its low three
 * bits. Already bound by the generated undefined-syms map. */
/* @source 0x80143E6C @kind data */
extern u32 D_80143E6C;

/* Scratchpad pointer cell holding the overlay work record this body reads
 * twice. The target's generated map binds the raw name, and the symbol
 * spelling keeps each access a load of the cell instead of a constant base
 * held across the calls. */
/* @source 0x1F800044 @kind bss */
extern u8* D_1F800044;

/* @source 0x801F3404
 * @behavior Full-screen overlay tint emitter. Selects the draw-mode texture
 *           page 0x2A5 for graphics types 1 or 2 and 0xB5 otherwise through
 *           two successive GetGraphType calls, seeds that draw mode at the
 *           shared primitive cursor 0x8014598C with dfe 0, dtd 0 and no
 *           texture window, and appends its 0xC bytes under ordering class 3.
 *           It then stamps the same cursor through the shared POLY_F4
 *           initialiser 0x8017A9A4, sets that packet semi-transparency bit,
 *           writes the four screen corners (0,0), (0x140,0), (0,0xF0) and
 *           (0x140,0xF0) as the eight halfwords at offsets 0x08 to 0x16,
 *           fixes the red value at 0 and the green value at 0x30, and takes
 *           the blue value from the four-byte table at 0x801F3AB0 indexed by
 *           the work record byte at offset 0x02 of the scratchpad pointer
 *           cell 0x1F800044 and scaled left by three, then appends that
 *           0x18-byte packet under the same ordering class 3. On every eighth
 *           frame, where the shared frame counter 0x80143E6C reads zero in
 *           its low three bits, it re-reads that work pointer and rewrites
 *           the same state byte as (state + 1) & 3. The payload names no
 *           caller for it: no jal and no table word of this overlay holds
 *           0x801F3404, so the overlay loader is the only entry that reaches
 *           it. Takes no arguments and returns nothing; the 0x20-byte frame
 *           keeps $ra at 0x1C and $s0 at 0x18.
 *
 *           Representation notes from the measured shapes: the same body with
 *           the colour stores before the corners through byte-offset casts
 *           measured 64/72 at the original 288 bytes, first difference the
 *           0x140 constant register and its schedule slot, and the same
 *           cast spelling with the corners first measured 58/73 at 292 bytes;
 *           typing the packet as POLY_F4 and writing the four corner field
 *           pairs before the colour pair measured 72/72 at 288 bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderScreenTintFrame(
    void) {
  s32 page;
  POLY_F4* prim;
  u8* work;

  if (GetGraphType() == 1 || GetGraphType() == 2) {
    page = 0x2A5;
  } else {
    page = 0xB5;
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, page, 0);
  GpuAppendPrim(3, 0xC);
  prim = (POLY_F4*)g_PrimCursor;
  func_8017A9A4((u32)prim);
  SetSemiTrans(prim, 1);
  prim->x0 = 0;
  prim->y0 = 0;
  prim->x1 = 0x140;
  prim->y1 = 0;
  prim->x2 = 0;
  prim->y2 = 0xF0;
  prim->x3 = 0x140;
  prim->y3 = 0xF0;
  prim->r0 = 0;
  prim->g0 = 0x30;
  work = D_1F800044;
  prim->b0 = D_801F3AB0[work[2]] << 3;
  GpuAppendPrim(3, 0x18);
  if ((D_80143E6C & 7) == 0) {
    D_1F800044[2] = (D_1F800044[2] + 1) & 3;
  }
}
