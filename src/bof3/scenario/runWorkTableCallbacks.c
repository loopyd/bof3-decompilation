#include "bof3/bof3.h"
#include "gpu/prim.h"

typedef void (*ScenarioScena0700WorkRecordHandler)(u8* record);

extern ScenarioScena0700WorkRecordHandler D_801FDDF0[];

void func_801AFE18(void* arg0);
void renderDiscAroundPoint(u8* record);

/* @source 0x801F85D8
 * @behavior Per-frame pass over the eight 0x1C-byte-stride work records of the
 * table at 0x800E4800: it first arms the sprite draw mode - GetTPage(0, 1,
 * 0x3C0, 0) yields the texture page, that page goes to SetDrawMode with the
 * primitive published at g_PrimCursor, and GpuAppendPrim queues the
 * 0x0C-byte DR_MODE packet - then fills the 0x20-byte projection scratch
 * through func_801AFE18. It sweeps the table with an unsigned byte counter and,
 * for each record whose lead byte reads non-zero, invokes that record's
 * work-state handler from the overlay-local pointer table at 0x801FDDF0
 * indexed by the record's state byte at offset 1, passing the record in $a0,
 * and then emits the record through renderDiscAroundPoint with the same record.
 * It returns 1 once any record was handled and 0 when the whole table is
 * unclaimed; it writes no memory of its own, and its 0x50-byte frame holds the
 * 0x20-byte projection scratch, the outgoing fifth argument slot of SetDrawMode
 * and the saved $ra plus $s0-$s3.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 runWorkTableCallbacks(void) {
  u8 scratch[0x20];
  u8* record;
  u8 index;
  u16 tpage;
  s32 active;

  active = 0;
  tpage = GetTPage(0, 1, 0x3C0, 0);
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, tpage, 0);
  record = PSX_PTR(u8, 0x800E4800u);
  index = 0u;
  GpuAppendPrim(1, 0xC);
  func_801AFE18(scratch);
  do {
    if (*record != 0) {
      D_801FDDF0[record[1]](record);
      active = 1;
      renderDiscAroundPoint(record);
    }
    index += 1u;
    record += 0x1Cu;
  } while (index < 0x8u);

  return active;
}
