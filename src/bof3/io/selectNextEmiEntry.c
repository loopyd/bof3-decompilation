#include "bof3/core/slus_internal.h"

typedef struct EmiAudioEntry {
  u32 word;
  u8  unknown_04[8];
  u16 index;
  u16 state;
  u8  unknown_10[4];
} EmiAudioEntry;

extern u32           D_80146458;
extern u32           D_8014646C;
extern u8            D_80146481;
extern u8            D_80146482;
extern u8            D_80146483;
extern u8            D_80146484;
extern EmiAudioEntry D_80146780[];
extern s8            D_80148FC0[];

/* @behavior selects the next EMI entry, transfers its dispatch metadata into
 * loader state, releases any prior owner, and advances the loader step.
 * @source 0x80162790
 * @status exact
 * @match 100.00
 * @residual none
 */
void selectNextEmiEntry(void) {
  u8   unused_stack[48];
  u32* table_word;
  u16  entry_index;

  if (D_8014646C == 0) {
    u32 current_word;
    u8  prev_slot;

    prev_slot = D_80146481;
    table_word = &D_80146458;
    current_word = *table_word;
    D_80146484 = prev_slot;

    entry_index = *(u16*)((u8*)&D_80146780 + 12 + current_word * sizeof(EmiAudioEntry));
    D_80146483 = entry_index;

    *table_word = *(u32*)((u8*)&D_80146780 + (u8)entry_index * sizeof(EmiAudioEntry));
    *(u16*)((u8*)&D_80146780 + 14 + (u8)entry_index * sizeof(EmiAudioEntry)) = 0;

    if (D_80148FC0[D_80146483] != -1) {
      SsUtAllKeyOff(0);
      func_8016AD2C(D_80148FC0[D_80146482]);
      D_80148FC0[D_80146483] = -1;
    }
  }

  copyEmiTransferChunk();
  {
    u32* loader_step;
    loader_step = &D_8014646C;
    *loader_step = *loader_step + 1;
  }
  (void)unused_stack;
}
