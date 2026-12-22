#include "bof3/bof3.h"

/* Shared front-end state-entry progress byte of the main executable. The
 * dispatch reads it with lb, so it is declared signed here; the state stores
 * go through the one address taken into a local pointer. */
extern s8 fairyProgress; /* @source 0x801448EC @kind data */

/* Shared state-entry selector byte cleared together with the progress byte by
 * the two release arms. */
extern u8 uiMode; /* @source 0x801448EB @kind data */

/* Shared halfword countdown the four arms tick; at zero the guard arms reload
 * 0x0F. */
extern u16 frontendCountdownState; /* @source 0x801448EE @kind data */

/* Shared status byte the guard arms set to 0x1C when the countdown expires. */
extern u8 D_80146867; /* @source 0x80146867 @kind data */

/* Shared toggle word: the guard arms move it between 0x4400 and 0x6200 and
 * between 0x6C00 and 0x4E00. */
extern u32 renderScrollYState; /* @source 0x80149314 @kind unknown */

/* Shared halfword shifted by 0x1E together with the three rebased words. */
extern u16 cellRefYState; /* @source 0x80149322 @kind unknown */

/* The three shared words rebased by 0x1E0000 in the guard arms; each access
 * needs its own pointer local so the compiler keeps the base in a register and
 * fills the call delay slot. */
extern s32 D_8014930C; /* @source 0x8014930C @kind unknown */
extern s32 D_80147A90; /* @source 0x80147A90 @kind unknown */
extern s32 D_80143F80; /* @source 0x80143F80 @kind unknown */

/* Shared main-executable helpers outside this payload: the view rebase call
 * and the front selector context request. */
extern void func_80154698(void); /* @source 0x80154698 */
extern void func_8019FA28(u16 selection_seed, u32 context_a, u32 context_b,
                          u8 context_kind); /* @source 0x8019FA28 @kind function */

/* @source 0x801F2C04
 * @behavior Four-state overlay front-end sequence keyed by the shared
 *           state-entry progress byte fairyProgress, read once as a signed byte
 *           through an address local kept in $s0 for the state store. State 0,
 *           when the shared word renderScrollYState reads 0x4400, stores 0x6200 into
 *           it, subtracts 0x1E from the halfword cellRefYState and rebases the
 *           shared words D_8014930C, D_80147A90 and D_80143F80 by -0x1E0000
 *           through one pointer local each before calling func_80154698; state
 *           0 then counts the halfword frontendCountdownState down and, at zero, stores
 *           0x1C into D_80146867, reloads 0x0F into frontendCountdownState and advances
 *           the progress byte to 1. State 1 counts frontendCountdownState down and, at
 *           zero, requests front selector context 0xAD with 0x120000,
 *           0x460000 and kind 0x81 through func_8019FA28 before clearing
 *           uiMode and the progress byte. State 10 repeats the state 0
 *           shape on the pair 0x6C00/0x4E00 with +0x1E and +0x1E0000 and
 *           advances to 11; state 11 repeats the state 1 shape with context
 *           words 0x310000, 0x600000 and kind 0x82. Any other progress value
 *           returns untouched. Takes no arguments and returns nothing; the
 *           0x18-byte frame saves $ra at 0x14 and $s0 at 0x10. No jal in this
 *           payload reaches this body and no pointer word names its address,
 *           so the dispatch that selects it stays outside the payload.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateFrontendOffsetSequence(void) {
  s8* state;

  state = &fairyProgress;
  switch (*state) {
  case 0:
    if (renderScrollYState == 0x4400u) {
      s32* word0;
      s32* word1;
      s32* word2;

      renderScrollYState = 0x6200u;
      word0 = &D_8014930C;
      word1 = &D_80147A90;
      word2 = &D_80143F80;
      cellRefYState = (u16)(cellRefYState - 0x1Eu);
      *word0 += -0x1E0000;
      *word1 += -0x1E0000;
      *word2 += -0x1E0000;
      func_80154698();
    }
    if (--frontendCountdownState != 0) {
      break;
    }
    D_80146867 = 0x1C;
    frontendCountdownState = 0x0F;
    *state = 1;
    break;
  case 1:
    if (--frontendCountdownState != 0) {
      break;
    }
    func_8019FA28(0xAD, 0x120000, 0x460000, 0x81);
    uiMode = 0;
    *state = 0;
    break;
  case 10:
    if (renderScrollYState == 0x6C00u) {
      s32* word0;
      s32* word1;
      s32* word2;

      renderScrollYState = 0x4E00u;
      word0 = &D_8014930C;
      word1 = &D_80147A90;
      word2 = &D_80143F80;
      cellRefYState = (u16)(cellRefYState + 0x1Eu);
      *word0 += 0x1E0000;
      *word1 += 0x1E0000;
      *word2 += 0x1E0000;
      func_80154698();
    }
    if (--frontendCountdownState != 0) {
      break;
    }
    D_80146867 = 0x1C;
    frontendCountdownState = 0x0F;
    *state = 11;
    break;
  case 11:
    if (--frontendCountdownState != 0) {
      break;
    }
    func_8019FA28(0xAD, 0x310000, 0x600000, 0x82);
    uiMode = 0;
    *state = 0;
    break;
  }
}
