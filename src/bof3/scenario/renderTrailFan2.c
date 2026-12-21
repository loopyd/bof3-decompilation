#include "bof3/bof3.h"
#include "gpu/prim.h"

s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
void renderGivenFadingBlack(u16* center, s32 scale, s32 phase, u8 tint);

/* @source 0x801F90C8
 * @behavior Overlay trail draw pass over the 0x20 records of the
 * 0x18-byte-stride trail buffer handed in $a0. It arms the sprite draw mode
 * with GetTPage(0, 1, 0x3C0, 0), SetDrawMode at g_PrimCursor and the 0x0C-byte
 * mode packet, then emits the trailing end cap of the first record through
 * renderGivenFadingBlack with the record center at +0x10, its signed size
 * halfword at +0x16, its heading at +0x14 minus 0x400 and tint 0x80. It then
 * walks the 0x1F record pairs: when the packed screen word at +0x10 of the
 * current and next record differ it emits a semi-transparent POLY_G4 strip
 * segment with the two center pairs at +0x10 and the plus-0x400 rotated
 * radius offsets at vertex 1 and vertex 3, colored 0x80, black, 0x7C, black,
 * queues it with GpuAppendPrim, duplicates that 0x24-byte packet to the new
 * cursor and rewrites vertices 1 and 3 using the minus-0x400 angles, queues it
 * again, and lowers both tints by 4. A final renderGivenFadingBlack call emits
 * the cap of the last record with its heading plus 0x400 and the running tint.
 * Takes the buffer pointer in $a0 and returns nothing; its 0x38-byte frame keeps
 * $ra and $s0-$s6. Its only caller in this payload is the work-byte-2
 * dispatcher at 0x801F7AD0, which passes the trail buffer base 0x800E48E0 after
 * the trail rebuild helper at 0x801F8D98.
 *
 * Name evidence: a payload comparison of this span against the exact lift
 * renderTrailFan of emi/scenario/scena07/00 at 0x801F8BE8 shows the 0x358
 * bytes equal except for the two jal words that reach this payload's own
 * renderGivenFadingBlack at 0x801F9470 (scena07 calls its copy at 0x801F8F90;
 * both callees sit 0x3A8 bytes behind their caller). The statement order,
 * operand forms and offset spelling are that exact lift's, and this span's own
 * bytes supply the two callee words. Sources of this payload record the same
 * comparison: stateTrailBufferReload names the scena07 pass as the twin of the
 * scena08 copy at 0x801F90C8.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderTrailFan(u8* buffer) {
  POLY_G4* prim;
  POLY_G4* copy;
  u8* cur;
  u8* next;
  u8 colorA;
  u8 colorB;
  u16 i;
  u16 tpage;

  tpage = GetTPage(0, 1, 0x3C0, 0);
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, tpage, 0);
  GpuAppendPrim(1, 0xC);
  colorA = 0x80;
  colorB = 0x7C;
  cur = buffer;
  next = buffer + 0x18;
  i = 0;
  renderGivenFadingBlack((u16*)(cur + 0x10), *(s16*)(cur + 0x16),
                         (u16)(*(u16*)(cur + 0x14) - 0x400), 0x80);
  do {
    if (*(u32*)(cur + 0x10) != *(u32*)(next + 0x10)) {
      prim = (POLY_G4*)g_PrimCursor;
      SetPolyG4(prim);
      SetSemiTrans(prim, 1);
      prim->x0 = *(u16*)(cur + 0x10);
      prim->y0 = *(u16*)(cur + 0x12);
      prim->x1 = *(u16*)(cur + 0x10) +
                 ((*(u16*)(cur + 0x16) *
                   mathCosineFixed(*(u16*)(cur + 0x14) + 0x400)) >> 12);
      prim->y1 = *(u16*)(cur + 0x12) +
                 ((*(u16*)(cur + 0x16) *
                   mathSineFixed(*(u16*)(cur + 0x14) + 0x400)) >> 12);
      prim->x2 = *(u16*)(next + 0x10);
      prim->y2 = *(u16*)(next + 0x12);
      prim->x3 = *(u16*)(next + 0x10) +
                 ((*(u16*)(next + 0x16) *
                   mathCosineFixed(*(u16*)(next + 0x14) + 0x400)) >> 12);
      prim->y3 = *(u16*)(next + 0x12) +
                 ((*(u16*)(next + 0x16) *
                   mathSineFixed(*(u16*)(next + 0x14) + 0x400)) >> 12);
      prim->r0 = prim->g0 = prim->b0 = colorA;
      prim->r1 = prim->g1 = prim->b1 = 0;
      prim->r2 = prim->g2 = prim->b2 = colorB;
      prim->r3 = prim->g3 = prim->b3 = 0;
      GpuAppendPrim(1, 0x24);
      copy = (POLY_G4*)g_PrimCursor;
      *copy = *(copy - 1);
      copy->x1 = *(u16*)(cur + 0x10) +
                 ((*(u16*)(cur + 0x16) *
                   mathCosineFixed(*(u16*)(cur + 0x14) - 0x400)) >> 12);
      copy->y1 = *(u16*)(cur + 0x12) +
                 ((*(u16*)(cur + 0x16) *
                   mathSineFixed(*(u16*)(cur + 0x14) - 0x400)) >> 12);
      copy->x3 = *(u16*)(next + 0x10) +
                 ((*(u16*)(next + 0x16) *
                   mathCosineFixed(*(u16*)(next + 0x14) - 0x400)) >> 12);
      copy->y3 = *(u16*)(next + 0x12) +
                 ((*(u16*)(next + 0x16) *
                   mathSineFixed(*(u16*)(next + 0x14) - 0x400)) >> 12);
      colorA -= 4;
      colorB -= 4;
      GpuAppendPrim(1, 0x24);
    }
    cur += 0x18;
    next += 0x18;
    i++;
  } while (i < 0x1F);
  renderGivenFadingBlack((u16*)(cur + 0x10), *(s16*)(cur + 0x16),
                         (u16)(*(u16*)(cur + 0x14) + 0x400),
                         (u8)(colorA & 0xFF));
}
