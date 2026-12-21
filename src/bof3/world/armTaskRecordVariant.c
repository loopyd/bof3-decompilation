#include "bof3/bof3.h"

extern s32 routeOffsetXTable[]; /* @source 0x80181B94 */
extern s32 routeOffsetYTable[]; /* @source 0x80181B98 */
extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 */
extern u8 D_80146254;
extern u8 D_80147A61[];
extern u8 D_80147A64[];
extern u8 D_80147A68[];
extern u8 D_80147A6C[];
extern u8 *D_1F800044;

s8 func_8014DE78(void);

/* @source 0x801F318C
 * @behavior Arms one variant of the overlay's task-facing records. The first
 *           argument indexes the shared movement-offset tables routeOffsetXTable and
 *           routeOffsetYTable by two per step, each value shifted right by two, and the
 *           second argument selects the 0x98-byte record slot: the record's word
 *           at D_80147A64 takes the first table answer, its word at D_80147A68
 *           the second, its word at D_80147A6C is cleared and its gate byte
 *           D_80147A61 is set to 0x20. It then walks the shared 0x140-byte work
 *           records at partyWorkRecordTable from index 1 while the index stays below the
 *           count byte D_80146254, publishing each record through the scratchpad
 *           pointer cell 0x1F800044 and asking func_8014DE78 for its signed
 *           record class minus 0x1E. When that class equals the armed slot, the
 *           record's three words at 0x34/0x38/0x3C gain the products of its words
 *           at 0xC/0x10/0x14 with its byte at 0x9 while that byte is nonzero, its
 *           words at 0xC/0x10/0x14 then take the armed slot's three words, its
 *           byte at 0x9 becomes 0x20 and its bytes at 1 and 2 become 1.
 * @status partial
 * @match 77.78
 * @residual 105 of 135 instructions match at the original 540 bytes. The
 *           residual is register allocation and scheduling: the entry 0x98
 *           stride is built in a1 rather than v1 across the entry v0/v1
 *           exchange, the gate-byte store to D_80147A61 is scheduled before
 *           the record stores, and the copy block computes its armed-slot
 *           stride in a1 rather than v0. The candidate is review-pending.
 */
void armTaskRecordVariant(u8 index, u8 level) {
  s8 slot;
  u8 i;
  u8 *record;
  s32 off;

  off = level * 0x98;
  *(s32*)(D_80147A64 + off) = routeOffsetXTable[index * 2] >> 2;
  *(s32*)(D_80147A6C + off) = 0;
  D_80147A61[off] = 0x20;
  *(s32*)(D_80147A68 + off) = routeOffsetYTable[index * 2] >> 2;
  for (i = 1; i < D_80146254; i++) {
    D_1F800044 = &partyWorkRecordTable[i * 0x140];
    slot = (s8)(func_8014DE78() - 0x1E);
    if (slot == level) {
      record = D_1F800044;
      if (record[9] != 0) {
        *(s32*)(record + 0x34) += *(s32*)(record + 0xC) * record[9];
        *(s32*)(record + 0x38) += *(s32*)(record + 0x10) * record[9];
        *(s32*)(record + 0x3C) += *(s32*)(record + 0x14) * record[9];
      }
      off = slot * 0x98;
      record = D_1F800044;
      *(s32*)(record + 0xC) = *(s32*)(D_80147A64 + off);
      *(s32*)(record + 0x10) = *(s32*)(D_80147A68 + off);
      *(s32*)(record + 0x14) = *(s32*)(D_80147A6C + off);
      record[9] = 0x20;
      D_1F800044[1] = 1;
      D_1F800044[2] = 1;
    }
  }
}
