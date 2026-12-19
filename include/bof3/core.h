#ifndef BOF3_CORE_H
#define BOF3_CORE_H

#include "base/types.h"
#include "loader/emi.h"

/* ---- callback scheduler ---- */
void func_8014B73C(void);
void installCallbackSlot(s32 slot_index, void (*callback)(void));
void func_8014B87C(u16 countdown);
void func_8014B8B0(void);

/* ---- disc / slot table ---- */
const SlotTableEntry* slot_table_find(EmiLoaderSlotId slot_id);
const SlotTableEntry* slot_table_logo_str(void);

/* ---- EMI archive ---- */
void func_80161FDC(u32 slot_id);
s32  func_80162D00(void);


/* ---- game front ---- */
void setFrontLocalMode(u16 local_mode);
void func_80158DB8(u8 menu_id, u8 mode);
void resetLayoutBank(u32 layout_bank);
void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape);
void triggerFrontendSelectionCue(u8 selection_id, s32 cue_level, s32 cue_shape);

#endif
