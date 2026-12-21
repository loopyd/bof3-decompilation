#include "bof3/bof3.h"

/* Shared work-record pointer cell of the scratchpad. The original re-loads
 * this cell before each access block, so the source keeps the named symbol
 * form and evaluates it again at every access. */
/* @source 0x1F800044 @kind bss */
extern u8* D_1F800044;

/* Mode byte the tail guard tests against 5. */
/* @source 0x80143BB0 @kind unknown */
extern u8 D_80143BB0;

/* Base of the 0x140-byte-stride live work-record array this overlay walks. */
/* @source 0x80145E90 @kind table */
extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 */

/* Current work-record pointer published to the rest of the overlay, and the
 * live record count byte the loop compares against. */
/* @source 0x80146250 @kind data */
extern u8* publishedWorkRecordState; /* @source 0x80146250 */
/* @source 0x80146254 @kind unknown */
extern u8 D_80146254;

/* Shared world flag halfwords. Bit 0x2000 of the first one is the hold this
 * handler raises for an active record and clears at entry and at the tail, and
 * the per-record bits of both words gate activation. */
/* @source 0x80146258 @kind unknown */
extern u16 D_80146258;
/* @source 0x8014625A @kind unknown */
extern u16 D_8014625A;

/* The two five-byte bounds records the payload query 0x801F355C walks start
 * here; the kind byte +4 of each is the kind this handler publishes. */
/* @source 0x801F3B9C @kind table */
extern u8 D_801F3B9C[];
/* Kind byte +4 of those same five-byte bounds records. The activate branch
 * reads it through this kind-byte base and the refresh branch through byte +4
 * of the record base above: two spellings keep every table base folded into
 * the indexed load of its own site instead of hoisting one base into a
 * callee-saved register. */
/* @source 0x801F3BA0 @kind table */
extern u8 D_801F3BA0[];

/* Work-sequence selector of the shared main executable; it takes the kind byte
 * the handler published and its result is unused here. */
/* @source 0x8014D8D4 @kind function */
extern u32 func_8014D8D4(u8 arg0);
/* Shared work-hold release of the main executable. */
/* @source 0x8014D978 @kind function */
extern u8 func_8014D978(void);
/* Shared record step and per-index record refresh of the main executable. */
/* @source 0x801C2538 @kind function */
extern void func_801C2538(void);
/* @source 0x801C2710 @kind function */
extern void func_801C2710(void);
/* Shared work advance of the main executable. */
/* @source 0x801B0DFC @kind function */
extern void func_801B0DFC(void);

/* Position-bounds query of this payload; it returns the index of the five-byte
 * bounds record holding the given work record's position, or 0xFF. */
u8 findWorkPositionBounds(u8 index);

/* @source 0x801F3628
 * @behavior Per-frame work-record sync of this area. Clears bit 0x2000 of the
 *           shared world flags D_80146258, keeps the incoming scratchpad work
 *           cursor 0x1F800044 in a register and walks the D_80146254 live
 *           records of the 0x140-byte array at partyWorkRecordTable. Each iteration
 *           publishes that record as publishedWorkRecordState and as the scratch cursor and
 *           asks the payload query 0x801F355C for the five-byte bounds record
 *           holding it; a 0xFF answer makes the record absent, which only
 *           costs it its bit in the saved cursor bitmask byte 0x0B and in
 *           D_8014625A. A record whose bit is clear in both masks is activated
 *           by raising both bits, setting shared work mode publishedWorkRecordState[0x11C]
 *           to 2, clearing countdown byte 9, copying the kind byte D_801F3BA0
 *           of its bounds record into byte 8 and handing that byte to
 *           func_8014D8D4. An already active record runs the shared step
 *           func_801C2538 and, for index 0 only, func_801C2710 while its
 *           countdown reads zero; otherwise it re-derives byte 8 from byte +4
 *           of the bounds record D_801F3B9C and, when the kind changed,
 *           mirrors the motion words +0x0C, +0x10 and +0x14 and reflects the
 *           countdown as 8 minus itself. Every active path then runs
 *           func_801B0DFC, steps the countdown down by one, releases the shared
 *           hold through func_8014D978 and raises bit 0x2000 of D_80146258.
 *           The saved cursor is restored last, and the trailing guard clears
 *           bit 0x2000 again when D_80143BB0 holds 5. Takes no arguments and
 *           returns nothing; its 0x28-byte frame keeps $ra at 0x20 and $s0
 *           through $s3 below it. No jal and no word of this payload names the
 *           address, so the caller stays structural.
 * @status exact
 * @match 100.00
 * @residual none
 */
void syncBoundsMirrorChange(
    void) {
  u8* saved;
  u8* record;
  u8* cursor;
  s32 i;
  u32 index;
  u8 bounds;
  u8 kind;

  D_80146258 &= 0xDFFF;
  saved = D_1F800044;
  i = 0;
  if (D_80146254 != 0) {
    do {
      index = i & 0xFF;
      record = &partyWorkRecordTable[index * 0x140];
      publishedWorkRecordState = record;
      D_1F800044 = record;
      if ((bounds = findWorkPositionBounds((u8)index)) == 0xFF) {
        if (((saved[0xB] >> index) & 1) != 0) {
          saved[0xB] &= ~(1 << index);
          D_8014625A &= ~(1 << index);
        }
        goto next_record;
      }
      if (((saved[0xB] >> index) & 1) == 0) {
        if ((((D_80146258 | D_8014625A) >> index) & 1) != 0) {
          goto next_record;
        }
        saved[0xB] |= 1 << index;
        D_8014625A |= 1 << index;
        publishedWorkRecordState[0x11C] = 2;
        D_1F800044[9] = 0;
        D_1F800044[8] = D_801F3BA0[bounds * 5];
        func_8014D8D4(D_1F800044[8]);
        goto next_record;
      }
      if (D_1F800044[9] == 0) {
        func_801C2538();
        if (index == 0) {
          func_801C2710();
        }
      } else {
        kind = D_801F3B9C[bounds * 5 + 4];
        if (D_1F800044[8] != kind) {
          D_1F800044[8] = kind;
          cursor = D_1F800044;
          *(s32*)(cursor + 0xC) = -*(s32*)(cursor + 0xC);
          *(s32*)(cursor + 0x10) = -*(s32*)(cursor + 0x10);
          *(s32*)(cursor + 0x14) = -*(s32*)(cursor + 0x14);
          cursor[9] = 8 - cursor[9];
        }
      }
      func_801B0DFC();
      D_1F800044[9]--;
      func_8014D978();
      D_80146258 |= 0x2000;
    next_record:
      i++;
    } while ((u32)(i & 0xFF) < D_80146254);
  }
  if (D_80143BB0 == 5) {
    D_80146258 &= 0xDFFF;
  }
  D_1F800044 = saved;
}
