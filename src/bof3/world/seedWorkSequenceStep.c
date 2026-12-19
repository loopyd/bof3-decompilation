#include "bof3/world/area01613_internal.h"

/* @source 0x801F42F8
 * @behavior Calls the shared `applyMainLookupRecord` helper with `0x46`, clears the
 * scratch bytes at `0x48` and `0x24` and writes `5` to offset `0x29`; copies the
 * signed pair selected by the scratch step index at offset `0x08` from the local
 * table `0x801F51B8` into the scratch words at `0x0C` and `0x10` and reloads the
 * scratch words at `0x34`/`0x38` from `0x80145EC4`/`0x80145EC8`; while the
 * scratch byte at `0x06` is set it subtracts the top-three-bit signed field of
 * that pair from the scratch halves at `0x36`/`0x3A` and nudges one half by `2`
 * when the copied word at `0x0C` is clear. It then subtracts the top-seven-bit
 * signed field of the same pair from those halves, clears the scratch byte at
 * `0x0B`, increments the mode byte at `0x01`, calls the shared `selectActiveWorkSequence`
 * helper with the first byte of the local pair at `0x801F51C8` selected by the
 * step index, stores that pair's second byte to scratch offset `0x2A` and
 * finally calls the shared `func_8014D290` helper.
 * @status partial
 * @match 65.73
 * @residual 94/143 instructions; 560 original bytes versus 572 current.
 * The context loads move ahead of scratch stores, the branch keeps an extra
 * byte mask, and store scheduling differs. The volatile pointer-cell reads
 * preserve the original repeated work-pointer loads.
 */
void seedWorkSequenceStep(void) {
  s16 stepped;

  applyMainLookupRecord(0x46);

  scratchpadWorkPointer->unk_48 = 0;
  FIELD_REF(u8, scratchpadWorkPointer, 0x24u) = 0;
  FIELD_REF(u8, scratchpadWorkPointer, 0x29u) = 5;

  scratchpadWorkPointer->unk_0c = (s16)partyOffsetPairTable[scratchpadWorkPointer->unk_04[4]][0];
  scratchpadWorkPointer->unk_10 = (s16)partyOffsetPairTable[scratchpadWorkPointer->unk_04[4]][1];
  scratchpadWorkPointer->unk_34 = sharedPositionXState;
  scratchpadWorkPointer->unk_38 = sharedPositionYState;

  if (scratchpadWorkPointer->unk_04[2] != 0) {
    FIELD_REF(u16, scratchpadWorkPointer, 0x36u) -=
        (s16)partyOffsetPairTable[scratchpadWorkPointer->unk_04[4]][0] >> 13;
    stepped = FIELD_REF(u16, scratchpadWorkPointer, 0x3au) -
              ((s16)partyOffsetPairTable[scratchpadWorkPointer->unk_04[4]][1] >> 13);
    FIELD_REF(u16, scratchpadWorkPointer, 0x3au) = stepped;

    if (scratchpadWorkPointer->unk_04[2] == 1) {
      if (scratchpadWorkPointer->unk_0c == 0) {
        FIELD_REF(u16, scratchpadWorkPointer, 0x36u) += 2;
      } else {
        FIELD_REF(u16, scratchpadWorkPointer, 0x3au) = stepped + 2;
      }
    } else {
      if (scratchpadWorkPointer->unk_0c == 0) {
        FIELD_REF(u16, scratchpadWorkPointer, 0x36u) -= 2;
      } else {
        FIELD_REF(u16, scratchpadWorkPointer, 0x3au) = stepped - 2;
      }
    }
  }

  FIELD_REF(u16, scratchpadWorkPointer, 0x36u) -= (s16)partyOffsetPairTable[scratchpadWorkPointer->unk_04[4]][0] >> 9;
  FIELD_REF(u16, scratchpadWorkPointer, 0x3au) -= (s16)partyOffsetPairTable[scratchpadWorkPointer->unk_04[4]][1] >> 9;
  scratchpadWorkPointer->unk_0b = 0;
  scratchpadWorkPointer->mode = scratchpadWorkPointer->mode + 1;
  selectActiveWorkSequence(workSequencePairTable[scratchpadWorkPointer->unk_04[4]][0]);
  FIELD_REF(u8, scratchpadWorkPointer, 0x2au) = workSequencePairTable[scratchpadWorkPointer->unk_04[4]][1];
  func_8014D290();
}
