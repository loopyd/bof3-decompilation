#include "bof3/bof3.h"

extern u8 *scratchpadWorkPointer; /* @source 0x1F800044 @kind data */
extern u8 countdownFlags[]; /* @source 0x80145E90 @kind data */
extern u8 workRecordTable[]; /* @source 0x80146888 @kind data */

/* @source 0x801F7260
 * @behavior Handles work-byte-1 state 1 through the table at 0x801FCF24.
 * Reads the work pointer from scratchpad cell 0x1F800044. While work byte 9
 * is nonzero, sets bit 0x40 of the byte at 0x80145E90 and decrements work
 * byte 9. Otherwise clears that bit, clears byte 0 of each 0x98-byte record
 * at 0x80146888 selected by work bytes 3 and 4, and sets work byte 1 to 2.
 * Reloads the work pointer after each indexed record store, preserving the
 * original alias-sensitive accesses. Takes no arguments and returns no value.
 * @status exact
 * @match 100.00
 * @residual none
 */
void tickCountdownRecordClear(void) {
  u8 *work;
  u32 address_or_index;

  work = scratchpadWorkPointer;
  if (work[9] != 0) {
    countdownFlags[0] |= 0x40;
    work[9]--;
  } else {
    countdownFlags[0] &= ~0x40;
    /* The PSX address fits u32. Reuse it only after the byte store; the
     * second value is the freshly loaded unsigned record index, 0..255. */
    address_or_index = (u32)&workRecordTable[work[3] * 0x98];
    *(u8 *)address_or_index = 0;
    address_or_index = scratchpadWorkPointer[4];
    workRecordTable[address_or_index * 0x98] = 0;
    scratchpadWorkPointer[1] = 2;
  }
}
