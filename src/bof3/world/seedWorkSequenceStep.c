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
 * @status exact
 * @match 100.00
 * @residual none
 */
void seedWorkSequenceStep(void) {
  s16 stepped;
  volatile World00Area016Scratch* work;
  volatile u8* mode;
  s32 tailYByteOffset;
  s32 nextY;
  s32 yByteOffset;
  s16 yOffset;
  u8 direction;
  u32 xStep;
  u32 yStep;

  applyMainLookupRecord(0x46);

  scratchpadWorkPointer->unk_48 = 0;
  FIELD_REF(u8, scratchpadWorkPointer, 0x24u) = 0;
  FIELD_REF(u8, scratchpadWorkPointer, 0x29u) = 5;

  FIELD_REF(volatile u32, scratchpadWorkPointer, 0x0cu) =
      (s16)partyOffsetPairTable[scratchpadWorkPointer->unk_04[4]][0];
  yOffset = FIELD_REF(s16, partyOffsetPairTable[FIELD_REF(u8, scratchpadWorkPointer, 8u)], 2u);
  direction = scratchpadWorkPointer->unk_04[2];
  FIELD_REF(volatile u32, scratchpadWorkPointer, 0x10u) = yOffset;
  FIELD_REF(volatile u32, scratchpadWorkPointer, 0x34u) = sharedPositionXState;
  FIELD_REF(u32, scratchpadWorkPointer, 0x38u) = sharedPositionYState;

  if (direction != 0) {
    xStep = scratchpadWorkPointer->unk_04[4];
    yStep = scratchpadWorkPointer->unk_04[4];
    yByteOffset = yStep * 4;
    FIELD_REF(u16, scratchpadWorkPointer, 0x36u) -=
        (s16)partyOffsetPairTable[xStep][0] >> 13;
    stepped = FIELD_REF(u16, scratchpadWorkPointer, 0x3au) -
              (FIELD_REF(s16, partyOffsetPairTable, yByteOffset + 2) >> 13);
    FIELD_REF(u16, scratchpadWorkPointer, 0x3au) = stepped;

    if (FIELD_REF(u8, scratchpadWorkPointer, 6u) == 1) {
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

  xStep = scratchpadWorkPointer->unk_04[4];
  tailYByteOffset = scratchpadWorkPointer->unk_04[4] * 4;
  FIELD_REF(u16, scratchpadWorkPointer, 0x36u) -= (s16)partyOffsetPairTable[xStep][0] >> 9;
  work = scratchpadWorkPointer;
  nextY = FIELD_REF(u16, work, 0x3au) -
          (FIELD_REF(s16, partyOffsetPairTable, tailYByteOffset + 2) >> 9);
  work->unk_0b = 0;
  mode = &scratchpadWorkPointer->mode;
  FIELD_REF(u16, work, 0x3au) = nextY;
  *mode = *mode + 1;
  selectActiveWorkSequence(workSequencePairTable[scratchpadWorkPointer->unk_04[4]][0]);
  FIELD_REF(u8, scratchpadWorkPointer, 0x2au) = workSequencePairTable[scratchpadWorkPointer->unk_04[4]][1];
  func_8014D290();
}
