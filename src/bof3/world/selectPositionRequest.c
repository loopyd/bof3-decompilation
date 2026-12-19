#include "bof3/bof3.h"

/* @source 0x801448EC @kind unknown */
extern u8 fairyProgress[];
/* @source 0x80143F10 @kind unknown */
extern u16 D_80143F10;
/* @source 0x80146870 @kind unknown */
extern s8 scenarioState;
/* @source 0x801F51BC @kind unknown */
extern u16 D_801F51BC[];
/* @source 0x801F4DA4 @kind unknown */
extern const u8 D_801F4DA4[][4];
/* @source 0x801F531C @kind unknown */
extern u8 D_801F531C[];
/* @source 0x801F531D @kind unknown */
extern u8 D_801F531D[];
/* @source 0x801F532C @kind unknown */
extern u8 D_801F532C[];
/* @source 0x80144FE4 @kind unknown */
extern u8 D_80144FE4[];
/* @source 0x801490D8 @kind data */
extern u8 D_801490D8[];
/* @source 0x801490E4 @kind unknown */
extern u8 itemNameTerminator[];
/* @source 0x80143BB0 @kind unknown */
extern u8 D_80143BB0;
/* @source 0x801448EB @kind data */
extern u8 uiMode;
/* @source 0x801448ED @kind unknown */
extern u8 D_801448ED;
/* @source 0x80145EC6 @kind unknown */
extern s16 D_80145EC6[];
/* @source 0x80145ECA @kind unknown */
extern s16 D_80145ECA;

void func_8015C058(void);
void func_8015C088(void);
void func_80150224(s32 arg0);
u8* getEquipRecordBase(s32 arg0, u8 arg1);
extern s32 readMapCellCode(s16 arg0, s16 arg1); /* @source 0x80166CB0 */

/* @source 0x801F2C38
 * @behavior When the shared mode byte at 0x801448EC is 0 it calls the shared
 *           func_8015C088 helper, probes the shared scroll pair at
 *           0x80145EC6/0x80145ECA through readMapCellCode, and then either
 *           searches the local 0x801F51BC table for the entry whose key equals
 *           the shared 0x80143F10 halfword and starts the halfword at its
 *           0x80146870 column through func_80150224, or scans the four-byte
 *           rows at 0x801F4DA4 for the row whose first byte equals
 *           0x80145EC6 and whose second byte equals 0x80145ECA and uses that
 *           row's fourth byte to select one of the three five-byte records at
 *           0x801F531C; the four 0x20-byte records at 0x801490D8 are then each
 *           filled with twelve 0x5C bytes when the selected code's flag byte at
 *           0x80144FE4 is clear, or copied from the local 0x801F532C table
 *           (code 0x16) or from getEquipRecordBase(0, code + 0x38) otherwise,
 *           clearing the byte at 0x801490E4 plus the record offset, and
 *           action (selection + 0x16) is started through func_80150224; every
 *           path then writes 2 to the shared phase byte at 0x80143BB0 and
 *           increments the mode byte; when the shared mode byte is 1 and the
 *           phase byte is not 2 it calls the shared func_8015C058 helper and
 *           clears 0x801448EB, the mode byte and 0x801448ED.
 * @status exact
 * @match 100.00
 * @residual none
 */
void selectPositionRequest(void) {
  const u8* row;
  const s16* entry;
  u8* codes;
  u8* dst;
  u8* src;
  u8 code;
  s32 index;
  s32 count;
  s32 offset;
  s32 column;
  s32 record_offset;
  s32 i;

  switch (*(s8*)fairyProgress) {
  case 0:
    func_8015C088();
    code = (u8)readMapCellCode(D_80145EC6[0], D_80145ECA);
    if (code == 0xA1) {
      for (index = 0; index < 0xB; index++) {
        offset = index * 32;
        if (D_80143F10 == *(u16*)((u8*)D_801F51BC + offset)) {
          break;
        }
      }
      column = scenarioState * 2;
      entry = (const s16*)D_801F51BC;
      column = column + (s32)((const u8*)entry + index * 32);
      func_80150224(*(const s16*)column);
    } else {
      row = &D_801F4DA4[0][0];
      while (1) {
        if (D_80145EC6[0] == row[0] && D_80145EC6[2] == row[1]) {
          break;
        }
        row += 4;
      }
      for (index = 0; index < 3; index++) {
        offset = index * 5;
        if (row[3] == D_801F531C[offset]) {
          break;
        }
      }
      count = 1;
      record_offset = 0;
      dst = D_801490D8;
      codes = &D_801F531D[index * 5];
    recordLoop:
      code = *codes;
      if (code == 0xFF) {
        goto recordsDone;
      }
      if (D_80144FE4[code] != 0) {
        if (code == 0x16) {
          src = D_801F532C;
        } else {
          src = getEquipRecordBase(0, code + 0x38);
        }
        for (i = 0; i < 0xC; i++) {
          dst[i] = src[i];
        }
      } else {
        u8 fill;

        fill = 0x5C;
        i = 0xB;
        do {
          dst[i] = fill;
          i -= 1;
        } while (i >= 0);
      }
      itemNameTerminator[record_offset] = 0;
      record_offset += 0x20;
      dst += 0x20;
      codes += 1;
      count += 1;
      if (count < 5) {
        goto recordLoop;
      }
    recordsDone:
      func_80150224((s16)(index + 0x16));
    }
    D_80143BB0 = 2;
    fairyProgress[0] = fairyProgress[0] + 1;
    break;
  case 1:
    if (D_80143BB0 == 2) {
      break;
    }
    func_8015C058();
    uiMode = 0;
    fairyProgress[0] = 0;
    D_801448ED = 0;
    break;
  }
}
