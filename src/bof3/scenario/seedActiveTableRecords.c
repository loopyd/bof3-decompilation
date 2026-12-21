#include "bof3/bof3.h"

extern u8* workPointerCell; /* @source 0x1F800044 @kind unknown */
extern u8* workRecordCursorState; /* @source 0x80146884 */
extern u8 D_801FDE8C[];
extern u8 D_801FDF7C[];

s16 func_8015CA48(void);
void func_801A4D54(u8* arg0);

/* @source 0x801FD000
 * @behavior Seeds up to fourteen shared table records: it walks an unsigned
 * byte counter from 0 to 0xE, calls func_8015CA48 for a slot value, publishes
 * that value as a signed halfword at scratchpad 0x1F800000 and, while it does
 * not read 0xFF, calls func_801A4D54 on the 0x11-byte-stride table record at
 * 0x801FDE8C plus counter * 0x11 and stores 0xA00 into word offset 0x3E of the
 * work object at pointer cell 0x1F800044. When byte counter of the table at
 * 0x801FDF7C reads non-zero it publishes that byte through the pointer held at
 * 0x80146884 at offset 0x75, copies the work object's byte 1 into its byte 3
 * and sets its byte 1 to 5, reading the pointer cell afresh for each group. It
 * takes no arguments, returns nothing, and its 0x20-byte frame keeps $ra, $s0
 * and $s1.
 * @status exact
 * @match 100.00
 * @residual none
 */
void seedActiveTableRecords(void) {
  u8* work;
  s16 slot;
  u8 i;

  i = 0;
  do {
    slot = func_8015CA48();
    PSX_REF(s16, 0x1F800000u) = slot;
    if (slot != 0xFF) {
      func_801A4D54(D_801FDE8C + i * 0x11);
      work = workPointerCell;
      *(u16*)(work + 0x3E) = 0xA00;
      if (D_801FDF7C[i] != 0) {
        workRecordCursorState[0x75] = D_801FDF7C[i];
        work = workPointerCell;
        work[3] = work[1];
        work = workPointerCell;
        work[1] = 5;
      }
    }
    i++;
  } while (i < 0xE);
}
