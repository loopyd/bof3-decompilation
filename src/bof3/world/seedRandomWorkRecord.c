#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell. The original loads the cell once at
 * entry and keeps that value in a callee-saved register across the calls to
 * restore it at the end, and re-reads the cell after each call for the record
 * fields it seeds, so the body names the cell rather than one long-lived base.
 * @source 0x1F800044 @kind data
 */
extern u8* scratchpadWorkPointer;

/* Pointer run inside this payload's textbin row stateHandlerData, passed as the
 * single argument of the shared activation helper func_801A4D54. Its role
 * inside the payload is not established, so it stays address-anchored at the
 * word whose address the helper receives.
 * @source 0x801F43C0 @kind table
 */
extern u8 D_801F43C0[];

extern int rand(void);

/* Slot allocator of the shared main executable: answers a free slot id, or
 * 0xFF when none is free; the original stores it as a signed halfword and
 * compares the signed halfword against 0xFF. */
s16 func_8015CA48(void);

/* Shared activation helper of the main executable: takes one in-image
 * activation entry as its only argument. */
void func_801A4D54(u8* arg0);

/* @source 0x801F36B4
 * @behavior Called by two jal instructions of checkPhaseTimerCue at
 *           0x801F3660 and 0x801F367C, so no payload pointer word names it; it
 *           takes no arguments and returns nothing. It first saves the
 *           scratchpad work-record pointer cell 0x1F800044, asks the shared
 *           slot allocator func_8015CA48 for a slot id and publishes that
 *           signed halfword into scratchpad 0x1F800000. Unless the published
 *           id reads 0xFF it hands the payload's activation pointer run at
 *           0x801F43C0 to func_801A4D54, re-reads the work-record pointer and
 *           initialises the record: word 0x14 = 8, word 0x10 = 0, word 0x0C =
 *           0, byte 0x09 = 0x10, byte 0x2B = 1 and the signed halfword 0x3E =
 *           (rand() % 30 - 6) << 5. It then draws two random coordinates in a
 *           loop - rx = rand() % 14 + 16 as a byte and ry = rand() % 25 + 11 as
 *           a word - repeating while rx - 0x15 < 5 and (u8)ry - 0x10 < 5, and
 *           stores rx << 16 into record word 0x34 and (u8)ry << 16 into record
 *           word 0x38. Every path then writes the saved pointer back to the
 *           scratchpad cell and increments byte 0x0B of the saved record. The
 *           0x20-byte frame saves $ra at 0x18, $s1 at 0x14 for the saved
 *           pointer and $s0 at 0x10 for the first random coordinate.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Shape notes from the original bytes: the angle store and the scratchpad
 * byte 0x2B store read the scratchpad cell directly, so the compiler reloads
 * the record pointer after the rand call and keeps it in $v1, while the two
 * field groups and the final coordinate group each load the cell through their
 * own pointer local. The signed-halfword return of func_8015CA48 is published
 * with `sh` before its comparison sign-extends it with `sll 16` plus `sra 16`;
 * a byte return type instead emitted an extra `andi 0xFF` and measured 91/104
 * instructions, and an explicit angle local changed the pointer register and
 * also measured 91/104.
 */
void seedRandomWorkRecord(
    void) {
  u8* saved;
  u8* work;
  s16 slot;
  u8 rx;
  s32 ry;

  saved = scratchpadWorkPointer;
  slot = func_8015CA48();
  SPAD_REF(s16, 0u) = slot;
  if (slot != 0xff) {
    func_801A4D54(D_801F43C0);
    work = scratchpadWorkPointer;
    *(u32*)(work + 0x14) = 8;
    *(u32*)(work + 0x10) = 0;
    *(u32*)(work + 0x0c) = 0;
    work[9] = 0x10;
    *(u16*)(scratchpadWorkPointer + 0x3e) = (u16)((rand() % 30 - 6) << 5);
    scratchpadWorkPointer[0x2b] = 1;
    do {
      rx = rand() % 14 + 16;
      ry = rand() % 25 + 11;
    } while (rx - 0x15 < 5 && ((u8)ry - 0x10) < 5);
    work = scratchpadWorkPointer;
    *(u32*)(work + 0x34) = rx << 16;
    *(u32*)(work + 0x38) = ((u8)ry) << 16;
  }
  scratchpadWorkPointer = saved;
  saved[0xb]++;
}
