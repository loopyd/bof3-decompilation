#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell, bound at 0x1F800044 by this target's map
 * row g_battle_work. The original re-materialises the cell before every store
 * group whose predecessor wrote through the loaded pointer, because such a
 * store may republish the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle work record pointer in main RAM, outside this overlay image. It
 * carries the cursor pair at 0x34 and 0x38 and the word 0x3C this body copies
 * into the same work offsets; its role beyond that copy is not established, so
 * the name stays address-anchored. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Shared main-executable resource request helper, called here with the literal
 * zero. */
extern void selectActiveWorkSequence(u32 flag); /* @source 0x8014D6B8 @kind function */

/* @source 0x801EF078
 * @behavior Per-frame work-handler step of this overlay: entry 1 of the
 *           thirteen-word handler run based at 0x801F06DC that the byte-2
 *           dispatcher copies and indexes with work object byte 2. No jal word
 *           of the payload targets this address, so it takes no arguments and
 *           returns nothing. It first copies shared battle record state into the
 *           scratchpad work object published at the pointer cell 0x1F800044:
 *           record word 0x34 to work word 0x34, record word 0x38 to work word
 *           0x38, and record word 0x3C plus 0x1600000 to work word 0x3C. It then
 *           seeds the work header in this order: byte 0x25 = 0x1D, byte 0x26 =
 *           0, byte 0x27 = 0x1A, byte 0x28 = 1, word 0x48 = 0 first and then the
 *           16.16 motion pair at 0x40 and 0x44 = 0x10000, the tint bytes 0x5D,
 *           0x5E and 0x5F = 0, mode byte 0x5C = 0, byte 0x2A = 0, byte 0x29 = 4,
 *           the halfword at 0x2C = 0 and byte 0x2B = 0. It requests resource 0
 *           through selectActiveWorkSequence with the byte 0x24 clear filling the call
 *           delay slot, then sets work byte 0x5D to 0x10, clears work byte 0xB,
 *           seeds work byte 9 with 0xA, clears work byte 0xA and advances work
 *           byte 2 with a byte-width read, add and store. The 0x18-byte frame
 *           keeps only $ra at 0x10; nothing is returned. Each store group reads
 *           the cell through its own local: the leading record copy shares one
 *           cell read with the 0x25 and 0x3C stores, the original then
 *           re-materialises the cell before every later byte store because a
 *           store through the loaded pointer may alias the cell, while the three
 *           stores at 0x48, 0x40 and 0x44 share one read. The record pointer load
 *           and the first work pointer load precede the frame, since neither
 *           needs the stack. The statement order, cell reload points and
 *           declaration style follow the exact sibling stateHeaderTintGroup,
 *           which seeds the same header group and tint trio with its own record
 *           word at 0x3E and its own literals; the 0x3C word copy, the literals
 *           0x1600000, 0x1A, 1, 0, 0x10, 0xB, 0xA and 0, the resource argument
 *           and the whole closing group come from this span's own bytes. Roles
 *           of work bytes 0x24, 0x25, 0x27, 0x29 and 0x2A stay offset-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedHeaderRecord(void) {
  u8 *record;
  u8 *work;
  u32 word3C;
  u8 *next;
  u8 *tilt;
  u8 *offset;
  u8 *motion;
  u8 *tintR;
  u8 *tintG;
  u8 *tintB;
  u8 *mode;
  u8 *tail;
  u8 *index;
  u8 *pair;
  u8 *count;
  u8 *marker;
  u8 *arm;
  u8 *decay;
  u8 *phase;

  record = battleCurrentLocalWork;
  work = g_battle_work;
  *(u32 *)(work + 0x34) = *(u32 *)(record + 0x34);
  *(u32 *)(work + 0x38) = *(u32 *)(record + 0x38);
  word3C = *(u32 *)(record + 0x3C);
  work[0x25] = 0x1D;
  next = g_battle_work;
  *(u32 *)(work + 0x3C) = word3C + 0x1600000u;
  next[0x26] = 0;
  tilt = g_battle_work;
  tilt[0x27] = 0x1A;
  offset = g_battle_work;
  offset[0x28] = 1;
  motion = g_battle_work;
  motion[0x48] = 0;
  tintR = g_battle_work;
  *(u32 *)(motion + 0x40) = 0x10000u;
  *(u32 *)(motion + 0x44) = 0x10000u;
  tintR[0x5D] = 0;
  tintG = g_battle_work;
  tintG[0x5E] = 0;
  tintB = g_battle_work;
  tintB[0x5F] = 0;
  mode = g_battle_work;
  mode[0x5C] = 0;
  tail = g_battle_work;
  tail[0x2A] = 0;
  index = g_battle_work;
  index[0x29] = 4;
  pair = g_battle_work;
  *(u16 *)(pair + 0x2C) = 0;
  pair[0x2B] = 0;
  count = g_battle_work;
  count[0x24] = 0;
  selectActiveWorkSequence(0);
  marker = g_battle_work;
  marker[0x5D] = 0x10;
  arm = g_battle_work;
  arm[0xB] = 0;
  decay = g_battle_work;
  decay[9] = 0xA;
  phase = g_battle_work;
  phase[0xA] = 0;
  g_battle_work[2]++;
}
