#include "bof3/ui/shop00_internal.h"

/* @source 0x801D62DC
 * @behavior Shop UI phase step at entry 1 of the phase step table flagRebuildPhaseTable,
 *           which the dispatcher dispatchUiPhaseTable2 selects with the UI phase byte
 *           D_80148651; the entry-0 step
 *           publishShopFlagsUnless advances that
 *           byte into this step. It runs only while the shared gate halfword
 *           frontModeGate reads zero, and every run starts by appending the
 *           fullscreen dim tile through appendFullscreenDimTile. It then divides
 *           on the world/selection id D_80143F00: for the ids 0xBB and 0xC1, and
 *           for 0xBF while the shared scenario-state byte scenarioState reads 0xE
 *           and flag 5 of the work-context word D_8014686C passes the shared flag
 *           tester testSharedFlagBit, it walks the four overlay halfwords D_801E6100
 *           with an unsigned byte counter and calls the main-exe per-entry helper
 *           func_8016BB6C with the constant 0 and the row index of every nonzero
 *           entry. Every other id takes the rebuild arm: it stores 0xFF into the
 *           main-RAM record index byte frontSelection (the same none-selected value
 *           the battle overlays store there) and picks the group of the
 *           sixteen-byte table D_801E537C - 1 after clearing save flag 0x77 of
 *           the flag bank exeFlagBank through clearSharedFlagBit when the id is 0x85,
 *           2 when the id is 0xBF, and 0 otherwise. It then clears the low three
 *           bits of the shared world-flag halfword D_8014625A, stores the mode
 *           slot count func_801BDB7C(0) into the record-count byte D_80146254
 *           and switches the frontend mode through func_801C1400 with the
 *           constant 0. While that count is nonzero it walks the 0x140-byte work
 *           records at partyWorkRecordTable in index order: it publishes the record
 *           pointer into the scratchpad work cell 0x1F800044, hands the record's
 *           byte at +0x79 (carried by its own base workRecordField79Table) and the record
 *           index to the shared icon-record helper func_801C1254, requests the
 *           resource named by the record's byte at +0x08 through selectActiveWorkSequence,
 *           copies the three words of the group/slot record
 *           D_801E537C[group * 3 + slot] into the work record's +0x34, +0x38 and
 *           +0x3C words and clears its bytes at +0x01 through +0x04. It finishes
 *           by copying the main-RAM player position words sharedPositionXState and
 *           sharedPositionYState into the shared position pair renderPairXState and D_8014930C,
 *           resetting the shared overlay through func_80153DE8, and submitting
 *           the first word of the record that the pointer table selectedRecordPointerTable
 *           selects with D_80143F00 through func_801A3E50. Both arms end by
 *           advancing the UI phase byte D_80148651 by one, which hands the next
 *           frame to entry 2 dimTilePhaseStep2, while a set gate halfword leaves that
 *           byte untouched so the step repeats. The phase byte is read and
 *           written once per run and the three table words are the only stores
 *           into the work record besides the four cleared bytes. Takes no
 *           arguments and returns nothing; its 0x20-byte frame keeps only the
 *           return address and the three saved registers the two walks need.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateUpRowsTriples(void) {
  u8* phaseCell;
  u8 group;
  u8 row;
  u8 i;
  u32* recordWords;
  u32 triple;

  if (frontModeGate != 0) {
    return;
  }
  appendFullscreenDimTile();
  if (D_80143F00 == 0xBB || D_80143F00 == 0xC1 ||
      (D_80143F00 == 0xBF && scenarioState == 0xE &&
       testSharedFlagBit(D_8014686C, 5) != 0)) {
    for (row = 0; row < 4; row++) {
      if (D_801E6100[row] != 0) {
        func_8016BB6C(0, (s16)row);
      }
    }
  } else {
    group = 0;
    D_801448D8[0x751] = 0xFF;
    if (D_80143F00 == 0x85) {
      clearSharedFlagBit(&D_801448D8[0x650], 0x77);
      group = 1;
    }
    if (D_80143F00 == 0xBF) {
      group = 2;
    }
    D_8014625A &= 0xFFF8;
    D_80146254 = func_801BDB7C(0);
    func_801C1400(0);
    for (i = 0; i < D_80146254; i++) {
      scratchpadWorkRecordState = &workRecordTable[i * 0x140];
      func_801C1254(workRecordField79Table[i * 0x140], i);
      selectActiveWorkSequence(scratchpadWorkRecordState[8]);
      recordWords = (u32*)(scratchpadWorkRecordState + 0x34);
      recordWords[0] = D_801E537C[group][i][0];
      recordWords[1] = D_801E537C[group][i][1];
      /* The third word keeps its own name because the original loads it before
       * the first byte clear and stores it after the work cell is reloaded. */
      triple = D_801E537C[group][i][2];
      scratchpadWorkRecordState[1] = 0;
      recordWords[2] = triple;
      scratchpadWorkRecordState[2] = 0;
      scratchpadWorkRecordState[3] = 0;
      scratchpadWorkRecordState[4] = 0;
    }
    primaryPlayerPosition = sharedPositionXState;
    D_8014930C = sharedPositionYState;
    func_80153DE8();
    func_801A3E50(*(u32*)selectedRecordPointerTable[D_80143F00]);
  }
  /* The original materializes the phase-byte address once and reuses that base
   * for the increment load and store (lui plus addiu, then lbu and sb through
   * one register), which a direct D_80148651 += 1 does not: that spelling folds
   * the low half into the load and stores through $at, as the exact phase step
   * dimTilePhaseStep2 shows. The exact entry-0 phase step
   * publishShopFlagsUnless takes this same pointer
   * form for this same byte. */
  phaseCell = (u8*)&D_80148651;
  *phaseCell += 1;
}
