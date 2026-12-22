#include "bof3/ui/game00_internal.h"

#define ENTITY_MAX       30
#define ENTITY_SLOT_SIZE 0x98

extern u8   orderTableIndexState;
extern void func_8014D290(struct GameWorkArea* arg0);
extern void updateMeterRecord(struct GameWorkArea* arg0); /* @source 0x8015A944 */

/* @behavior Walks 30 game-work records of size 0x98 and publishes each record through
 * the scratch work pointer. For records with flag byte 0 bit 0 set and byte
 * 6 other than 9, sets byte 0x29 to 4 when byte 0x24 bit 0x10 is set,
 * otherwise to orderTableIndexState. Records with byte 6 equal to 9 skip dispatch when
 * orderTableIndexState is 4. Other active records call updateMeterRecord when the
 * published record byte 6 is 10, otherwise func_8014D290.
 * @source 0x801A0514
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateActiveGameRecords(void) {
  s32                  var_s0_15;
  s32                  var_v1_19;
  struct GameWorkArea* temp_a0_28;
  u32                  var_v0_69;

  var_s0_15 = 0;

  do {
    var_v1_19 = var_s0_15 & 0xFF;

    temp_a0_28 = (struct GameWorkArea*)((u8*)workRecordTable +
                                        (var_v1_19 * ENTITY_SLOT_SIZE));

    SCRATCH_WORK = temp_a0_28;

    if (temp_a0_28->flags_00 & 1) {
      if (temp_a0_28->unk_06 != 9) {
        if (temp_a0_28->pad_1C[8] & 0x10) {
          temp_a0_28->unk_29 = 4;
        } else {
          temp_a0_28->unk_29 = orderTableIndexState;
        }

        goto block_7;
      }

      if (orderTableIndexState != 4) {
      block_7: {
        struct GameWorkArea* scratch;
        s32                  kind;
        scratch = SCRATCH_WORK;
        kind = scratch->unk_06;
        if (kind == 10) {
          var_s0_15 += 1;
          updateMeterRecord(temp_a0_28);
          var_v0_69 = var_s0_15 & 0xFF;
        } else {
          func_8014D290(temp_a0_28);
          goto block_10;
        }
      }
      } else {
        goto block_10;
      }
    } else {
    block_10:
      var_s0_15 += 1;
      var_v0_69 = var_s0_15 & 0xFF;
    }
  } while (var_v0_69 < ENTITY_MAX);
}
