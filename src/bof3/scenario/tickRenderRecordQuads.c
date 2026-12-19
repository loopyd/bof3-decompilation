#include "bof3/bof3.h"
#include "gpu/prim.h"

typedef struct {
  s32 x;
  s32 y;
  s32 z;
  s32 pad;
} ScenarioScena0800Point4;

void func_801AFE18(void* arg0);
void emitCenteredPointSize(void* arg0);

/* @source 0x801F7E14
 * @behavior Per-frame pass over the 0x40 records of the 0x28-byte-stride
 * record table at 0x800E4800, and the table-refresh helper the overlay's
 * flag reset and countdown tick call. It arms the sprite draw mode first -
 * GetTPage(0, 1, 0x2C0, 0x100) yields the texture page, SetDrawMode takes it
 * at g_PrimCursor with dfe and dtd both zero, and appendRenderPrim queues the
 * 0x0C-byte DR_MODE packet - then fills the 0x20-byte projection scratch
 * through func_801AFE18. It sweeps the 0x40 entries with an unsigned byte
 * counter and works only on entries whose claim byte at offset 0 reads
 * non-zero: the state byte at offset 2 selects one of four transitions that
 * arm or reload the countdown byte at offset 1 (8, 0x10 or 8 on the listed
 * state), step the phase byte at offset 3 by 8 or back by 8, clear the word at
 * offset 0x24 and advance the state byte, while the countdown byte at offset 1
 * is decremented once per pass after the switch. Each worked entry then copies
 * its 16-byte point at offsets 0x04..0x13 to a local scratch, shifts that
 * copy's third word left by 8, emits the entry's quad through
 * emitCenteredPointSize with the entry base, adds the velocity words at
 * offsets 0x14/0x18/0x1C into the point words at 0x04/0x08/0x0C, and advances
 * the last two words at 0x1C and 0x24 by 0x200 each. The result starts at 1
 * and is cleared to 0 by the first claimed entry the pass works on. Takes no
 * arguments, returns that flag in the low halfword of the result word, and its
 * 0x60-byte frame keeps $ra and $s0-$s4 across the calls plus the 0x20-byte
 * projection scratch and the 16-byte point scratch.
 *
 * Name evidence: stateFlagsNonzeroRefresh, the exact caller at 0x801F7048,
 * records this helper as the table-refresh pass over the 0x40 entries of the
 * 0x28-byte-stride table at 0x800E4800 that leaves a flag word in its return
 * register, set to 1 at entry and cleared when an entry is worked on, and
 * tickCountdownBit at 0x801F6FC4 calls it each tick and discards the result.
 * emitCenteredPointSize, its only callee inside this payload, records itself
 * as the quad emitter whose only caller is this address, which walks that same
 * table. The statement order, offset spelling and the two-base induction form
 * follow the original's own bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
u32 tickRenderRecordQuads(void) {
  ScenarioScena0800Point4 point;
  u8 scratch[0x20];
  u16 tpage;
  u8* record;
  u8 index;
  u32 idle;

  tpage = GetTPage(0, 1, 0x2C0, 0x100);
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, tpage, 0);
  idle = 1;
  record = PSX_PTR(u8, 0x800E4800u);
  index = 0;
  appendRenderPrim(1, 0xC);
  func_801AFE18(scratch);
  do {
    if (record[0] != 0) {
      idle = 0;
      switch (record[2]) {
      case 0:
        record[1] = 8;
        record[3] = 0;
        *(s32*)(record + 0x24) = 0;
        record[2] = record[2] + 1;
        break;
      case 1:
        record[3] = record[3] + 8;
        if (record[1] == 0) {
          record[1] = 0x10;
          record[2] = record[2] + 1;
        }
        break;
      case 2:
        if (record[1] == 0) {
          record[1] = 8;
          record[2] = record[2] + 1;
        }
        break;
      case 3:
        record[3] = record[3] - 8;
        if (record[1] == 0) {
          record[0] = 0;
        }
        break;
      }
      point = *(ScenarioScena0800Point4*)(record + 4);
      point.z = point.z << 8;
      emitCenteredPointSize(record);
      *(s32*)(record + 4) += *(s32*)(record + 0x14);
      *(s32*)(record + 8) += *(s32*)(record + 0x18);
      *(s32*)(record + 0xC) += *(s32*)(record + 0x1C);
      *(s32*)(record + 0x1C) += 0x200;
      *(s32*)(record + 0x24) += 0x200;
      record[1]--;

    }
    record += 0x28;
    index += 1;
  } while (index < 0x40);
  return idle;
}
