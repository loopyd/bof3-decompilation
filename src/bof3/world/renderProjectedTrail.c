#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Shared projection setup helper at 0x801AFE18: fills the 0x20-byte projection
 * scratch handed as its only argument. */
extern void func_801AFE18(void* arg0); /* @source 0x801AFE18 */

/* Shared projector at 0x801AFF04: projects the three-word point handed as arg0
 * into the screen pair at arg1. */
extern void func_801AFF04(const void* arg0, void* arg1); /* @source 0x801AFF04 */

/* Shared flat-line primitive initialiser at 0x8017AA80: the SDK SetLineF2
 * helper, which writes the packet header of the 0x10-byte flat line this body
 * fills before the Gouraud quads. No map symbol names it, so the tag carries
 * its address. */
extern void func_8017AA80(void* primitive); /* @source 0x8017AA80 */

/* The original copies each projected trail pair and the record colour word
 * with `lwl`/`lwr` + `swl`/`swr` word pairs, the code this compiler emits for a
 * word-sized block move whose type has alignment 1: each copied value and the
 * two colour words below are byte aggregates for that reason, not plain `u32`
 * cells. */
typedef struct TrailColourBytes {
  u8 bytes[4];
} TrailColourBytes;

/* @source 0x801F352C
 * @behavior Per-record trail drawer called by the eight-record table step
 *           loop at 0x801F3870 with the current active record of the
 *           0x800E486C table (the cursor published in D_801F44A4). It opens the
 *           drawing environment with the texture page GetTPage(0, 1, 0x3C0, 0)
 *           through SetDrawMode on the shared primitive cursor and appends the
 *           0xC-byte draw-mode packet, then fills the 0x20-byte projection
 *           scratch through func_801AFE18. Three descending steps over indices
 *           2, 1 and 0 copy each projected word of the trail slots at +0x44,
 *           +0x48 and +0x4C from the slot one lower in the +0x40 group and each
 *           word of the slots at +0x54, +0x58 and +0x5C from the one lower in
 *           the +0x50 group, shifting the four-slot projected trail one entry
 *           toward its tail. It then reprojects the record position at +0x18
 *           into the new head slot at +0x40 and the rotated point at +0x28 into
 *           the new head slot at +0x50 through func_801AFF04, copies the record
 *           colour word at +0x04 into a local current colour and into a local
 *           step colour whose three channels it divides by four, and draws a
 *           semi-transparent flat line through func_8017AA80 between the two
 *           newly projected head slots with the current colour, appended as the
 *           0x10-byte flat line. It then emits three semi-transparent Gouraud
 *           quads through SetPolyG4, each spanning trail slots i and i + 1 of
 *           both projected groups with the current colour on its first two
 *           vertices and the colour with one step subtracted on its last two,
 *           subtracting one step from the current colour after each quad, and
 *           appends each as the 0x24-byte Gouraud quad while the signed index
 *           remains below 3. Takes the record base as its only argument and
 *           returns nothing; its 0x58-byte frame holds two 4-byte colour
 *           aggregates at sp+0x18 and sp+0x20, the 0x20-byte scratch at
 *           sp+0x28, $ra at 0x54, $s2 at 0x50, $s1 at 0x4C and $s0 at 0x48.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderProjectedTrail(u8* record) {
  TrailColourBytes colour;
  TrailColourBytes step;
  u8 scratch[0x20];
  LINE_F2* line;
  POLY_G4* quad;
  s8 i;
  u8* p;
  u8* q;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(0, 1, 0x3C0, 0), 0);
  appendRenderPrim(1, 0xC);
  func_801AFE18(scratch);
  i = 2;
  do {
    *(TrailColourBytes*)(record + (i << 2) + 0x44) =
        *(TrailColourBytes*)(record + (i << 2) + 0x40);
    *(TrailColourBytes*)(record + (i << 2) + 0x54) =
        *(TrailColourBytes*)(record + (i << 2) + 0x50);
    i--;
  } while (i >= 0);
  func_801AFF04(record + 0x18, record + 0x40);
  func_801AFF04(record + 0x28, record + 0x50);
  step = *(TrailColourBytes*)(record + 4);
  colour = step;
  step.bytes[0] >>= 2;
  step.bytes[1] >>= 2;
  step.bytes[2] >>= 2;
  line = (LINE_F2*)g_PrimCursor;
  func_8017AA80(line);
  SetSemiTrans(line, 1);
  line->x0 = *(u16*)(record + 0x40);
  line->y0 = *(u16*)(record + 0x42);
  line->x1 = *(u16*)(record + 0x50);
  line->y1 = *(u16*)(record + 0x52);
  line->r0 = colour.bytes[0];
  line->g0 = colour.bytes[1];
  line->b0 = colour.bytes[2];
  appendRenderPrim(1, 0x10);
  i = 0;
  do {
    quad = (POLY_G4*)g_PrimCursor;
    SetPolyG4(quad);
    SetSemiTrans(quad, 1);
    p = record + (s8)i * 4;
    quad->x0 = *(u16*)(p + 0x40);
    quad->y0 = *(u16*)(p + 0x42);
    quad->x1 = *(u16*)(p + 0x50);
    quad->y1 = *(u16*)(p + 0x52);
    quad->r0 = colour.bytes[0];
    quad->g0 = colour.bytes[1];
    quad->b0 = colour.bytes[2];
    quad->r1 = colour.bytes[0];
    quad->g1 = colour.bytes[1];
    quad->b1 = colour.bytes[2];
    colour.bytes[0] -= step.bytes[0];
    colour.bytes[1] -= step.bytes[1];
    colour.bytes[2] -= step.bytes[2];
    q = record + ((s8)i + 1) * 4;
    quad->x2 = *(u16*)(q + 0x40);
    quad->y2 = *(u16*)(q + 0x42);
    quad->x3 = *(u16*)(q + 0x50);
    quad->y3 = *(u16*)(q + 0x52);
    quad->r2 = colour.bytes[0];
    quad->g2 = colour.bytes[1];
    quad->b2 = colour.bytes[2];
    quad->r3 = colour.bytes[0];
    quad->g3 = colour.bytes[1];
    quad->b3 = colour.bytes[2];
    appendRenderPrim(1, 0x24);
    i++;
  } while ((s8)i < 3);
}
