#include "bof3/bof3.h"

#include <stdlib.h>

extern u8 D_80144ED0; /* @source 0x80144ED0 @kind data */
extern u32 stampMapBase; /* @source 0x8014931C @kind data */
extern s32 sharedPositionXState; /* @source 0x80145EC4 @kind data */
extern s32 sharedPositionYState; /* @source 0x80145EC8 @kind data */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */
extern s32 testSharedFlagBit(u32 bank, s32 index); /* @source 0x8015B5D4 @kind function */
void renderDistanceSizedQuad(void);

/* @source 0x801F2C60
 * @behavior Byte-2 state handler entry 0 of the six-entry handler table based
 *           at 0x801F4624, the table the overlay dispatcher at 0x801F2C1C
 *           indexes by the state byte at offset 0x02 of the work record
 *           published at the scratchpad pointer cell 0x1F800044: clears the
 *           record halfword at offset 0x30 and probes flag 0x0C of the shared
 *           flag bank at 0x80144ED0 through the resident tester 0x8015B5D4.
 *           When that flag is clear it stamps 0x50 into the byte at offset
 *           0x01 of the two map cells at 21 and 22 times the shared stride
 *           byte at 0x80104000 above the resident map base pointer word
 *           0x8014931C and stores 5 into the record state byte at offset 0x02;
 *           when the flag is set it stamps 0xA1 into those same two cells,
 *           increments the record state byte, and, when the shared camera
 *           coordinate word sharedPositionXState lies within 0x8000 of 0x28000 and
 *           sharedPositionYState lies within 0x10000 of 0x150000 or 0x160000, writes
 *           -0x100 into the record halfword at offset 0x30 and 3 into the
 *           state byte. Every path finishes by calling the overlay record draw
 *           routine renderDistanceSizedQuad at 0x801F314C. Takes no arguments
 *           and returns nothing; the record pointer is loaded before the call
 *           and its halfword clear fills the call delay slot.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRouteCameraDraw(void) {
  u8* stride;
  u8* work;

  FIELD_REF(u16, D_1F800044, 0x30) = 0;
  if (testSharedFlagBit((u32)&D_80144ED0, 0x0C) == 0) {
    stride = PSX_PTR(u8, 0x80104000u);
    *(u8*)(stampMapBase + stride[0] * 21 + 1) = 0x50;
    *(u8*)(stampMapBase + stride[0] * 22 + 1) = 0x50;
    D_1F800044[2] = 5;
  } else {
    stride = PSX_PTR(u8, 0x80104000u);
    *(u8*)(stampMapBase + stride[0] * 21 + 1) = 0xA1;
    *(u8*)(stampMapBase + stride[0] * 22 + 1) = 0xA1;
    D_1F800044[2]++;
    if (abs(sharedPositionXState - 0x28000) <= 0x8000 &&
        (abs(sharedPositionYState - 0x150000) <= 0x10000 ||
         abs(sharedPositionYState - 0x160000) <= 0x10000)) {
      work = D_1F800044;
      FIELD_REF(s16, work, 0x30) = -0x100;
      work[2] = 3;
    }
  }
  renderDistanceSizedQuad();
}
