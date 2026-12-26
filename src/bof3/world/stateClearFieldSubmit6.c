#include "bof3/bof3.h"

/* Work-record pointer cell in the shared scratchpad. It lies outside every
 * overlay payload and this target's map binds no name for it, so it keeps the
 * raw address spelling the exact lifts of the same cell use. */
extern u8 *D_1F800044; /* @source 0x1F800044 @kind data */

/* Shared submitter in the main executable. */
extern void submitBattleRecord(void *record); /* @source 0x80196718 @kind function */

/* @source 0x801F4008
 * @behavior Clears byte 0x48 of the work record published through the
 *           scratchpad pointer cell 0x1F800044, then reloads that cell and
 *           passes the record to the shared main-executable submitter
 *           submitBattleRecord. The cell is reloaded because the byte store may
 *           reach the cell word itself. The record pointer is loaded before the
 *           0x18-byte frame is created, and that frame only keeps $ra at 0x10
 *           across the call, which has a nop delay slot. Nothing in this
 *           payload jumps here: no jal encodes the address, and the word
 *           0x801F4008 occurs only once, at 0x801F5C30, the fifth entry of the
 *           code-pointer run that begins at 0x801F5C20 inside this overlay tail
 *           blob and whose base is named again by the word at 0x801F5C84 - so
 *           the entry takes no arguments and returns nothing. The role of
 *           record byte 0x48 is unknown.
 *           Clone evidence: this thirty-four-byte span is one of the eight
 *           byte-identical members of the duplicate group whose representative
 *           is emi/world00/area036/13@801F2C30 (payload offset 0x1408 in
 *           BIN/WORLD03/AREA145#14); statement order, operand forms and
 *           declaration style are transcribed from the exact sibling lifts
 *           stateClearFieldSubmit3.c and stateClearFieldSubmit5.c.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateClearFieldSubmit(void) {
  D_1F800044[0x48] = 0;
  submitBattleRecord(D_1F800044);
}