#include "bof3/bof3.h"

/* Scratchpad pointer cell holding this overlay's work record. The body reads
 * the cell once and keeps that answer for both record accesses below. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind bss */

/* Movement step tables of the shared main-executable data section:
 * eight-byte records holding the first step word at 0x80181AC0 and the
 * second step word at 0x80181AC4, selected by the route byte at +0x08.
 * The original reads that byte once per table, which is why each of the
 * two statements below names it: it scales the byte by eight, element
 * index route * 2, and doubles each selected step word before storing it.
 * @source 0x80181AC0 @kind table */
extern s32 routeStepXTable[];
/* @source 0x80181AC4 @kind table */
extern s32 routeStepYTable[];

/* @source 0x801F45C8
 * @behavior Step-table builder of this overlay, called by the plain jal at
 *           0x801F4318 from the handler at 0x801F42C0 and by the plain jal
 *           at 0x801F4410 from the handler at 0x801F435C. It reads the work
 *           record through the scratchpad pointer cell 0x1F800044, selects
 *           the eight-byte step record of the route byte at +0x08 from the
 *           step tables 0x80181AC0 and 0x80181AC4, doubles each selected
 *           step word and stores the pair into the record delta words +0x0C
 *           and +0x10. Takes no arguments, returns nothing and keeps no
 *           frame; the cell is read once before both stores and the final
 *           store runs in the jr ra delay slot.
 * @status exact
 * @match 100.00
 * @residual none
 */
void doubleIndexedPair(
    void) {
  u8* work;

  work = D_1F800044;
  *(s32*)(work + 0x0C) = routeStepXTable[work[0x08] * 2] * 2;
  *(s32*)(work + 0x10) = routeStepYTable[work[0x08] * 2] * 2;
}