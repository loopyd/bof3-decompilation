#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-record pointer cell this overlay publishes and every record
 * handler of the target reads. The original re-materialises the cell with its
 * own lui/lw pair at each use, so every access group reloads the cell.
 * @source 0x1F800044 @kind bss
 */
extern u8* D_1F800044;

/* Corner depth anchor of the scratchpad vector deck: the depth cell of the
 * first corner vector sits at 0x1F800018, and the four corner vectors at
 * 0x1F800014 are reached through this anchor. The original materialises the
 * anchor once in the shared block after the route branch.
 * @source 0x1F800018 @kind data
 */
extern s16 scratchpadEdgeZState;

/* The four scratchpad corner vectors at 0x1F800014 that RotTransPers4 projects
 * into the packet corner pairs. The closing quad of the body names this deck
 * directly, which is why the anchor above and this deck are both kept.
 * @source 0x1F800014 @kind data
 */
extern SVECTOR scratchpadVectors[];

/* Per-pass row table of this overlay at 0x801F5018: the two signed scale bytes
 * that size the quad through the unsigned work halfword 0x30, followed by the
 * word entries the closing quad takes at the work record index 0x32. The
 * original reloads the byte for every pass and leaves the sign extension to
 * its own instruction pair, which only a volatile view keeps.
 * @source 0x801F5018 @kind data
 */
extern volatile u8 D_801F5018[];

/* Shared texture-state filler of the main executable: it completes the packet
 * with the packed texture-state word in its first argument.
 * @source 0x80155560 @kind function
 */
void func_80155560(u32 arg0, void* arg1, s32 arg2);
/* Shared primitive linker of the main executable: it links the packet at the
 * record position pair 0x34/0x38 with the given kind and advances by the
 * given size class.
 * @source 0x80155A08 @kind function
 */
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3);

/* @source 0x801F31AC
 * @behavior Overlay draw routine of this payload, called by the three
 *           state handlers of the front-end series (0x801F2CA0 with mode 0,
 *           0x801F2FA4 and 0x801F311C with mode -1 when the record halfword at
 *           0x32 is zero and mode 0 when it is not). It takes the signed byte
 *           mode as its single argument.
 *           It seeds the four scratchpad corner vectors at 0x1F800014 from the
 *           work record published at the scratchpad pointer cell 0x1F800044:
 *           route byte 0x08 set folds ((halfword 0x3A - 0x80) << 7) | 0x40 into
 *           all four y cells, route byte clear folds ((halfword 0x36 - 0x80)
 *           << 7) | 0x40 into all four x cells, the depth cells at 0x1F800018
 *           and 0x1F800020 take the unsigned work halfword 0x3E less the
 *           unsigned work halfword 0x2E and the cells at 0x1F800028 and
 *           0x1F800030 take halfword 0x3E unchanged.
 *           Two passes then tag one POLY_FT4 at the shared primitive cursor
 *           with flat shading each. The free column takes the work halfword at
 *           0x36 shifted by the pass index when the route byte is set and the
 *           halfword at 0x3A when it is clear, offset by the product of the
 *           unsigned work halfword 0x30 and the signed table byte
 *           0x801F5018[pass] plus 0x40 for vectors 0 and 2 and minus 0x40 for
 *           vectors 1 and 3. RotTransPers4 projects the vectors into the
 *           packet corner pairs, func_80155560 fills the texture state from
 *           (work byte 0x08 << 21) | (work word 0x20 + pass), and linkGridPrimitive
 *           links the packet at the record words 0x34 and 0x38 with the signed
 *           byte mode and size 0x28.
 *           When the signed work halfword 0x32 is nonzero it tags one further
 *           POLY_FT4 and folds the same free column as (halfword << 7) -
 *           0x40C0 and ((halfword - 0x81) << 7) | 0x40, projects the deck again
 *           without touching the depth cells, fills its texture state from the
 *           word table at 0x801F5018 indexed by that halfword and links it at
 *           the same record position pair with kind 0 and size 0x28.
 *           Takes the mode by value and returns nothing; its 0x50-byte frame
 *           keeps $ra at 0x48, $s0 through $s5 below it and the projection
 *           depth and flag results at 0x28 and 0x2C.
 *
 * Name evidence: the body's own instructions and constants fix the work. Each
 * pass tags a POLY_FT4 through SetPolyFT4 and SetShadeTex, projects the four
 * scratchpad vectors through RotTransPers4 and fills the texture state through
 * the shared 0x80155560 filler, which is the textured quad draw of the same
 * family as 0x801F30D4 and 0x801F3108 of the sibling overlays. The two passes
 * sit on consecutive cell coordinates: the free column is built from the
 * record cell halfword 0x36 (route set) or 0x3A (route clear) plus the pass
 * index, and the target's exact record handlers 0x801F3020 and 0x801F2CA0
 * establish those two halfwords as the record's cell coordinates. The closing
 * quad shifts the same coordinate one cell back ((halfword - 0x81) << 7).
 *
 * Shape evidence: a comparison of this 0x42C-byte span against the 174
 * payloads that share its load address 0x801F2C00, this one included, finds no
 * byte-identical body, so no clone or twin applies. The nearest sibling at
 * 0x801F313C of emi/world03/area147/13 carries the same statement order and
 * call shapes but differs in its depth fold, its texture-state operand and the
 * extra depth store of its closing quad, so it is shape evidence only and
 * every literal here comes from this span's own bytes.
 *
 * Spelling evidence: the gate measurements fix the clean-C shapes of this
 * body. One shared record pointer local across the nine reload points measured
 * 169/267 instructions (60.57%, 1068->1116 bytes) with the pointer allocated
 * to $t0 in every region. One pointer local per reload point measured 240/267
 * (1068->1064) with the loop arm arithmetic reassociated onto the loaded
 * halfword, because the fold turns a shared offset local into (halfword -
 * 0x80) + pass. Giving each pass arm its own block-scoped offset local,
 * keeping the pass index initialisation as one statement after the route
 * branch, and reading the closing-quad deck cells through the live vector
 * pointer measured 267/267 instructions with 1068->1068 bytes (exact); a
 * shared offset local still measured 249/267 because its allocation swaps the
 * pointer and the offset into $a0/$a1 and lets the offset slip into the branch
 * delay slot.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderTexturedCellQuads(
    s32 arg0) {
  POLY_FT4* prim;
  s16* vx;
  s16* vy;
  s16* vz;
  volatile u8* row;
  s32 i;
  s32 value;
  s32 prod;
  s32 depthA;
  s32 depthB;
  long depth;
  long flag;
  u8* entryWork;
  u8* depthWork;
  u8* passWork;
  u8* linkWork;
  u8* quadWork;
  u8* tailWork;
  u8* closeWork;
  u8* closeIndexWork;
  u8* closeLinkWork;

  entryWork = D_1F800044;
  if (entryWork[8] != 0) {
    value = ((FIELD_REF(s16, entryWork, 0x3Au) - 0x80) << 7) | 0x40;
    SPAD_REF(s16, 0x16u) = SPAD_REF(s16, 0x1Eu) = SPAD_REF(s16, 0x26u) =
        SPAD_REF(s16, 0x2Eu) = value;
  } else {
    value = ((FIELD_REF(s16, entryWork, 0x36u) - 0x80) << 7) | 0x40;
    SPAD_REF(s16, 0x14u) = SPAD_REF(s16, 0x1Cu) = SPAD_REF(s16, 0x24u) =
        SPAD_REF(s16, 0x2Cu) = value;
  }
  i = 0;
  vz = &scratchpadEdgeZState;
  depthWork = D_1F800044;
  vx = (s16*)((u8*)vz - 4);
  depthA = FIELD_REF(u16, depthWork, 0x3Eu) - FIELD_REF(u16, depthWork, 0x2Eu);
  vy = (s16*)((u8*)vz - 2);
  SPAD_REF(s16, 0x20u) = depthA;
  *vz = depthA;
  depthB = FIELD_REF(u16, depthWork, 0x3Eu);
  row = D_801F5018;
  SPAD_REF(s16, 0x30u) = depthB;
  SPAD_REF(s16, 0x28u) = depthB;
  do {
    prim = (POLY_FT4*)g_PrimCursor;
    SetPolyFT4(prim);
    SetShadeTex(prim, 0);
    passWork = D_1F800044;
    if (passWork[8] != 0) {
      s32 offset;

      offset = (i - 0x80);
      prod = FIELD_REF(u16, passWork, 0x30u) * (s8)*row + 0x40;
      value = ((FIELD_REF(s16, passWork, 0x36u) + offset) << 7) - prod;
      vx[8] = value;
      vx[0] = value;
      prod = FIELD_REF(u16, passWork, 0x30u) * (s8)*row - 0x40;
      value = ((FIELD_REF(s16, passWork, 0x36u) + offset) << 7) - prod;
      vx[12] = value;
      vx[4] = value;
    } else {
      s32 offset;

      offset = (i + 0x7F);
      prod = FIELD_REF(u16, passWork, 0x30u) * (s8)*row + 0x40;
      value = ((FIELD_REF(s16, passWork, 0x3Au) - offset) << 7) + prod;
      vy[8] = value;
      vy[0] = value;
      prod = FIELD_REF(u16, passWork, 0x30u) * (s8)*row - 0x40;
      value = ((FIELD_REF(s16, passWork, 0x3Au) - offset) << 7) + prod;
      vy[12] = value;
      vy[4] = value;
    }
    RotTransPers4((SVECTOR*)&vx[0], (SVECTOR*)&vx[4], (SVECTOR*)&vx[8],
                  (SVECTOR*)&vx[0xC], (long*)&prim->x0, (long*)&prim->x1,
                  (long*)&prim->x2, (long*)&prim->x3, &depth, &flag);
    linkWork = D_1F800044;
    func_80155560((linkWork[8] << 21) | (FIELD_REF(u32, linkWork, 0x20u) + i),
                  (void*)prim, 1);
    quadWork = D_1F800044;
    linkGridPrimitive(FIELD_REF(s32, quadWork, 0x34u),
                  FIELD_REF(s32, quadWork, 0x38u), (s8)arg0, 0x28);
    row++;
    i++;
  } while (i < 2);
  tailWork = D_1F800044;
  if (FIELD_REF(s16, tailWork, 0x32u) != 0) {
    prim = (POLY_FT4*)g_PrimCursor;
    SetPolyFT4(prim);
    SetShadeTex(prim, 0);
    closeWork = D_1F800044;
    if (closeWork[8] != 0) {
      value = (FIELD_REF(s16, closeWork, 0x36u) << 7) - 0x40C0;
      FIELD_REF(s16, vx, 0x10u) = value;
      FIELD_REF(s16, vx, 0x0u) = value;
      value = ((FIELD_REF(s16, closeWork, 0x36u) - 0x81) << 7) | 0x40;
      FIELD_REF(s16, vx, 0x18u) = value;
      FIELD_REF(s16, vx, 0x8u) = value;
    } else {
      value = ((FIELD_REF(s16, closeWork, 0x3Au) - 0x81) << 7) | 0x40;
      FIELD_REF(s16, vx, 0x12u) = value;
      FIELD_REF(s16, vx, 0x2u) = value;
      value = (FIELD_REF(s16, closeWork, 0x3Au) << 7) - 0x40C0;
      FIELD_REF(s16, vx, 0x1Au) = value;
      FIELD_REF(s16, vx, 0xAu) = value;
    }
    RotTransPers4(scratchpadVectors, scratchpadVectors + 1, scratchpadVectors + 2,
                  scratchpadVectors + 3, (long*)&prim->x0, (long*)&prim->x1,
                  (long*)&prim->x2, (long*)&prim->x3, &depth, &flag);
    closeIndexWork = D_1F800044;
    func_80155560(((u32*)D_801F5018)[FIELD_REF(s16, closeIndexWork, 0x32u)],
                  (void*)prim, 1);
    closeLinkWork = D_1F800044;
    linkGridPrimitive(FIELD_REF(s32, closeLinkWork, 0x34u),
                  FIELD_REF(s32, closeLinkWork, 0x38u), 0, 0x28);
  }
}
