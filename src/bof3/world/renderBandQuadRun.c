#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell this overlay publishes. The original
 * loads it above its frame for the run bounds and reloads it inside the record
 * loop for the depth sample, so the body spells the named cell there and keeps
 * one pointer local only where the corner loop needs it. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind bss */

/* The four scratchpad vectors at 0x1F800014 that RotTransPers4 projects into
 * the primitive's four corner pairs. The corner loop writes their halfword
 * lanes through constant-address scratchpad lvalues, so this base only feeds
 * the four vector arguments. */
extern SVECTOR scratchpadVectors[]; /* @source 0x1F800014 @kind data */

/* Shared primitive cursor of the main executable, which every quad of the run
 * is built at. */
extern u8* g_PrimCursor; /* @source 0x8014598C @kind bss */

/* First record index of the run: one byte per doubled work record halfword
 * 0x36. */
extern u8 D_801F367C[]; /* @source 0x801F367C @kind data */

/* One past the last record index of the run: the same doubling of work record
 * halfword 0x36, re-read for every loop test. */
extern u8 D_801F367D[]; /* @source 0x801F367D @kind data */

/* Shade table of this overlay: two signed bytes per record byte 0, the entry
 * at the doubled index while the depth halfword 0x3E is at the rest depth
 * -0x200 and the next entry while it is not. Its eight bytes are 0, 0, 4, 1, 4,
 * 1, 0 and 0. */
extern s8 D_801F3674[]; /* @source 0x801F3674 @kind data */

/* The run's 8-byte records based at 0x801F36C0: word 0 packs the shade row in
 * byte 0, the corner offset row in byte 1, the row cell in byte 2 and the
 * column cell in byte 3, and the word at 0x801F36C4 is the record's
 * texture-state word. The record base is taken once as a running pointer for
 * word 0 and the first corner row lookup. The other two row lookups and the
 * texture-state word use their own symbol bases with the running byte offset. */
extern u8 D_801F36C0[]; /* @source 0x801F36C0 @kind data */
extern u8 D_801F36C1[]; /* @source 0x801F36C1 @kind data */
extern u8 D_801F36C4[]; /* @source 0x801F36C4 @kind data */

/* Corner offset rows: twelve signed bytes per record byte 1, three per corner
 * (x, y and z) in eighth-of-a-cell units, addressed as three byte symbols so
 * every corner access re-materialises its own base. */
extern s8 D_801F3684[]; /* @source 0x801F3684 @kind data */
extern s8 D_801F3685[]; /* @source 0x801F3685 @kind data */
extern s8 D_801F3686[]; /* @source 0x801F3686 @kind data */

/* Primitive linker of the main executable and the texture-state filler: the
 * linker moves the cell pair through the shared cell-size pair, links the
 * packet at the cursor with the given kind and advances the cursor by the given
 * size, and the filler writes the packed texture page, texture window and
 * colour lookup word into the packet at the cursor and starts its texture-state
 * run. */
extern void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2,
                          s32 arg3); /* @source 0x80155A08 */
extern void func_80155560(u32 arg0, void* arg1,
                          s32 arg2); /* @source 0x80155560 */

/* @source 0x801F3070
 * @behavior Draws one run of textured quads for the work record published at
 *           the scratchpad pointer cell 0x1F800044. The record's signed halfword
 *           0x36, doubled, indexes the two byte tables at 0x801F367C and
 *           0x801F367D, which give the first record index of the run and the
 *           one past its last. Nothing is drawn when the first is not below the
 *           last, and the bound is re-read after every record so a handler that
 *           shrinks it ends the run early.
 *           Each record is an 8-byte entry of the table based at 0x801F36C0.
 *           Its word 0 packs four bytes: the shade row at 0, the corner offset
 *           row at 1, the row cell at 2 and the column cell at 3, and the word
 *           at 0x801F36C4 is its texture-state word. The two cells are biased
 *           into the shared cell grid, ((cell - 0x80) << 7) + 0x40, and kept in
 *           the high halfword of a 16.16 corner pair whose low halfword the
 *           original preserves across the step, which is the `andi 0xFFFF` the
 *           pair takes at the top of every iteration.
 *           The four corners then take that column and row minus the corner
 *           offset rows at 0x801F3684 and 0x801F3685 shifted left seven, and
 *           the work record's depth halfword 0x3E plus the row byte at
 *           0x801F3686 shifted left seven as depth, all written into the four
 *           scratchpad vectors at 0x1F800014 in 8-byte steps. RotTransPers4,
 *           declared by the PsyQ header this target includes, projects them
 *           into the four corner pairs of the POLY_FT4 stamped at the shared
 *           primitive cursor with flat shading, and func_80155560 fills its
 *           texture state from the record's own texture-state word with
 *           texture-state argument 1.
 *           The record byte 0, doubled and stepped by one when the work record
 *           depth halfword 0x3E differs from -0x200, indexes the signed shade
 *           table at 0x801F3674, and that signed byte is passed to the linker
 *           linkGridPrimitive as its kind beside the two masked colour words of the
 *           record as the 16.16 position pair and 0x28 as the packet size. The
 *           run is walked with one byte offset and one record index, both
 *           advanced by the record step, and one running record pointer for the
 *           word 0 reads.
 *           Takes no arguments and returns nothing: this overlay's three handler
 *           steps 0x801F2C48, 0x801F2CAC and 0x801F2D28 call it with the
 *           argument registers untouched. The 0x50-byte frame keeps $ra and $s0
 *           to $s6 and the two RotTransPers4 result words, and the record's
 *           first cell load precedes the frame creation.
 *
 *           Boundary and levers: the payload span 0x801F3070-0x801F334F is one
 *           complete function of 0x2E0 bytes that opens on a pointer-cell load
 *           ahead of its frame, closes on its own jr $ra, and is called by the
 *           two exact handlers 0x801F2C48 and 0x801F2D28, so it is neither data
 *           nor a fragment and the data and carve levers do not apply. No other
 *           payload holds this body's record table, shade table and scratchpad
 *           vector sequence, so no clone dry-run was owed. The two masked colour
 *           words passed to the linker reuse the two coordinate locals x and y,
 *           which the original's register assignment shows: the same $s1 and $s2
 *           that carry the corner coordinates receive `(word >> 8) & 0xFF0000`
 *           and `word & 0xFF0000` before the call. The depth test -0x200 is
 *           assigned to a word local, which is the form that emits the
 *           original's branchless xor plus sltu pair.
 * @status partial
 * @match 90.22
 * @residual 166 of 184 instructions match at 736 -> 728 bytes. At +0x0058
 *           the exit branch lands eight bytes earlier because the first corner
 *           row loads from the record pointer instead of the indexed table.
 *           The scratchpad stores reverse the address operands and the shade
 *           table base loads before the packed record word.
 */
void renderBandQuadRun(void) {
  SVECTOR* vec;
  POLY_FT4* prim;
  u8* rec;
  u8* work;
  s32 index;
  s32 off;
  s32 x;
  s32 y;
  s32 cx;
  s32 cy;
  s32 i;
  s32 rowOff;
  s32 voff;
  s32 ox;
  s32 depthDelta;
  s32 rest;
  s8 shade;
  s8* shadeRow;
  u32 word;
  long p;
  long flag;

  index = D_801F367C[*(s16*)(D_1F800044 + 0x36) * 2];
  if (index < D_801F367D[*(s16*)(D_1F800044 + 0x36) * 2]) {
    vec = scratchpadVectors;
    rec = D_801F36C0 + index * 8;
    off = index * 8;
  record_loop:
    {
      x = x & 0xFFFF;
      prim = (POLY_FT4*)g_PrimCursor;
      y = y & 0xFFFF;
      SetPolyFT4(prim);
      SetShadeTex(prim, 0);
      i = 0;
      rowOff = 0;
      voff = 0;
      work = D_1F800044;
      x = x | ((((*(u32*)rec >> 24) - 0x80) << 7) + 0x40) << 16;
      y = y | (((((*(u32*)rec >> 16) & 0xFF) - 0x80) << 7) + 0x40) << 16;
      cx = x >> 16;
      cy = y >> 16;
    corner_loop:
      {
        ox = rec[1] * 12;
        ox = D_801F3684[rowOff + ox];
        FIELD_REF(s16, SPAD_ADDRESS(0x14u), voff) = cx - (ox << 7);
        ox = D_801F36C1[off] * 12;
        ox = D_801F3685[rowOff + ox];
        FIELD_REF(s16, SPAD_ADDRESS(0x16u), voff) = cy - (ox << 7);
        ox = D_801F36C1[off] * 12;
        depthDelta = D_801F3686[rowOff + ox] * 128;
        FIELD_REF(s16, SPAD_ADDRESS(0x18u), voff) =
            *(u16*)(work + 0x3E) + depthDelta;
        i++;
        rowOff += 3;
        voff += 8;
      }
      if (i < 4) goto corner_loop;
      RotTransPers4(vec, vec + 1, vec + 2, vec + 3, (long*)&prim->x0,
                    (long*)&prim->x1, (long*)&prim->x2, (long*)&prim->x3, &p,
                    &flag);
      func_80155560(*(u32*)(D_801F36C4 + off), prim, 1);
      word = *(u32*)rec;
      x = (word >> 8) & 0xFF0000;
      y = word & 0xFF0000;
      shadeRow = D_801F3674;
      shadeRow += (word & 0xFF) * 2;
      rest = (*(s16*)(D_1F800044 + 0x3E) != -0x200);
      shade = shadeRow[rest];
      linkGridPrimitive(x, y, shade, 0x28);
      off += 8;
      index++;
      rec += 8;
    }
    if (index < D_801F367D[*(s16*)(D_1F800044 + 0x36) * 2]) goto record_loop;
  }
}
