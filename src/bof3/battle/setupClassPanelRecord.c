#include "bof3/battle/battle15_internal.h"

/**
 * @source 0x800AC218
 * @behavior Initializes the 0x118-byte battle local panel record selected by
 *   `index` (0x801EB6A4 + index*0x118) from the 0x88-byte class template
 *   selected by `class_id` (0x800E4048 + class_id*0x88). It copies the
 *   template's leading bytes and bytes 0x18..0x1F, re-maps the remaining
 *   template fields into the record layout, republishes the record bytes
 *   0x4C..0x6B at 0x2C, stores the class id at 0x6C, and clears the record's
 *   trailing state (0x89, 0x8C..0x8F, 0x90..0x93, 0x94..0x9B, 0x9E..0xA1).
 *   Template reads use the fixed template addresses; every record field is
 *   addressed through its own symbol (see battle15_internal.h) because the
 *   original encodes those accesses as `lui %hi(SYM); addu at,at,record byte
 *   offset; op %lo(SYM)(at)`.
 * @status partial
 * @match 99.05
 * @residual 313/316 instructions, 1264/1260 bytes (+4). At +0x224 the
 *   original derives the reserve band with addiu a2,a1,-152 from the live
 *   drop-item base. The separate reserve symbol takes two instructions and
 *   shifts the final loop branch target by four bytes. The 0x801EB730 clear is byte-addressed
 *   (`(u8 *)enemyGuardFlagsTable + index * 0x118u`): enemyGuardFlagsTable is declared as a
 *   0x118-byte record array, so the earlier spelling scaled by 0x118 twice and
 *   stored at 0x801EB730 + 0x118*0x118*index instead of the original's
 *   0x801EB730 + 0x118*index, which is record +0x8C of the same band.
 *   The two four-byte copies at record +0x24 read template +0x2C and +0x30.
 *   Callers: two direct in-target `jal setupClassPanelRecord` sites, func_800ABCE0 at
 *   0x800ABEF0 and func_800AC01C at 0x800AC1AC. Both mask both arguments to
 *   0xFF (0x800ABEBC `andi s2,0xFF` with 0x800ABEC0 `andi a1,s0,0xFF`;
 *   0x800AC0B4 `andi s2,0xFF` with 0x800AC180 `andi s1,s4,0xFF`) and pass the
 *   record index in a0 and the class byte in a1. Both scale the record index by
 *   0x118 themselves and materialise the enemyReserveRecordsTable band base with the same
 *   `lui %hi` + `addiu %lo` + `addu` sequence, which is the pair the residual
 *   above measures: func_800AC01C at 0x800AC068 and again at 0x800AC0CC, and
 *   func_800ABCE0 at 0x800ABD0C on the same base (the record region this
 *   function clears at +0x104 and +0x108), where it sets byte +0. That pair is
 *   ordinary codegen at both sites, not a representation error. func_800ABCE0
 *   also scales the class by 0x88 and reads `lhu %lo(D_800E405E)(at)`, which is
 *   template +0x16, storing it to D_801EB6BA, the record halfword +0x16 this
 *   function leaves untouched; that store names its base with `lui` alone and
 *   folds `%lo` into the displacement, so it is not part of the pair.
 *   Both sites then call publishClassRulePair with the same a0 and a1. This
 *   corroborates the two-u8 ABI and the 0x88/0x118 bands.
 *   No aids: no register pins, clobbers, barriers or empty asm.
 */
void setupClassPanelRecord(u8 index, u8 class_id) {
  u8 i;
  u8 *rec;
  u8 *block;
  u8 *tmpl;
  u8 *flags;
  u8 *pad;
  u16 pair;

  i = 0;
  rec = enemyRecordNameTable + (u32)index * 0x118u;
  tmpl = PSX_PTR(u8, 0x800E4048u) + (u32)class_id * 0x88u;
  for (; i < 8u; i++) {
    rec[i] = tmpl[i];
  }

  ((u8 *)localPanelRecordTable)[(u32)index * 0x118u] =
      PSX_REF(u8, 0x800E4050u + (u32)class_id * 0x88u);
  localPanelSubtypeTable[(u32)index * 0x118u] =
      PSX_REF(u8, 0x800E4051u + (u32)class_id * 0x88u);
  localPanelModeTable[(u32)index * 0x118u] =
      PSX_REF(u8, 0x800E4052u + (u32)class_id * 0x88u);
  *(u16 *)(localPanelParamTable + (u32)index * 0x118u) =
      PSX_REF(u16, 0x800E4056u + (u32)class_id * 0x88u);
  *(u16 *)(enemyDisplayedStatTable + (u32)index * 0x118u) =
      PSX_REF(u16, 0x800E4058u + (u32)class_id * 0x88u);
  *(u16 *)(enemyDisplayedExpTable + (u32)index * 0x118u) =
      PSX_REF(u16, 0x800E405Au + (u32)class_id * 0x88u);
  *(u16 *)(enemyTemplateValueTable + (u32)index * 0x118u) =
      PSX_REF(u16, 0x800E405Cu + (u32)class_id * 0x88u);

  i = 0;
  block = enemyTemplateBlockTable + (u32)index * 0x118u;
  tmpl = PSX_PTR(u8, 0x800E4048u) + (u32)class_id * 0x88u;
  for (; i < 8u; i++) {
    block[i] = (tmpl + i)[0x18];
  }

  *(u16 *)(enemyStatusFlagTable + (u32)index * 0x118u) =
      PSX_REF(u8, 0x800E40C9u + (u32)class_id * 0x88u);
  __builtin_memcpy(enemyDropItemTable + (u32)index * 0x118u,
                   PSX_PTR(u8, 0x800E4074u + (u32)class_id * 0x88u), 4);
  __builtin_memcpy(enemyDropItemTable + (u32)index * 0x118u + 4,
                   PSX_PTR(u8, 0x800E4078u + (u32)class_id * 0x88u), 4);

  flags = (u8 *)enemyReserveRecordsTable + (u32)index * 0x118u;
  pair = PSX_REF(u16, 0x800E4068u + (u32)class_id * 0x88u);
  *(u16 *)(flags + 0xC0) = pair;
  *(u16 *)(enemyHpTable + (u32)index * 0x118u) = pair;
  pair = PSX_REF(u16, 0x800E406Au + (u32)class_id * 0x88u);
  *(u16 *)(flags + 0xC2) = pair;
  *(u16 *)(enemyAuxResourceTable + (u32)index * 0x118u) = pair;
  *(u16 *)(enemyTemplateStatTable + (u32)index * 0x118u) =
      PSX_REF(u16, 0x800E406Cu + (u32)class_id * 0x88u);
  *(u16 *)(enemyTemplateModifierTable + (u32)index * 0x118u) =
      PSX_REF(u16, 0x800E406Eu + (u32)class_id * 0x88u);
  *(u16 *)(enemyTemplateScaleTable + (u32)index * 0x118u) =
      PSX_REF(u16, 0x800E4070u + (u32)class_id * 0x88u);
  *(u16 *)(enemyTemplateOffsetTable + (u32)index * 0x118u) =
      PSX_REF(u16, 0x800E4072u + (u32)class_id * 0x88u);

  enemyTemplateFlagTable[(u32)index * 0x118u] =
      PSX_REF(u8, 0x800E40C0u + (u32)class_id * 0x88u);
  enemyTemplateTypeTable[(u32)index * 0x118u] =
      PSX_REF(u8, 0x800E40C1u + (u32)class_id * 0x88u);
  enemyTemplateModeTable[(u32)index * 0x118u] =
      PSX_REF(u8, 0x800E40C2u + (u32)class_id * 0x88u);
  enemyTemplateGradeTable[(u32)index * 0x118u] =
      PSX_REF(u8, 0x800E40C3u + (u32)class_id * 0x88u);
  enemyTemplateRankTable[(u32)index * 0x118u] =
      PSX_REF(u8, 0x800E40C4u + (u32)class_id * 0x88u);
  enemyTemplateTierTable[(u32)index * 0x118u] =
      PSX_REF(u8, 0x800E40C5u + (u32)class_id * 0x88u);
  enemyTemplateStageTable[(u32)index * 0x118u] =
      PSX_REF(u8, 0x800E40C6u + (u32)class_id * 0x88u);
  enemyTemplateChainTable[(u32)index * 0x118u] =
      PSX_REF(u8, 0x800E40C7u + (u32)class_id * 0x88u);
  enemyTemplateTailTable[(u32)index * 0x118u] =
      PSX_REF(u8, 0x800E40C8u + (u32)class_id * 0x88u);

  __builtin_memcpy(enemyDropItemTable + (u32)index * 0x118u + 8,
                   enemyDropItemTable + (u32)index * 0x118u + 0x28, 32);

  panelClassCodeTable[(u32)index * 0x118u] =
      PSX_REF(u8, 0x800E40CCu + (u32)class_id * 0x88u);
  panelClassTraitTable[(u32)index * 0x118u] =
      PSX_REF(u8, 0x800E40CDu + (u32)class_id * 0x88u);
  enemyClassIdTable[(u32)index * 0x118u] = class_id;
  enemyReserveFlagState[(u32)index * 0x118u] = 0;
  *(u32 *)(flags + 0x104) = 0;
  *(u32 *)((u8 *)enemyGuardFlagsTable + (u32)index * 0x118u) = 0;
  enemyMarkCountTable[(u32)index * 0x118u] = 0;
  enemyInputCountTable[(u32)index * 0x118u] = 0;
  selectionPassCountTable[(u32)index * 0x118u] = 0;
  damageMultiplierCountTable[(u32)index * 0x118u] = 0;

  i = 0;
  pad = (u8 *)enemyReserveRecordsTable + (u32)index * 0x118u + 0x108;
  for (; i < 8u; i++) {
    pad[i] = 0;
  }
}
