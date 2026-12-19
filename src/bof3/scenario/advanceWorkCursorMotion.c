#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell; the original re-materialises its
 * address for every access, so it keeps the symbol form.
 * @source 0x1F800044 @kind data
 */
extern u8 *D_1F800044;

/* Factor table of the shared main image read with the work record handler
 * byte at +4. */
/* @source 0x80181BD4 @kind unknown */
extern u8 workHandlerFactorTable[];

/* Coordinate-pair to depth helper of the shared main executable: it takes a
 * signed 16.16 word pair as its two coordinates and answers their distance as
 * a halfword, as stateCursorDepthResnap declares it.
 * @source 0x8015477C
 */
extern s32 sampleMapHeight(s32 x, s32 y);

/* Work-sequence selector of the shared main image; the same helper
 * func_8014D8D4 is used by the plchar lifts. */
void func_8014D8D4(u8 arg0);
void func_8015C9CC(void);

/* @source 0x801FD568
 * @behavior Handler 1 of the three-word handler table at 0x801FE46C, which
 *           forwardArgsHandler indexes with work byte 0x04 of the work record
 *           that scratchpad pointer cell 0x1F800044 publishes. It takes the
 *           four register arguments (using argument 0 only for its byte 4)
 *           and the three stack arguments. It advances work word 0x34 by word
 *           0x0C and work word 0x38 by word 0x10, decrements work byte 0xA,
 *           folds work word 0x14 shifted right eight into the depth halfword
 *           0x3E and adds the signed halfword argument 4 to work word 0x14. It
 *           then passes the updated coordinate words to sampleMapHeight; when
 *           work word 0x14 is negative and the returned depth exceeds the
 *           depth halfword plus 0x240, it resnaps that halfword to the answer
 *           plus 0x240. When work word 0x14 is non-positive, the old value it
 *           replaced was non-negative and the unsigned byte of argument 5 is
 *           not 0xFF, it stores whether argument 6 is non-zero into work byte
 *           0x2A and runs func_8014D8D4 with argument 5. Once work byte 0xA
 *           reads zero it either reloads that byte to 0x10 divided by
 *           workHandlerFactorTable[record byte 4] and decrements work byte 0xB, or runs
 *           func_8015C9CC and sets work byte 4 to 2; every path returns 1.
 *           The 0x28-byte frame keeps $ra, $s3, $s2, $s1 and $s0 across the
 *           calls.
 * @status partial
 * @match 78.33
 * @residual 94/120 instructions, 480 of 480 bytes; first difference at
 *           offset 4 where the work pointer is loaded before the s3 save,
 *           leaving the prologue, argument loads and work-pointer register
 *           different in 26 instructions.
 */
s32 advanceWorkCursorMotion(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s16 arg4,
                            s32 arg5, s32 arg6) {
  s32 oldWord;
  u8 mode5;
  u8 mode6;
  u16 depth;

  oldWord = *(s32 *)(D_1F800044 + 0x14);
  *(s32 *)(D_1F800044 + 0x34) =
      *(s32 *)(D_1F800044 + 0x34) + *(s32 *)(D_1F800044 + 0x0C);
  *(s32 *)(D_1F800044 + 0x38) =
      *(s32 *)(D_1F800044 + 0x38) + *(s32 *)(D_1F800044 + 0x10);
  D_1F800044[0x0A] = D_1F800044[0x0A] - 1;
  *(u16 *)(D_1F800044 + 0x3E) =
      *(u16 *)(D_1F800044 + 0x3E) + (*(s32 *)(D_1F800044 + 0x14) >> 8);
  *(s32 *)(D_1F800044 + 0x14) = oldWord + arg4;
  mode5 = (u8)arg5;
  mode6 = (u8)arg6;
  depth = (s16)sampleMapHeight(*(s32 *)(D_1F800044 + 0x34),
                             *(s32 *)(D_1F800044 + 0x38));
  if (*(s32 *)(D_1F800044 + 0x14) < 0) {
    if ((s16)depth > *(s16 *)(D_1F800044 + 0x3E) + 0x240) {
      *(s16 *)(D_1F800044 + 0x3E) = depth + 0x240;
    }
  }
  if (*(s32 *)(D_1F800044 + 0x14) <= 0 && oldWord >= 0 &&
      mode5 != 0xFFu) {
    D_1F800044[0x2A] = (mode6 != 0u);
    func_8014D8D4(mode5);
  }
  if (D_1F800044[0x0A] == 0u) {
    if (D_1F800044[0x0B] != 0u) {
      D_1F800044[0x0A] = (u8)(0x10 / workHandlerFactorTable[((u8 *)arg0)[4]]);
      D_1F800044[0x0B] = D_1F800044[0x0B] - 1;
    } else {
      func_8015C9CC();
      D_1F800044[4] = 2;
    }
  }
  return 1;
}
