#include "bof3/bof3.h"

/* Shared work-context pointer cell of the main executable, passed to the flag
 * tester and flag setter as the bank selector. */
extern u32 D_8014686C; /* @source 0x8014686C @kind data */

/* Shared front-record pointer cell. Byte +3 of that record is the per-state
 * script index read by playPairTableStep and byte +0x0A is its two-byte command
 * offset. */
extern u8* workCounterRecordState; /* @source 0x80148210 @kind unknown */

/* Shared party work-record class byte at offset 0 of the 0x140-byte-stride
 * table based at 0x80145E90; the bmagic lifts index the same field as
 * workRecordField79Table[index * 0x140]. */
extern u8 workRecordField79Table; /* @source 0x80145F09 @kind data */

/* Shared main-executable flag tester: returns nonzero when the selected flag of
 * the context bank is set. */
extern s32 testSharedFlagBit(u32 context, s32 flag); /* @source 0x8015B5D4 */

/* Shared main-executable flag setter. */
extern void setSharedFlagBit(u32 context, s32 flag); /* @source 0x8015B580 */

/* @source 0x801F3818
 * @behavior Overlay handler word at 0x801F48F8, entry 1 of the local pointer
 *           run based at 0x801F48F4: it walks the five flag bits 0x17 through
 *           0x1B of the shared work context 0x8014686C through the shared
 *           tester testSharedFlagBit and acts on the first bit that reads clear.
 *           When bit 0x17 is clear it stores 2 into the per-state script index
 *           byte +3 of the shared front record at 0x80148210. When bit 0x18 is
 *           clear it stores 4 into that byte and sets the bit through
 *           setSharedFlagBit when the shared class byte 0x80145F09 reads 2, else
 *           stores 3. When bit 0x19 is clear it stores 7 and sets the bit when
 *           the class byte reads 8, stores 6 when it reads 5, and stores 5
 *           otherwise. When bit 0x1A is clear it stores 0xA when the class byte
 *           reads 7, 9 when it reads 8, and 8 otherwise. When bit 0x1B is clear
 *           it stores 0xD and sets the bit when the class byte reads 7, and
 *           stores 7 otherwise. Every path finally stores 0xFFFE into the
 *           record halfword at +0x0A, the command-offset slot the front-record
 *           steppers move by two. It takes no arguments and returns nothing;
 *           its 0x18-byte frame keeps $ra at 0x10.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateFrontScriptGate(void) {
  if (testSharedFlagBit(D_8014686C, 0x17) == 0) {
    workCounterRecordState[3] = 2;
    *(u16*)(workCounterRecordState + 0xA) = 0xFFFE;
  } else if (testSharedFlagBit(D_8014686C, 0x18) == 0) {
    if (workRecordField79Table != 2) {
      workCounterRecordState[3] = 3;
    } else {
      workCounterRecordState[3] = 4;
      setSharedFlagBit(D_8014686C, 0x18);
    }
  } else if (testSharedFlagBit(D_8014686C, 0x19) == 0) {
    if (workRecordField79Table == 8) {
      workCounterRecordState[3] = 7;
      setSharedFlagBit(D_8014686C, 0x19);
    } else if (workRecordField79Table == 5) {
      workCounterRecordState[3] = 6;
    } else {
      workCounterRecordState[3] = 5;
    }
  } else if (testSharedFlagBit(D_8014686C, 0x1A) == 0) {
    if (workRecordField79Table == 7) {
      workCounterRecordState[3] = 0xA;
    } else if (workRecordField79Table == 8) {
      workCounterRecordState[3] = 9;
    } else {
      workCounterRecordState[3] = 8;
    }
  } else if (testSharedFlagBit(D_8014686C, 0x1B) == 0) {
    if (workRecordField79Table == 7) {
      workCounterRecordState[3] = 0xD;
      setSharedFlagBit(D_8014686C, 0x1B);
    } else {
      workCounterRecordState[3] = 0xC;
    }
  }
  *(u16*)(workCounterRecordState + 0xA) = 0xFFFE;
}
