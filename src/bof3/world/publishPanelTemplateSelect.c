#include "bof3/world/area03004_internal.h"

/* @behavior AREA030 scratch-record publish step: when the shared phase byte 0x80145E92
 * reads 1 it clears the work-record state byte at scratch offset 2 and
 * returns; otherwise, once the shared halfword 0x8014930E has reached 0x39, it
 * sets that state byte to 3 and copies the shared template bytes
 * 0x80145EBA/0x80145ED9/0x80145EDA/0x80145EDB into scratch offsets
 * 0x2A/0x49/0x4A/0x4B, the shared words 0x80145EE0/0x80145EE4 into scratch
 * offsets 0x50/0x54 and the shared halfwords 0x80145EE8/0x80145EEA into
 * scratch offsets 0x58/0x5A, then calls queueUnprojectedActiveWork without
 * arguments.
 * @source 0x801D11C0
 * @status exact
 * @match 100.00
 * @residual none
 */
void publishPanelTemplateSelect(void) {
  u8* work;

  if (workRecordTypeTable == 1) {
    scratchpadWorkPointer[2] = 0;
    return;
  }
  if (renderCellYState >= 0x39) {
    /* The fixed-address cursor view, not the named scratchpadWorkPointer symbol: it is the
     * only representation that reproduces the original's constant-in-delay-slot
     * store schedule (li v0,3 ahead of the folded cursor load), because a single
     * use folds to lui/lw %lo instead of CSE-ing a shared cursor base
     * (sibling renderPanelPadGate records the same lever). */
    WORLD00_AREA030_SCRATCH_PTR[2] = 3;
  }
  scratchpadWorkPointer[0x2A] = panelStepModeState;
  scratchpadWorkPointer[0x49] = panelTemplateLeadState;
  scratchpadWorkPointer[0x4A] = panelTemplateModeState;
  scratchpadWorkPointer[0x4B] = panelTemplateKeyState;
  work = scratchpadWorkPointer;
  *(s32*)(work + 0x50) = panelTemplateValueState;
  *(s32*)(work + 0x54) = panelCursorBackupState;
  *(u16*)(work + 0x58) = panelSequenceOffsetState;
  *(u16*)(work + 0x5A) = panelOffsetCompanionState;
  queueUnprojectedActiveWork();
}
