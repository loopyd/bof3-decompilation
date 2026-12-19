#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-record pointer cell. Naming the cell keeps the original's
 * per-access re-materialization (lui $vN,0x1F80 / lw $vN,68($vN)); the bare
 * constant address makes the compiler CSE 0x1F800044 into one saved register
 * and load through offset zero instead.
 * @source 0x1F800044 @kind data
 */
extern u8* scratchpadWorkPointer;

/* Shared projection scratch filler of the main executable. */
void func_801AFE18(void* arg0);

/* Overlay radial fan drawer at 0x801F352C: draws a semi-transparent Gouraud
 * triangle fan around the projected point with the converted extent and the
 * two colour bytes. */
void renderRadialTriangleFan(const void* origin, s16 extent, u8 centre_colour,
                             u8 rim_colour);

/* Overlay rotating-quad trail drawer at 0x801F2FB8: draws the quad trail of
 * one 0x4BC-byte record of the rotating-quad table at 0x800E4800. */
void renderRotatingQuadTrail(u8* record);

void appendRenderPrim(u8 arg0, u8 arg1);

/* @source 0x801F2CB0
 * @behavior Per-frame drawer for the three 0x4BC-byte records of the
 *           rotating-quad table at 0x800E4800. It arms the draw mode with
 *           GetTPage(0, 1, 0x380, 0x100), installs that page on g_PrimCursor
 *           through SetDrawMode with dfe 0 and dtd 1, queues the 0xC-byte
 *           packet under ordering-table slot 1, and builds the projected
 *           position vector from the work record words 0x34/0x38/0x3C at the
 *           scratchpad pointer cell 0x1F800044. It hands that point with the
 *           extent work byte 0x0A shifted left two and the colours 0x80 and 0
 *           to renderRadialTriangleFan, fills the 0x20-byte projection scratch
 *           through func_801AFE18 and then walks the three records: for each
 *           record it runs renderRotatingQuadTrail, raises the record halfword
 *           at 0x14 by four, increments work byte 0x0A and, once that byte
 *           passes 0x20, clamps it back to 0x20 and writes 0x80 to the record
 *           halfword at 0x14; it then lowers the record word at 0x08 by
 *           0x70000, raises the halfword at 0x10 by 0x40 and lowers the
 *           halfword at 0x12 by 0x18. After the walk it decrements work byte
 *           0x09 and, when that countdown reads zero, re-arms it with 0x20 and
 *           advances work byte 0x01. Takes no arguments, returns nothing and
 *           uses a 0x58-byte frame that holds the position vector, the
 *           projection scratch, the fifth argument slot of SetDrawMode and the
 *           saved return address with $s0-$s2.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRotatingQuadDrift(
    void) {
  VECTOR point;
  u8 scratch[0x20];
  u8* record;
  u8* work;
  u8* tickCursor;
  u8 countdown;
  u8 i;
  u16 tpage;

  tpage = GetTPage(0, 1, 0x380, 0x100);
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, tpage, 0);
  appendRenderPrim(1, 0xC);
  work = scratchpadWorkPointer;
  point.vx = *(s32*)(work + 0x34);
  point.vy = *(s32*)(work + 0x38);
  point.vz = *(s32*)(work + 0x3C);
  renderRadialTriangleFan(&point, work[0x0A] << 2, 0x80, 0);
  func_801AFE18(scratch);
  record = PSX_PTR(u8, 0x800E4800u);
  i = 0;
  do {
    renderRotatingQuadTrail(record);
    work = scratchpadWorkPointer;
    *(u16*)(record + 0x14) += 4;
    work[0x0A]++;
    work = scratchpadWorkPointer;
    if (work[0x0A] > 0x20) {
      work[0x0A] = 0x20;
      *(u16*)(record + 0x14) = 0x80;
    }
    *(s32*)(record + 0x08) += 0xFFF90000;
    *(u16*)(record + 0x10) += 0x40;
    *(u16*)(record + 0x12) -= 0x18;
    record += 0x4BC;
    i++;
  } while (i < 3);
  tickCursor = scratchpadWorkPointer;
  countdown = (u8)(tickCursor[9] - 1);
  tickCursor[9] = countdown;
  if (countdown == 0) {
    scratchpadWorkPointer[9] = 0x20;
    scratchpadWorkPointer[1]++;
  }
}
