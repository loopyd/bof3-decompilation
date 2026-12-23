#include "bof3/bof3.h"

/* Scratchpad work-record cursor cell 0x1F800044, bound by this target's own map
 * row. Naming the cell keeps the original's per-read address folding: written
 * as a constant-address dereference the build materializes 0x1F800044 once into
 * a callee-saved register and grows the frame, while the named cell emits the
 * original's lui %hi plus offset lw at every read. */
extern u8* scratchpadWorkRecord; /* @source 0x1F800044 @kind unknown */

/* Shared main-executable context seed this overlay's resource table is keyed
 * by; its generated auto-symbol row covers the address. */
extern u16 selectionContextSeedState;

/* Local resource table at 0x801F5900: four-byte rows of a 16-bit key followed
 * by the row's resource id, so the companion byte sits at 0x801F5902. Both
 * words are interior to the reviewed pointer run labelled workStepHandlers and keep
 * their generated auto-symbol rows. */
extern u16 D_801F5900[];
extern u8 D_801F5902[];

/* Shared resident resource request at 0x8014D6B8: takes the resource id and
 * consumes no result. */
void selectActiveWorkSequence(u32 resource); /* @source 0x8014D6B8 */

/* @source 0x801F3C50
 * @behavior Overlay step-1 handler, entry 1 of the step table at 0x801F61A0
 *           that the overlay update indexes with work-record byte 0x01.
 *           Snapshots work byte 0x0B into byte 0x07 and then acts on that mode
 *           through fresh reads of the record published at the scratchpad
 *           pointer cell 0x1F800044. Mode 1 walks the four-byte rows of the
 *           local table at 0x801F5900 until a row's key halfword equals the
 *           shared seed 0x80143F10, publishes that key as a word at record
 *           offset 0x18 and takes the resource id from the companion byte at
 *           0x801F5902 for the same row. Modes 2, 3 and 4 take resource ids 3,
 *           0 and 1, and any other mode returns without a request. Every
 *           requesting path clears the record word at 0x40, stores 0x10000 as
 *           a word at 0x44, stores 2 to byte 0x48 and 8 to byte 0x09, requests
 *           that resource through the shared helper 0x8014D6B8, and finally
 *           stores the state 2 to record byte 0x01. Takes no arguments, uses no
 *           result and saves only the return address and one callee-saved
 *           register.
 * @status exact
 * @match 100.00
 * @residual none
 */
void snapshotResourceKeyArm(
    void) {
  u8* work;
  u32 rowIndex;
  u32 keyOffset;
  u32 value;
  u32 state;
  u32 initialWord;

  work = scratchpadWorkRecord;
  work[0x07] = work[0x0B];

  if (scratchpadWorkRecord[0x0B] == 1) {
    value = selectionContextSeedState;
    rowIndex = 0;
    for (;;) {
      keyOffset = rowIndex * 4;
      if (value == FIELD_REF(u16, D_801F5900, keyOffset)) {
        goto found;
      }
      rowIndex++;
    }
  } else {
    work = SPAD_PTR_SLOT(u8, 0x44);
    value = work[0x0B];
    if (value == 2) {
      value = 3;
      goto arm;
    } else if (value == 3) {
      value = 0;
      goto arm;
    } else {
      goto mode_four;
    }
  }
found:
  work = scratchpadWorkRecord;
  initialWord = 0x10000;
  state = 2;
  FIELD_REF(u32, work, 0x18) = value;
  FIELD_REF(u32, work, 0x40) = 0;
  FIELD_REF(u32, work, 0x44) = initialWord;
  work[0x48] = state;
  scratchpadWorkRecord[0x09] = 8;
  value = FIELD_REF(u8, D_801F5902, rowIndex * 4);
  goto request;
mode_four:
  if (value != 4) {
    return;
  }
  value = 1;
arm:
  initialWord = 0x10000;
  state = 2;
  FIELD_REF(u32, work, 0x40) = 0;
  FIELD_REF(u32, work, 0x44) = initialWord;
  work[0x48] = state;
  scratchpadWorkRecord[0x09] = 8;
request:
  selectActiveWorkSequence(value);
  scratchpadWorkRecord[0x01] = state;
}
