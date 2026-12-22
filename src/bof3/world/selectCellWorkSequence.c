#include "bof3/world/area01613_internal.h"
void selectActiveWorkSequence(u32 flag); /* @source 0x8014D6B8 */

/* @source 0x801F30EC
 * @behavior refreshes the scratch byte at offset `0x07` from offset `0x0B`, then
 * when that byte is `1` searches the local seed record table at `0x801F4D7C`
 * for the record whose mask matches the shared seed word at `0x80143F10`, seeds
 * offsets `0x18`/`0x40`/`0x44`/`0x48`/`0x09` and calls the shared
 * `0x8014D6B8` helper with the record byte at offset `2`; scratch bytes `2`, `3`
 * and `4` seed the same offsets and call that helper with `3`, `0` and `1`, and
 * any other byte returns without a call; every calling path sets the mode byte
 * at offset `0x01` to `2`.
 * @status partial
 * @match 64.10
 * @residual Seed-search block placement, scratch reloads and index allocation differ; current body is 296 bytes versus 312 original.
 */
void selectCellWorkSequence(void) {
  World00Area016Scratch* scratch;
  volatile World00Area016Scratch* target;
  World00Area016Scratch* reload;
  u32                     state;
  u32                     value;

  scratch = scratchpadWorkPointer;
  scratch->unk_04[3] = scratch->unk_0b;

  reload = scratchpadWorkPointer;
  value = reload->unk_0b;
  if (value == 1) {
    u32 offset;
    u32 seed;
    u32 flag;

    seed = selectionContextSeedState;
    offset = 0;
  search_seed:
    if (FIELD_REF(const u16, seedResourceTable, offset) == seed) {
      goto seed_found;
    }
    offset += 4;
    goto search_seed;
  seed_found:
    target = scratchpadWorkPointer;
    state = 2;
    target->unk_18 = seed;
    target->unk_40 = 0;
    target->unk_44 = 0x10000;
    target->unk_48 = state;
    scratchpadWorkPointer->unk_04[5] = 8;
    do {
      flag = FIELD_REF(const u8, seedResourceTable, offset + 2);
    } while (0);
    selectActiveWorkSequence(flag);
  } else {
    World00Area016Scratch* mode;
    u32                     state_byte;
    u32                     flag;

    mode = scratchpadWorkPointer;
    state_byte = mode->unk_0b;
    if (state_byte == 2) {
      flag = 3;
    } else if (state_byte == 3) {
      flag = 0;
    } else if (state_byte == 4) {
      flag = 1;
    } else {
      return;
    }

    target = scratchpadWorkPointer;
    state = 2;
    target->unk_40 = 0;
    target->unk_44 = 0x10000;
    target->unk_48 = state;
    scratchpadWorkPointer->unk_04[5] = 8;
    selectActiveWorkSequence(flag);
  }

  scratchpadWorkPointer->mode = state;
}
