#ifndef SLUS_004_22_SYMBOLS_FILES_H
#define SLUS_004_22_SYMBOLS_FILES_H

#include "bof3/bof3.h"

typedef enum RuntimePathKind {
  RUNTIME_PATH_EMI = 0,
  RUNTIME_PATH_STR = 1,
  RUNTIME_PATH_PSX_EXE = 2,
  RUNTIME_PATH_OTHER = 3,
} RuntimePathKind;

struct SlotTableEntry {
  EmiLoaderSlotId slot_id;
  DiscLba         disc_lba;
  const char*     relative_path;
  RuntimePathKind kind;
};

/* Authored shipped-file metadata table; no native fixed address.
 * @source authored @kind table */
extern const struct SlotTableEntry g_slot_table[];
/* @source authored @kind data */
extern const size_t                g_slot_table_count;
/* @source 0x80149800 @kind rodata */
extern const char                  logoExePathStrings[];

bool isEmiHeaderValid(const void* header, size_t size);
u32  nextEmiPayloadOffset(u32 current_offset, u32 current_size);
void buildEmiEntryLbas(u32 base_lba, const EmiTocEntry* entries,
                       size_t entry_count, u32* entry_lbas);
u32  emiSlotToLba(const u32* slot_lba_table, size_t slot_count, u32 slot_id);

#endif
