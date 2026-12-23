#include "bof3/ui/shop00_internal.h"

/* Sprite-record stream of this EMI payload, at payload byte 0x14A80: the
 * 0x5C-byte run ends with the 0x00FF0000 terminator packet, so it is submitted
 * whole to drawSpriteRecordTable. It follows the 0x5C-byte stream D_801E5674 and its
 * role is only recovered as "the stream this panel submits", so it keeps the
 * generated name the asm reference had.
 * @source 0x801E5680 @kind unknown */
extern const u8 D_801E5680[];

/* "EXP" and "NEXT" captions of this panel's two modes, in the payload rodata run
 * that also holds the row captions D_801E5828 ("Def"), D_801E582C ("Int"),
 * D_801E5830 ("Agl") and the "EQUIP" caption D_801E583C: the mode byte selects
 * between them. The names stay the generated ones because only the text, not
 * its owner, is recovered.
 * @source 0x801E5844 @kind rodata */
extern const char D_801E5844[];
/* @source 0x801E5848 @kind rodata */
extern const char D_801E5848[];

/* Decimal format and eight-dash placeholder of this payload's leading data
 * blob, at payload bytes 0xF8 and 0xFC: the value row formats with "%8d" and
 * substitutes the dash run when the value reads -1.
 * @source 0x801D0CF8 @kind rodata */
extern const char D_801D0CF8[];
/* @source 0x801D0CFC @kind rodata */
extern const char D_801D0CFC[];

/* Sprite-record stream emitter of the main executable: the two signed
 * coordinates, the stream blob and the flag byte it carries.
 * @source 0x801AF390 */
extern void drawSpriteRecordTable(s16 arg0, s16 arg1, const u8* arg2, u8 arg3);

extern int sprintf(char* buffer, const char* format, ...);

/* Value sum of this EMI, defined by sumShopRowValues.c: the row and the number of
 * entries it adds, reporting -1 for a count the row cannot hold.
 * @source 0x801DAA78 */
extern s32 sumShopRowValues(u8 row, u8 count);

/* One 164-byte entry of the record table characterRecordTable selected by the index byte;
 * only the two fields this body reads are named.
 * @source 0x80144968 @kind table */
typedef struct ShopExpRowRecord {
  u8 unk_00[6];
  u8 level;  /* +0x06 level byte the value sum walks past */
  u8 unk_07; /* +0x07 */
  u32 exp;   /* +0x08 experience word the EXP caption shows */
  u8 unk_0C[0x98];
} ShopExpRowRecord;

/* @source 0x801D8C58
 * @behavior experience row panel of the SHOP overlay: it fills the 0x65 by
 *           0x25 inset rectangle at (x+3, y+3) through drawFramedTexturedPanel with the
 *           shade 0 and the CLUT-bank byte clutBank, then selects the
 *           164-byte record clutBank[index*164+0x16] of the shared record
 *           table. With the mode byte zero it draws the EXP caption D_801E5844
 *           through drawEncodedTextAt at (x+0x2C, y+7) with the mask 0xFF and takes
 *           the word at record+8 as its value; with the mode byte set it draws
 *           the NEXT caption D_801E5848 at (x+0x26, y+7) with the same mask and
 *           takes as its value the sum sumShopRowValues forms over the first
 *           record[6]+1 values of that record's row. It formats the value into
 *           the shared buffer D_80145AD4 with the format D_801D0CF8 when it is
 *           not -1 and with the placeholder D_801D0CFC when it is, draws that
 *           buffer through drawTextBufferAt at (x+0x15, y+0x1A) with the shade 0
 *           and finally submits the sprite-record stream D_801E5680 at (x, y)
 *           through drawSpriteRecordTable with the flag 1. Nothing is returned and the
 *           0x50-byte frame keeps $s0 to $s5 and $ra across the calls. No jal
 *           and no word of this payload names the span, so its four arguments
 *           have the roles their uses give them: a caller outside the payload
 *           invokes it. One payload cmp proved these 0x1D4 bytes equal the
 *           emi/etc/bate/00 span at 0x801D31B0 and the emi/etc/shisu/00 span at
 *           0x801D4158 apart from ten words: the four jump target words at
 *           +0xA0, +0xD0, +0x100 and +0x144, each 0x5AA8 and 0x4B00 lower in
 *           those copies, the jal at +0x114, which names each overlay's own
 *           value sum, and the five literal low halves at +0xCC, +0xDC, +0x138,
 *           +0x158 and +0x1A0 (the two captions, the two format strings and the
 *           stream), while the lui halves stay equal - so this is one body with
 *           this overlay's own bindings and no byte-identical copy exists.
 * @status partial
 * @match 95.73
 * @residual The original copies x to $s5 before scaling the index, sign-extends
 *           x in $s1 and adds 38 in the mode branch delay slot. This build uses
 *           $v0 for the extension and copies x in the delay slot instead. It
 *           adds 0x16 to the scaled index rather than the base in $s0.
 */
void renderExpRowPanel(s16 x, s16 y, u8 index, u8 mode) {
  u8* base;
  ShopExpRowRecord* record;
  s32 value;
  s32 nextX;
  u8 frame_reserve[0x18]; /* size-only frame reservation, see the note above */

  base = &clutBank;
  drawFramedTexturedPanel((u16)(x + 3), (u16)(y + 3), 0x65, 0x25, 0, base[0]);
  record = (ShopExpRowRecord*)(base + 0x16) + index;
  nextX = x + 0x26;
  drawEncodedTextAt((s16)(mode == 0 ? x + 0x2C : nextX), (s16)(y + 7), 0, 0xFF,
                    mode == 0 ? (u32)D_801E5844 : (u32)D_801E5848);
  if (mode == 0) {
    value = record->exp;
  } else {
    value = sumShopRowValues(index, (u8)(record->level + 1));
  }
  if (value != -1) {
    sprintf((char*)D_80145AD4, D_801D0CF8, value);
  } else {
    sprintf((char*)D_80145AD4, D_801D0CFC);
  }
  drawTextBufferAt((s16)(x + 0x15), (s16)(y + 0x1A), 0, D_80145AD4);
  drawSpriteRecordTable((s16)x, (s16)y, D_801E5680, 1);
}
