#include "bof3/bof3.h"

extern u32 D_80146144; /* @source 0x80146144 @kind data */
extern u32 D_80146148; /* @source 0x80146148 @kind data */
extern s16 sampleMapHeight(s32 x, s32 y); /* @source 0x8015477C @kind function */

/* @source 0x801D0EF0
 * @behavior Work-state handler of this payload, entry 3 of the handler run
 * at 0x801D27CC and entry 0 of the run at 0x801D27D8. It reads the work
 * object pointer from scratchpad cell 0x1F800044, stores the shared main-RAM
 * words 0x80146144 and 0x80146148 into the object coordinates at 0x34 and
 * 0x38, and stores the shared distance helper's answer for those coordinates
 * shifted left 16 into the object word at 0x3C. It copies that triple into
 * the object words at 0x0C, 0x10 and 0x14, clears the first tint byte at 0x5D,
 * sets the second tint byte at 0x5E to -128, arms the countdown at 0x09 with
 * 0x20 and advances the work byte at 0x01 by one. It takes no arguments,
 * returns nothing and its 0x18-byte frame only keeps $ra at 0x10 across the
 * distance call; each store group re-reads the pointer cell because stores
 * through the loaded object pointer may alias it.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedWorkPosition(void) {
  u32 slot_offset;
  u8* work;
  u8* copy;
  u8* tint;
  u8* timer;
  u8* state;
  s16 distance;

  slot_offset = 0x44u;
  work = PSX_REF(u8*, SPAD_BASE + slot_offset);
  *(u32*)(work + 0x34) = D_80146144;
  *(u32*)(work + 0x38) = D_80146148;
  distance = sampleMapHeight(*(s32*)(work + 0x34), *(s32*)(work + 0x38));
  copy = PSX_REF(u8*, SPAD_BASE + slot_offset);
  *(s32*)(copy + 0x3C) = distance << 16;
  *(u8*)(copy + 0x5D) = 0;
  *(u32*)(copy + 0x0C) = *(u32*)(copy + 0x34);
  *(u32*)(copy + 0x10) = *(u32*)(copy + 0x38);
  *(u32*)(copy + 0x14) = *(u32*)(copy + 0x3C);
  tint = PSX_REF(u8*, SPAD_BASE + slot_offset);
  *(s8*)(tint + 0x5E) = -128;
  timer = PSX_REF(u8*, SPAD_BASE + slot_offset);
  *(u8*)(timer + 9) = 0x20;
  state = PSX_REF(u8*, SPAD_BASE + slot_offset);
  state[1]++;
}
