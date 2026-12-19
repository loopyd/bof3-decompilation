#include "bof3/bof3.h"

/* Shared main-executable helpers this handler reaches. 0x8014DD3C applies the
 * main lookup record whose id matches its argument to the active work record,
 * and 0x8014D6B8 requests a shared resource by id; the sibling lifts of this
 * archive family declare the same pair. 0x8015477C is the shared distance
 * helper the exact lift at 0x801CFC3C of another overlay declares with a word
 * result, and 0x8014D978 is the no-argument front-work update this target's
 * map already names. */
void applyMainLookupRecord(s32 entry);   /* @source 0x8014DD3C */
void selectActiveWorkSequence(u32 resource);        /* @source 0x8014D6B8 */
s32 sampleMapHeight(s32 x, s32 y);         /* @source 0x8015477C */
extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* Scratchpad work-record cursor of the shared main executable: the record
 * seedSubstepTimer seeds at byte 9, and every store below re-reads the cell
 * because a store through the pointer may alias the cell itself. */
extern u8 *D_1F800044; /* @source 0x1F800044 @kind data */

/* Shared battle bytes: 0x801462EA selects which work coordinate word this
 * handler shifts, 0x80146328 is the battle flag byte whose 0x4 bit it raises
 * and 0x801462ED is the flag byte whose bit (1 shifted by work byte 5) it
 * raises. */
extern u8 battleModeState; /* @source 0x801462EA @kind data */
extern u8 battleStateFlags; /* @source 0x80146328 @kind unknown */
extern u8 battlePhaseFlagState; /* @source 0x801462ED @kind unknown */

/* Record read through the shared pointer cell 0x801EB4E8: this handler stores
 * the address of interior word 0x800C272C into its word 0xEC, the slot the
 * installer at 0x800C18A4 fills with the 0x800C2720 run base. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* Interior word of the reviewed 0x800C2720 data row; this handler stores its
 * address, not its contents, so the row stays whole. */
extern u8 D_800C272C; /* @source 0x800C272C @kind data */

/* @source 0x800C1A4C
 * @behavior Overlay state handler for work-record byte 2 value 1: entry 1 of
 * the handler run at 0x800C2788 that callStateTable2788Boss indexes. It
 * decrements the substep countdown byte 9 of the 0x1F800044 work record seeded
 * by seedSubstepTimer and, while the decremented byte is nonzero, only runs
 * the shared front-work update 0x8014D978. At zero it applies main lookup
 * record 0x5F through 0x8014DD3C, stores 0 or 1 into record byte 0x2A and adds
 * 0x18000 to work word 0x38 or work word 0x34 according to whether shared byte
 * 0x801462EA reads 5, stores the shared helper 0x8015477C result for work
 * words 0x34 and 0x38 into record halfword 0x3E, publishes the address of
 * interior word 0x800C272C into word 0xEC of the record read through
 * 0x801EB4E8 under resource request 1 through 0x8014D6B8, raises bit 0x4 of
 * 0x80146328, raises the bit selected by work byte 5 in 0x801462ED, increments
 * record byte 2 and finally runs the shared front-work update. No jal in this
 * payload names it; the one in-image word naming it is the run entry at
 * 0x800C278C, word 1 of the 0x800C2788 run, so the overlay stepper that walks
 * that run is its caller and its argument roles stay structural.
 * @status exact
 * @match 100.00
 * @residual none
 */
void countDownSubstepTimer(void) {
  if (--D_1F800044[9] == 0) {
    applyMainLookupRecord(0x5F);
    if (battleModeState == 5) {
      D_1F800044[0x2A] = 0;
      *(u32 *)(void *)(D_1F800044 + 0x38) += 0x18000;
    } else {
      D_1F800044[0x2A] = 1;
      *(u32 *)(void *)(D_1F800044 + 0x34) += 0x18000;
    }
    {
      u16 answer;

      answer = (u16)sampleMapHeight(*(s32 *)(void *)(D_1F800044 + 0x34),
                                  *(s32 *)(void *)(D_1F800044 + 0x38));
      *(u16 *)(void *)(D_1F800044 + 0x3E) = answer;
    }
    *(u32 *)(void *)(battleCurrentEnemyWork + 0xEC) = (u32)&D_800C272C;
    selectActiveWorkSequence(1);
    {
      u8 *ptr;

      ptr = &battleStateFlags;
      *ptr |= 4;
    }
    battlePhaseFlagState = (u8)(battlePhaseFlagState | (1 << D_1F800044[5]));
    D_1F800044[2] = (u8)(D_1F800044[2] + 1);
  }
  advanceFrontWorkSequence();
}
