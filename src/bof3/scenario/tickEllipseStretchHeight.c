#include "bof3/bof3.h"

extern void renderWorkEllipseFan(void); /* @source 0x801D230C @kind function */

/* @source 0x801D12E0
 * @behavior Mirror work-state handler of this payload, entry 11 of the
 * handler run at 0x801D27CC and entry 8 of the run at 0x801D27D8. It reads
 * the work object pointer from scratchpad cell 0x1F800044, subtracts 0x40
 * from the signed extent halfword at 0x2E and adds 0x40 to the one at 0x30,
 * stores both and calls the work ellipse fan renderer at 0x801D230C. It then
 * ticks the object countdown byte at 0x09 down by one; when the decremented
 * byte reaches zero it re-arms that byte with 0x10 and advances the work byte
 * at 0x01 by one. Each later access re-reads the pointer cell because byte
 * stores through the loaded pointer may alias it. It takes no arguments,
 * returns nothing and its 0x18-byte frame only keeps $ra at 0x10 across the
 * render call.
 * @status exact
 * @match 100.00
 * @residual none
 */
void tickEllipseStretchHeight(void) {
  u32 slot_offset;
  u8* work;

  slot_offset = 0x44u;
  work = PSX_REF(u8*, SPAD_BASE + slot_offset);
  *(u16*)(work + 0x2E) = *(u16*)(work + 0x2E) - 0x40;
  *(u16*)(work + 0x30) = *(u16*)(work + 0x30) + 0x40;
  renderWorkEllipseFan();
  if (--PSX_REF(u8*, SPAD_BASE + slot_offset)[9] == 0) {
    PSX_REF(u8*, SPAD_BASE + slot_offset)[9] = 0x10;
    PSX_REF(u8*, SPAD_BASE + slot_offset)[1]++;
  }
}
