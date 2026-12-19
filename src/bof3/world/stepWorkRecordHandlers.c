#include "bof3/bof3.h"

/* @source 0x1F800044 @kind data */
extern u8* D_1F800044;

/* @source 0x801F3D80 @kind table */
extern u8 pointRowsTable[];

/* @source 0x801F3E60 @kind table */
extern u16 D_801F3E60[];

/* @source 0x801F4960 @kind unknown */
extern u8 D_801F4960;

/* Local work-record base of the 0x140-byte-stride table at 0x80145E90. */
/* @source 0x80145E90 @kind table */
extern u8 partyWorkRecordTable[];

/* @source 0x801AFE18 @kind function */
extern void func_801AFE18(void* arg0);

/* @source 0x801AFF04 @kind function */
extern void func_801AFF04(const void* arg0, void* arg1);

/* @source 0x8015DF18 @kind function */
extern void queueFrontendCue(u16 cue_id);

/* @source 0x8014D6B8 @kind function */
extern void selectActiveWorkSequence(u32 resource);

/* @source 0x801F3124 @kind function */
extern void renderWorkRecordFan(u8* record);

/* @source 0x801F34FC
 * @behavior Per-frame sweep of this overlay's six 0x1C-byte-stride work
 *           records at 0x800E4800. It first opens the shared projection scratch
 *           at sp+0x10 through func_801AFE18, projects all fourteen rows of the
 *           point table at 0x801F3D80 through func_801AFF04 into the fourteen
 *           word screen cells 0x800E48A8 using a u16 counter, then opens the
 *           second scratch at sp+0x30 through func_801AFE18. It walks the six
 *           records with a u16 counter, holding the record base and the pointer
 *           to its byte 0x18. An active record (byte 0x18 nonzero) sets the
 *           return value to 1 and dispatches on state byte 0x17: state 0 either
 *           counts byte 0x19 down or, at zero, hands the next cue of the u16
 *           table at 0x801F3E60 indexed by byte D_801F4960 to queueFrontendCue,
 *           advances D_801F4960 modulo 3, sets byte 0x19 to 0xF and advances
 *           state to 1; state 1 lowers record bytes 0x16 and 0x14 by 0x10,
 *           swaps the scratchpad pointer cell to the local work table
 *           0x80145E90 around selectActiveWorkSequence(record[0x1A]) when byte 0x19 is
 *           0xA, counts byte 0x19 down and at zero sets it to 0xF and advances
 *           state to 2, then calls renderWorkRecordFan; state 2 lowers byte
 *           0x15 by 0x10 and counts byte 0x19 down while state 3 lowers byte
 *           0x15 by 8, each clearing the active byte 0x18 when byte 0x19 reaches
 *           zero before calling renderWorkRecordFan. Inactive records and
 *           unhandled state values only advance the walk. It takes no
 *           arguments, returns the active-record flag in $v0 and reserves
 *           0x70 bytes of frame with $ra at 0x68, $s5 at 0x64, $s4 at 0x60,
 *           $s3 at 0x5C, $s2 at 0x58, $s1 at 0x54 and $s0 at 0x50. The span
 *           0x801F34FC-0x801F376B is one complete function with its own
 *           prologue and one jr $ra epilogue, so it is neither data nor a
 *           fragment; an exact and a masked-jal scan of the extracted payloads
 *           under out/binaries found no twin, so the clone lever was declined.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 stepWorkRecordHandlers(void) {
  u8 scratch[0x20];
  u8 scratch2[0x20];
  u16 i;
  u8* record;
  u8* saved;
  u8 active;

  active = 0;
  func_801AFE18(scratch);

  i = 0u;
  do {
    func_801AFF04(pointRowsTable + i * 0x10,
                  PSX_PTR(u8, 0x800E48A8u) + i * 4);
    i += 1u;
  } while (i < 0xEu);

  func_801AFE18(scratch2);

  record = PSX_PTR(u8, 0x800E4800u);
  i = 0u;
  do {
    if (record[0x18] != 0) {
      active = 1;
      switch (record[0x17]) {
      case 0:
        if (record[0x19] == 0) {
          queueFrontendCue(D_801F3E60[D_801F4960]);
          D_801F4960 = D_801F4960 + 1;
          if (D_801F4960 >= 3u) {
            D_801F4960 = 0;
          }
          record[0x19] = 0xF;
          record[0x17] = record[0x17] + 1;
        } else {
          record[0x19] = record[0x19] - 1;
        }
        break;
      case 1:
        record[0x14] = record[0x14] - 0x10;
        record[0x16] = record[0x16] - 0x10;
        if (record[0x19] == 0xA) {
          saved = D_1F800044;
          D_1F800044 = partyWorkRecordTable;
          selectActiveWorkSequence(record[0x1A]);
          D_1F800044 = saved;
        }
        record[0x19] = record[0x19] - 1;
        if (record[0x19] == 0) {
          record[0x17] = record[0x17] + 1;
          record[0x19] = 0xF;
        }
        renderWorkRecordFan(record);
        break;
      case 2:
        record[0x15] = record[0x15] - 0x10;
        if ((record[0x19] = record[0x19] - 1) == 0) {
          record[0x18] = 0;
        }
        renderWorkRecordFan(record);
        break;
      case 3:
        record[0x15] = record[0x15] - 8;
        if ((record[0x19] = record[0x19] - 1) == 0) {
          record[0x18] = 0;
        }
        renderWorkRecordFan(record);
        break;
      }
    }
    record += 0x1C;
    i += 1u;
  } while (i < 6u);
  return active;
}
