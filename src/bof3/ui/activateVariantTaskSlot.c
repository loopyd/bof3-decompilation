#include "bof3/ui/commu00_internal.h"

/* @source 0x801F08D8
 * @behavior Configures the indexed commu00 task slot as a variant-6 task and
 *           dispatches it: publishes the slot as the scratchpad task cursor,
 *           records the source index, derives the stride-8 active-record index
 *           from the source-indexed record byte, clears the slot lead bytes,
 *           seeds the slot coordinate pair and resource id from the
 *           variant-rotation record selected by the record index and the
 *           rotation byte, seeds the slot table entry selected by the source
 *           index, selects the slot label through sampleMapHeight, runs the
 *           record-kind handler selected by the stride-8 kind byte, and
 *           advances that record's rotation byte.
 * @status exact
 * @match 100.00
 * @residual none
 * Two clean-C shapes carry the match. Each variant-record coordinate value is
 * held in the `s16` local `coord` between its clear and its store, which keeps
 * the original store order and its filled load-delay slots; a direct
 * `field_34 = 0; field_36 = variantRecords[v_idx];` pair measured 169/199 at 800
 * bytes because the two clears hoisted above the value stores. The index sums
 * read the rotation byte first (`variantRotation[record_index] * 3 +
 * record_index * 9`) so the emitted `addu` keeps the original operand order;
 * the mirrored spelling measured 172/199. The 14-entry record-kind jump table
 * is linked by the reviewed `.rodata` placement at 0x801EEC0C declared in
 * target.toml, which is where this overlay keeps it.
 */
void activateVariantTaskSlot(u8 source_index, u8 task_index) {
  u8 record_index;
  u8 record_kind;
  s32 v_idx;
  s16 coord;

  record_index = (u8)(fairyRecordKindTable[(source_index & 0xFF) * 8] - 1);

  commu00ScratchTask = &workRecordTable[task_index];
  commu00ScratchTask->source_index = source_index;
  commu00ScratchTask->mode = 6;

  workRecordTable[task_index].unk_49[0x2F] = 0;
  commu00ScratchTask->state = 0;

  v_idx = variantRotation[record_index] * 3 + record_index * 9;
  coord = variantRecords[v_idx];
  commu00ScratchTask->field_34 = 0;
  commu00ScratchTask->field_36 = coord;
  v_idx = variantRotation[record_index] * 3 + record_index * 9;
  coord = variantRecords[v_idx + 1];
  commu00ScratchTask->field_38 = 0;
  commu00ScratchTask->field_3a = coord;
  /* Both coordinate words are read back as one 32-bit pair, matching the
   * original's packed coordinate read: the low halfword is cleared and the
   * high halfword carries the variant byte. */
  commu00ScratchTask->field_3e =
      sampleMapHeight(*(s32 *)&commu00ScratchTask->field_34,
                    *(s32 *)&commu00ScratchTask->field_38);
  v_idx = variantRotation[record_index] * 3 + record_index * 9;
  commu00ScratchTask->resource_id = variantRecords[v_idx + 2];
  commu00ScratchTask->reset_flag = 0;

  applyMainLookupRecord(mainLookupRecordIds[commu00ScratchTask->source_index % 6]);
  selectRouteResource(commu00ScratchTask->resource_id);

  record_kind = localSlotKindTable[record_index * 8];

  switch (record_kind) {
  case 0:
    activateTaskRandomLabel(task_index);
    break;
  case 4:
    activateTaskKindLabel(task_index, record_index);
    break;
  case 5:
    activateTaskStatusC008(task_index, record_index);
    break;
  case 6:
    activateTaskStatusCA(task_index, record_index);
    break;
  case 7:
    activateTaskStatusC003(task_index);
    break;
  case 8:
    activateTaskBandLabel(source_index, task_index, record_index);
    break;
  case 9:
    activateTaskStatusC004(source_index, task_index, record_index);
    break;
  case 10:
    activateTaskStatusCB(task_index, record_index);
    break;
  case 11:
    activateTaskStatusC009(task_index, record_index);
    break;
  case 12:
    setVariantTaskStatus(task_index, record_index);
    break;
  case 13:
    activateTaskStatus(task_index);
    break;
  }

  variantRotation[record_index] += 1;
}
