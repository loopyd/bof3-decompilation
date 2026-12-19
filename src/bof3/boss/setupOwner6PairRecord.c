#include "bof3/bof3.h"

/* Owner-record helpers of the shared main executable this archive family's
 * battle setup hooks call: 0x800AC844 clears bit 0x40 in the leading byte of
 * the record selected by the owner id, 0x800AC870 starts the owner record band
 * its second argument points at for that owner, and 0x800AC754 returns the base
 * of the first 0x98-byte work record whose kind byte is 7 and whose owner byte
 * matches that id. */
void func_800AC844(u8 id);                     /* @source 0x800AC844 */
void func_800AC870(u8 id, u8* band, s32 mode); /* @source 0x800AC870 */
u8* func_800AC754(u8 id);                      /* @source 0x800AC754 */

/* Shared main-executable lookup helper: it applies the main lookup record
 * whose id matches its argument to the active work record, so the argument
 * here is a record id. The shared executable's own map binds this name at
 * 0x8014DD3C; this target keeps the generated raw spelling. */
void applyMainLookupRecord(s32 entry); /* @source 0x8014DD3C */

/* Resource request helper of the shared main executable; the two halves below
 * request resource 1 and resource 0 after publishing the work record. */
void selectActiveWorkSequence(u32 resource); /* @source 0x8014D6B8 */

/* Scratchpad work-record cursor: the record func_800AC754 returns is published
 * here so the later steps read it without a second lookup. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

/* Base of the two 0x118-byte-strided enemy work record bands this hook starts;
 * the second owner's band is 0x118 above this base. Only their addresses are
 * taken here. */
extern u8 enemyReserveRecordsTable[]; /* @source 0x801EB630 @kind unknown */

/* The two adjacent halfword pairs the hook copies into the published work
 * record at +0x58 and +0x5A: the first owner's pair sits at 0x801EB688 /
 * 0x801EB68A and the second's, one 0x118-byte record stride above, at
 * 0x801EB7A0 / 0x801EB7A2. */
extern u16 D_801EB688; /* @source 0x801EB688 @kind unknown */
extern u16 D_801EB68A; /* @source 0x801EB68A @kind unknown */
extern u16 D_801EB7A0; /* @source 0x801EB7A0 @kind unknown */
extern u16 D_801EB7A2; /* @source 0x801EB7A2 @kind unknown */

/* @source 0x800C2060
 * @behavior Battle setup hook of this overlay, the second member of the
 * handler trio the installer publishBattleHooks publishes into the shared
 * battle hook slot 0x801463A8; no jal in this payload reaches it and the
 * installer's store is the only word naming it. It runs the record setup of
 * owners 6 and 7 straight through with no guard. For owner 6 it clears the
 * owner flag with func_800AC844(6), starts the band 0x801EB630 with
 * func_800AC870(6, 0x801EB630, 1), publishes the work record func_800AC754(6)
 * returns into the scratchpad cursor 0x1F800044, calls applyMainLookupRecord(0x5F),
 * clears record bytes 0x2A and 0x48, requests resource 1 through
 * selectActiveWorkSequence, and copies the halfword pair 0x801EB688/0x801EB68A into
 * record +0x58 and +0x5A. For owner 7 it repeats the same sequence with the
 * 0x118-byte-strided band 0x801EB748, resource 0 and the halfword pair
 * 0x801EB7A0/0x801EB7A2. Every store through the cursor re-reads the cell, and
 * the two halfword stores of one pair share one loaded base. Takes no
 * arguments and returns nothing; the 0x18-byte frame keeps $ra at 0x14 and $s0
 * at 0x10, $s0 holding the band base. Same body shape as the sibling setup
 * hook at 0x800C2208 of BIN/BOSS/BOSS004.EMI#13 with that sibling's outer
 * 0x80146328 guard and opposite 0x48/0x2A store order removed.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setupOwner6PairRecord(void) {
  u8* record;

  func_800AC844(6);
  func_800AC870(6, enemyReserveRecordsTable, 1);
  D_1F800044 = func_800AC754(6);
  applyMainLookupRecord(0x5F);
  D_1F800044[0x2A] = 0;
  D_1F800044[0x48] = 0;
  selectActiveWorkSequence(1);
  record = D_1F800044;
  *(u16*)(record + 0x58) = D_801EB688;
  *(u16*)(record + 0x5A) = D_801EB68A;
  func_800AC844(7);
  func_800AC870(7, enemyReserveRecordsTable + 0x118, 1);
  D_1F800044 = func_800AC754(7);
  applyMainLookupRecord(0x5F);
  D_1F800044[0x2A] = 0;
  D_1F800044[0x48] = 0;
  selectActiveWorkSequence(0);
  record = D_1F800044;
  *(u16*)(record + 0x58) = D_801EB7A0;
  *(u16*)(record + 0x5A) = D_801EB7A2;
}
