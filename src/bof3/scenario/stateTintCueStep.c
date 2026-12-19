#include "bof3/bof3.h"

extern u8 D_80143BB0;
extern u8 g_ScenarioProgress;

void renderFullscreenColorTile2(void);
void stateIndexedBaseService(void);
void startFrontendAction(u32 action);

/* @source 0x801F735C
 * @behavior Work-object step handler of this overlay, the word at 0x801FBF08:
 * entry 6 of the twelve-word work-object handler run tintStepHandlers
 * (0x801FBEF0..0x801FBF1C) that the frame dispatcher func_801F6EA4 indexes with
 * byte 0x01 of the scratchpad work object published at pointer slot 0x1F800044.
 * It takes no arguments and returns nothing. It first reads the work pointer
 * cell once (`lui $v0,0x1F80` / `lw $v0,0x44($v0)`, before the frame is
 * created), takes the object countdown byte 0x09, subtracts one and stores it
 * back. It re-reads the cell and branches on that byte: while it stays
 * non-zero the handler runs the two overlay helper calls
 * renderFullscreenColorTile2 and stateIndexedBaseService in that order and
 * returns. When the byte reads zero it increments the object phase byte 0x0B
 * through the reloaded pointer, re-reads the cell again and tests that byte:
 * when it equals 0x37 it stores 0xFF into the object tint triplet at 0x5F, 0x5E
 * and 0x5D in that order, re-reads the cell, stores 4 into the object dispatch
 * byte 0x01 and advances the shared progress byte g_ScenarioProgress; otherwise
 * it queues the front-end action startFrontendAction with the phase byte as its
 * argument, stores 2 into the shared front-end phase byte D_80143BB0 and 1 into
 * the object dispatch byte 0x01 through a fresh cell read. Both arms rejoin at
 * the renderFullscreenColorTile2 and stateIndexedBaseService pair, made with no
 * arguments and their results discarded. The 0x18-byte frame keeps only $ra at
 * 0x10 across them.
 *
 * Name evidence: the work-object byte-1 dispatcher and the shared work-record
 * layout are the ones the exact step siblings stateTintRampStep (0x801F72A0)
 * and stateTintQueueEnd (0x801F71DC) document; this body extends that phase
 * walk with the 0x0B counter and cues the front end through startFrontendAction,
 * whose shared role (front-end action queue helper) is recorded by the exact
 * sibling statePrimary8Substeps (0x801FB1B4).
 *
 * Clone declined: a scan of this 0xE8-byte body over all 398 extracted
 * payloads under out/binaries matched this span alone, at offset 0x75C of
 * emi/scenario/scena13/00.bin, so no byte-identical or relocation-different
 * twin exists. Data classification declined: the span opens with the work
 * pointer load and frame setup, closes with `jr $ra` and makes three calls, so
 * it is a function rather than a table or a bin fragment; carve declined for
 * the same reason. No child or shared header is involved.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateTintCueStep(void) {
  u32 slot_offset;
  u8 *countdown;
  u8 *work;
  u8 *entry;
  u8 *update;
  u8 *commit;
  u8 *progress;
  u16 step;

  slot_offset = 0x44u;
  countdown = PSX_REF(u8 *, SPAD_BASE + slot_offset);
  countdown[9]--;
  work = PSX_REF(u8 *, SPAD_BASE + slot_offset);
  if (work[9] == 0) {
    work[0xB]++;
    entry = PSX_REF(u8 *, SPAD_BASE + slot_offset);
    step = entry[0xB];
    if ((u8)step == 0x37) {
      *(s8 *)(entry + 0x5F) = -1;
      *(s8 *)(entry + 0x5E) = -1;
      *(s8 *)(entry + 0x5D) = -1;
      update = PSX_REF(u8 *, SPAD_BASE + slot_offset);
      update[1] = 4;
      progress = &g_ScenarioProgress;
      *progress = *progress + 1;
    } else {
      startFrontendAction(step);
      D_80143BB0 = 2;
      commit = PSX_REF(u8 *, SPAD_BASE + slot_offset);
      commit[1] = 1;
    }
  }
  renderFullscreenColorTile2();
  stateIndexedBaseService();
}
