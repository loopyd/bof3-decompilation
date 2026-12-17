#include "bof3/core/slus_internal.h"

/* Partial view of the front-end work object published through scratchpad
 * pointer cell 0x1F800044. The sequence helper walks an encoded record
 * stream through it: the tick byte counts down the live record, the cursor
 * byte offset addresses the stream and the count byte bounds the walk. The
 * roles of the individual fields are not established beyond this helper. */
typedef struct FrontWorkRecord {
  u8   pad_00[0x49];
  u8   unk_49;       /* 0x49 - compared against cursor/2 at the wrap test */
  u8   unk_4A;       /* 0x4A - live record tick countdown */
  u8   pad_4B[0x05];
  u8*  unk_50;       /* 0x50 - encoded record stream base */
  u8   pad_54[0x04];
  u16  unk_58;       /* 0x58 - byte cursor into the stream */
} FrontWorkRecord;

/* Shared record decoder at 0x8014DB98. It reloads the tick byte from the
 * stream at the new cursor and publishes the looked-up record halfword. Its
 * callers disagree on the signature and this call site consumes no result,
 * so the declaration stays file-local and argument-free. */
/* @source 0x8014DB98 @kind function */
extern u32 decodeFrontWorkRecord(void);

/* @behavior Decrements the live tick byte at work offset 0x4A and returns 0
 * while it remains nonzero. Once the tick expires the helper advances the
 * front-end work sequence: the stream cursor at 0x58 wraps to zero when
 * cursor/2 equals the count byte at 0x49, otherwise the high-bit-marked
 * entry at the cursor re-seeds the cursor from the following stream byte.
 * The shared record decoder at 0x8014DB98 then runs. Returns 1 when the
 * walk moved the cursor to a new record position and 0 otherwise.
 * @source 0x8014D978
 * @status exact
 * @match 100.00
 * @residual none
 */
u32 advanceFrontWorkSequence(void) {
  u32 result;
  s32 tick;

  result = 0;
  tick = (s32)((FrontWorkRecord*)g_game_work)->unk_4A - 1;
  ((FrontWorkRecord*)g_game_work)->unk_4A = (u8)tick;
  if ((u8)tick == 0) {
    if (((FrontWorkRecord*)g_game_work)->unk_58 >> 1
        == ((FrontWorkRecord*)g_game_work)->unk_49) {
      ((FrontWorkRecord*)g_game_work)->unk_58 = 0;
      result = 1;
    } else {
      u8* entry = ((FrontWorkRecord*)g_game_work)->unk_50
                  + ((FrontWorkRecord*)g_game_work)->unk_58;
      if (entry[0] >= 0x80) {
        result = 1;
        ((FrontWorkRecord*)g_game_work)->unk_58 = (u16)(entry[1] << 1);
      }
    }
    decodeFrontWorkRecord();
  }
  return result;
}