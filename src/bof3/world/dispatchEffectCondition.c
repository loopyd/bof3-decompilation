#include "bof3/bof3.h"

/* One three-byte entry of this overlay's condition table at 0x801F636C: the
 * two key bytes compared with the shared halfword pair at 0x80147B26/0x80147B2A
 * and the selector byte compared with the low three bits of the shared
 * 0x80145E98 byte. */
typedef struct DispatchEffectConditionEntry {
  u8 field_00;
  u8 field_01;
  u8 field_02;
} DispatchEffectConditionEntry;

/* Shared overlay work-record pointer cell at 0x80146884: this handler clears
 * bit 0 of its byte 0x74, writes its state byte 0x77 and clears its halfword
 * countdown 0x7E. */
extern u8* workRecordCursorState; /* @source 0x80146884 @kind data */

/* Shared selector bytes of the main executable: 0x80145F09 gates the whole
 * handler (it runs only when that byte reads 2) and the low three bits of
 * 0x80145E98 select the condition table entry. */
extern u8 workRecordField79Table; /* @source 0x80145F09 @kind unknown */
extern u8 recordGameModeTable; /* @source 0x80145E98 @kind unknown */

/* Shared halfword key pair at 0x80147B26 and 0x80147B2A, compared with the
 * condition table's first two bytes. */
extern s16 D_80147B26[]; /* @source 0x80147B26 @kind unknown */

/* Local three-byte-stride condition table at 0x801F636C: five entries whose
 * third byte selects the arm. */
extern DispatchEffectConditionEntry D_801F636C[]; /* @source 0x801F636C @kind table */

/* Shared live-local record table based at 0x80145EC6: 0x140-byte stride, with
 * the first compared halfword at offset 0 (record +0x36), an unread halfword
 * at offset 2 and the second compared halfword at offset 4 (record +0x3A).
 * Cases 0, 1 and 3 read the first signed and the second unsigned; cases 2 and
 * 4 read the first unsigned and the second signed, so every compared halfword
 * is a union view of the same storage. */
typedef union DispatchEffectConditionHalf {
  s16 s;
  u16 u;
} DispatchEffectConditionHalf;

typedef struct DispatchEffectConditionRecord {
  DispatchEffectConditionHalf field_36;
  DispatchEffectConditionHalf field_38;
  DispatchEffectConditionHalf field_3A;
  u8                          unk_3C[0x13A];
} DispatchEffectConditionRecord;

extern DispatchEffectConditionRecord sharedScrollXState[]; /* @source 0x80145EC6 @kind unknown */
extern u8 D_80146254;   /* @source 0x80146254 @kind unknown */

/* Shared main-RAM flag bank the arms test through 0x8015B5D4, the shared
 * front-end state byte at 0x80147CC8 whose bit 0 the release tail sets, and
 * the shared front-end tuple 0x801448EB/0x801448EC/0x801448EE the tail arms. */
extern u8 exeFlagBank;  /* @source 0x80144F28 @kind unknown */
extern u8 D_80147CC8;  /* @source 0x80147CC8 @kind data */
extern u8 uiMode;  /* @source 0x801448EB @kind unknown */
extern u8 fairyProgress;  /* @source 0x801448EC @kind unknown */
extern u16 frontendCountdownState; /* @source 0x801448EE @kind unknown */

/* This target's block-cell queue helper, the flushed lift of 0x801F55F0. */
void queueBlockElementsSize(u8 arg0);

/* Shared main-executable services: the flag tester, the live-record mask
 * service, and the overlay release helper. */
s32  testSharedFlagBit(void* flag_bank, u8 bit_index); /* @source 0x8015B5D4 */
void func_801BE1B0(u32 arg0);
void startFrontendSession(void); /* @source 0x8015C088 */

/* @source 0x801F4414
 * @behavior Overlay condition handler, entry 7 of the code-pointer run based
 *           at 0x801F62DC that the overlay frame dispatches with no arguments.
 *           It first clears bit 0 of byte 0x74 of the shared work record
 *           published at 0x80146884 and returns unless the shared byte
 *           0x80145F09 reads 2. It then walks the five three-byte entries of
 *           the local table 0x801F636C from index 0: an entry matches when its
 *           byte 2 equals the low three bits of the shared byte 0x80145E98 and
 *           its bytes 0 and 1 equal the signed halfwords at 0x80147B26 and
 *           0x80147B2A, and the walk leaves the first matching index in a
 *           byte-width counter (5 when none matched). A switch on that index
 *           runs one of five arms, each of which builds a byte mask over the
 *           shared live-local records counted by 0x80146254 from record 1 with
 *           a 0x140-byte stride: the record's halfwords at 0x80145EC6 and
 *           0x80145ECA are compared as signed and unsigned constants and every
 *           matching record sets bit (index - 1) of the mask, which is then
 *           handed to func_801BE1B0. Arms 0, 1, 2 and 3 use constant pairs
 *           (0x80145EC6 >= 0x28 with 0x80145ECA - 0x53 < 2, 0x80145EC6 < 0x39
 *           with 0x80145ECA - 0x53 < 2, 0x80145ECA >= 0x3B with
 *           0x80145EC6 - 0x33 < 2, and 0x80145EC6 >= 0x22 with
 *           0x80145ECA - 0x41 < 2) and arm 4 uses (0x80145ECA < 0x41 with
 *           0x80145EC6 - 0x1C < 2). Arm 0 then picks the work record's state
 *           byte 0x77 from 1 to 4 through the flag-bit tests 0x18 to 0x1A of
 *           the bank at 0x80144F28 (running queueBlockElementsSize(1) when bit
 *           0x19 is the first clear bit), arms 1 to 3 store index + 4 into
 *           byte 0x77 (arm 2 also runs queueBlockElementsSize(0)), and arm 4
 *           stores 8 or 9 into byte 0x77 depending on flag bit 0x1B. Index 5
 *           and every other value return. Both finishing arms then clear the
 *           work record's halfword countdown 0x7E, set bit 0 of 0x80147CC8,
 *           call startFrontendSession, and seed the shared front-end tuple with
 *           0x801448EB = 0x0C, 0x801448EC = 0 and 0x801448EE = 0x0F. Takes no
 *           arguments, returns nothing and keeps a 0x18-byte frame holding $s0
 *           and $ra.
 * @status partial
 * @match 86.92
 * @residual live gate 279/321 instructions at 1284 bytes, exact byte count,
 *           measured with the switch table placement row disabled. The five
 *           arm loops, table search, mask call merging through the shared state
 *           byte and the common tail all match; the remaining differences are
 *           the entry gate/key addressing (original materialises 0x80145F09 in
 *           a0 and reaches 0x80145E98 as -0x71(a0), while canonical -O2 folds
 *           both to separate %hi/%lo load pairs), the case-4 flag test branch
 *           polarity and the tail halfword store order. The reviewed rodata
 *           placement row for the six-entry table at 0x801F2C04 is in the target
 *           manifest; it refuses while arm addresses still differ. Shapes
 *           measured: split into four switch variants 268/326 and 227/321;
 *           removed table casts with union-typed records 266/328; added a
 *           volatile key pointer and shared state byte 279/321 (retained);
 *           inverted case-4 branch 278/321; array flag view 279/321.
 */
void dispatchEffectCondition(void) {
  u8  i;
  u8  j;
  u8  mask;
  u8  key;
  u8  state;
  u8* gate;
  u8* flag;

  workRecordCursorState[0x74] &= 0xFE;
  gate = &workRecordField79Table;
  if (*gate != 2) {
    return;
  }
  key = (u8)(gate[-0x71] & 7);
  for (i = 0; i < 5; i++) {
    if (key == D_801F636C[i].field_02 &&
        D_80147B26[0] == D_801F636C[i].field_00 &&
        D_80147B26[2] == D_801F636C[i].field_01) {
      break;
    }
  }
  switch (i) {
  case 0:
    mask = 0;
    for (j = 1; j < D_80146254; j++) {
      if (sharedScrollXState[j].field_36.s >= 0x28 &&
          (u32)(sharedScrollXState[j].field_3A.u - 0x53) < 2u) {
        mask |= 1 << (j - 1);
      }
    }
    func_801BE1B0(mask);
    if (testSharedFlagBit(&exeFlagBank, 0x18) == 0) {
      workRecordCursorState[0x77] = 1;
    } else if (testSharedFlagBit(&exeFlagBank, 0x19) == 0) {
      queueBlockElementsSize(1);
      workRecordCursorState[0x77] = 2;
    } else if (testSharedFlagBit(&exeFlagBank, 0x1A) == 0) {
      workRecordCursorState[0x77] = 3;
    } else {
      workRecordCursorState[0x77] = 4;
    }
    break;
  case 1:
    mask = 0;
    for (j = 1; j < D_80146254; j++) {
      if (sharedScrollXState[j].field_36.s < 0x39 &&
          (u32)(sharedScrollXState[j].field_3A.u - 0x53) < 2u) {
        mask |= 1 << (j - 1);
      }
    }
    func_801BE1B0(mask);
    state = (u8)(i + 4);
    workRecordCursorState[0x77] = state;
    break;
  case 2:
    mask = 0;
    for (j = 1; j < D_80146254; j++) {
      if (sharedScrollXState[j].field_3A.s >= 0x3B &&
          (u32)(sharedScrollXState[j].field_36.u - 0x33) < 2u) {
        mask |= 1 << (j - 1);
      }
    }
    func_801BE1B0(mask);
    queueBlockElementsSize(0);
    state = (u8)(i + 4);
    workRecordCursorState[0x77] = state;
    break;
  case 3:
    mask = 0;
    for (j = 1; j < D_80146254; j++) {
      if (sharedScrollXState[j].field_36.s >= 0x22 &&
          (u32)(sharedScrollXState[j].field_3A.u - 0x41) < 2u) {
        mask |= 1 << (j - 1);
      }
    }
    func_801BE1B0(mask);
    state = (u8)(i + 4);
    workRecordCursorState[0x77] = state;
    break;
  case 4:
    mask = 0;
    for (j = 1; j < D_80146254; j++) {
      if (sharedScrollXState[j].field_3A.s < 0x41 &&
          (u32)(sharedScrollXState[j].field_36.u - 0x1C) < 2u) {
        mask |= 1 << (j - 1);
      }
    }
    func_801BE1B0(mask);
    if (testSharedFlagBit(&exeFlagBank, 0x1B) == 0) {
      workRecordCursorState[0x77] = 8;
    } else {
      workRecordCursorState[0x77] = 9;
    }
    break;
  case 5:
  default:
    return;
  }
  *(u16*)(workRecordCursorState + 0x7E) = 0;
  flag = &D_80147CC8;
  *flag |= 1;
  startFrontendSession();
  uiMode = 0x0C;
  fairyProgress = 0;
  frontendCountdownState = 0x0F;
}
