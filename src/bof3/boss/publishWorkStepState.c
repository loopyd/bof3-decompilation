#include "bof3/bof3.h"

typedef void (*Boss02316StepHandler)(u8 index);

/* The five table pointers this publisher selects from this payload's reviewed
 * 0x800C1A40 `textbin` row: 0x800C1A40 is the row's own label and 0x800C1A4C,
 * 0x800C1A58, 0x800C1A60 and 0x800C1A68 are its +0xC, +0x18, +0x20 and +0x28
 * words inside that same row, so each is referenced as its own data symbol
 * rather than as a row start. The row's pointer run starts at 0x800C1A70,
 * whose entry 0 is this function's address 0x800C1848. */
extern u8 resourceStepData; /* @source 0x800C1A40 @kind data */
extern u8 D_800C1A4C; /* @source 0x800C1A4C @kind data */
extern u8 D_800C1A58; /* @source 0x800C1A58 @kind data */
extern u8 D_800C1A60; /* @source 0x800C1A60 @kind data */
extern u8 D_800C1A68; /* @source 0x800C1A68 @kind data */

/* Current enemy work record pointer the main program publishes at 0x801EB4E8
 * and its battle overlays read back, the same cell the exact publishers of
 * this archive family write. */
extern u8 *battleCurrentEnemyWork; /* @source 0x801EB4E8 @kind unknown */

/* This payload's byte-indexed dispatcher at 0x800C1934, this overlay's next
 * code span: it masks its argument with 0xFF, scales it by four and calls the
 * entry of the 0x800C1AA0 handler table. */
void callIndexedHandler16(u8 index);

/* Shared main-program helper the whole boss archive family calls at the end of
 * its step setup; it takes no arguments and returns none here. */
extern void advanceFrontWorkSequence(void); /* @source 0x8014D978 */

/* @source 0x800C1848
 * @behavior Step-0 setup of this overlay's work state machine: reads the
 * record byte at +5 of the work record published at the scratchpad pointer
 * cell 0x1F800044 and publishes this state's work-record fields. When that
 * byte is 3 the record gets the in-row data pointer 0x800C1A4C at +0xEC and
 * 0x800C1A58 at +0xE8; when it is 4 the record gets 0x800C1A40 at +0xEC and
 * 0x800C1A60 at +0xE8; any other value gets 0x800C1A40 at +0xEC and
 * 0x800C1A68 at +0xE8. Each of those stores reloads 0x801EB4E8, and the
 * byte at +5 is re-read through the scratchpad cell for the second selection.
 * All paths then reload 0x801EB4E8, publish the indexed dispatcher
 * callIndexedHandler16 at +0xE4, store 2 into the state byte at +1 of the work
 * record the main program publishes at the scratchpad pointer cell
 * 0x1F800044 and call advanceFrontWorkSequence, the state store sitting in
 * that call's delay slot. The 0x18-byte frame only keeps $ra at 0x10; the
 * body takes no arguments and returns nothing. Both prologue and return path
 * place the boundary.
 * @status exact
 * @match 100.00
 * @residual none
 */
void publishWorkStepState(void) {
  u8 *work;

  if (SPAD_PTR_SLOT(u8, 0x44u)[5] == 3) {
    work = battleCurrentEnemyWork;
    FIELD_REF(void *, work, 0xECu) = &D_800C1A4C;
  } else {
    work = battleCurrentEnemyWork;
    FIELD_REF(void *, work, 0xECu) = &resourceStepData;
  }
  if (SPAD_PTR_SLOT(u8, 0x44u)[5] == 3) {
    work = battleCurrentEnemyWork;
    FIELD_REF(void *, work, 0xE8u) = &D_800C1A58;
  } else if (SPAD_PTR_SLOT(u8, 0x44u)[5] == 4) {
    work = battleCurrentEnemyWork;
    FIELD_REF(void *, work, 0xE8u) = &D_800C1A60;
  } else {
    work = battleCurrentEnemyWork;
    FIELD_REF(void *, work, 0xE8u) = &D_800C1A68;
  }
  work = battleCurrentEnemyWork;
  FIELD_REF(Boss02316StepHandler, work, 0xE4u) = callIndexedHandler16;
  SPAD_PTR_SLOT(u8, 0x44u)[1] = 2;
  advanceFrontWorkSequence();
}
