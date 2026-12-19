#include "bof3/bof3.h"

extern u8 g_ScenarioProgress; /* @source 0x80146864 @kind data */
extern u8 D_80143BB0; /* @source 0x80143BB0 @kind data */
extern u8 D_80146874; /* @source 0x80146874 @kind data */
extern u8 D_80146875; /* @source 0x80146875 @kind data */
extern u8 D_80146871; /* @source 0x80146871 @kind data */
extern u8 D_80144EF8; /* @source 0x80144EF8 @kind data */
extern u8 exeFlagBank; /* @source 0x80144F28 @kind data */
extern u16 D_80143C40; /* @source 0x80143C40 @kind data */
extern s16 D_801492D8; /* @source 0x801492D8 @kind data */
extern s16 D_801492DA; /* @source 0x801492DA @kind data */
extern u8 D_80145029; /* @source 0x80145029 @kind data */
extern u8 D_8014504B; /* @source 0x8014504B @kind data */
extern u16 D_80144F54; /* @source 0x80144F54 @kind data */
extern u8 D_80143F1F; /* @source 0x80143F1F @kind data */
extern u8 D_80143F1E; /* @source 0x80143F1E @kind data */
extern u8 D_80143F1D; /* @source 0x80143F1D @kind data */
extern u8 recordTable[]; /* @source 0x80143FC8 @kind table */
extern u8 D_801FE748; /* @source 0x801FE748 @kind data */
extern u8 D_8014504A; /* @source 0x8014504A @kind data */

void func_8015B580(u32 arg0, s32 arg1);
void func_8015B5A8(u32 arg0, s32 arg1);
void func_8019FA28(u16 selection_seed, u32 context_a, u32 context_b, u8 context_kind);
void func_80150224(s32 action_id);
void func_8015C058(void);
void func_801BE1B0(u32 arg0);
void func_801647C4(u16 arg0, u16 arg1, s32 arg2);
void claimSignedVectorRecord(u32 arg0, s16 arg1, s16 arg2, s32 arg3, u8 arg4, u32 arg5);

/* @source 0x801FA9DC
 * @behavior Primary-state handler of this overlay: the dispatcher
 * callProgressHandler5 runs it as entry 1 of the seven-word handler table at
 * 0x801FE678, and it steps the shared secondary sub-state byte D_80146875
 * through this overlay's entry chain, selecting the arm from the 26-slot jump
 * table the payload keeps at 0x801F6C04. Every arm that does work returns
 * untouched while the phase byte D_80143BB0 still reads 2, except the shared
 * reset arms that clear the state tuple. Sub-state 0 clears the progress byte
 * through func_801BE1B0(1) and advances to 1; sub-state 1 waits for progress 1,
 * sets flag bit 1 of the shared bank at D_80144EF8, requests the selector
 * context func_8019FA28(0xBD, 0x10000000, 0x14000000, 2), publishes 2 in
 * D_8014504B, clears D_80144F54, copies D_80145029 into D_80143F1F and sets
 * bit 0 of D_80146871; sub-state 2 starts action 0x12 once the gate halfword
 * D_80143C40 is clear; sub-states 3 and 5 hand action 0x13, the shared
 * position pair D_801492D8/D_801492DA, the step -0x200 or 0x400, 0x20 and 0 to
 * the overlay move helper claimSignedVectorRecord, or hand 0x98 and 0x28 or
 * 0x38 to func_801647C4 while the phase byte reads 2; sub-states 4 and 6 start
 * action 0x13 and 0x14 unless the record the payload byte D_801FE748 selects in
 * the 0x74-byte-stride table recordTable has bit 0 set; sub-state 7 runs
 * func_8015C058, sets flag bit 1 of the shared bank at D_80144EF8 through
 * func_8015B5A8, requests selector context 0x82 and clears the state tuple and
 * bit 0 of D_80146871; sub-states 20 and 25 share one arm that either runs
 * func_8015B5A8 with flag 0x77 of exeFlagBank and requests selector context
 * 0x83 or sets flags 2 and 3 of the shared bank at D_80144EF8, requests selector
 * context 0x84 and publishes 0xFF in D_80143F1E, and both finish by setting flag
 * 0x8A of exeFlagBank, publishing 0xFF in D_80143F1D and D_80143F1F, clearing
 * D_80146874 and D_80146875 and clearing bit 0 of D_80146871. The body takes no
 * arguments, returns nothing and its 0x20-byte frame keeps $ra at the top and
 * $s0 for the shared bank address across the paired flag calls. The jump table
 * is placed by this target's matching section-placement row for the .rodata
 * section at 0x801F6C04.
 * @status exact
 * @match 100.00
 * @residual none
 */
void statePrimary1ChainSteps(void) {
  u8* front;
  u8 flag;
  u8 copied;
  u8* state;
  u8 bits;

  switch (D_80146875) {
  case 0:
    if (D_80143BB0 == 2) {
      return;
    }
    g_ScenarioProgress = 0;
    func_801BE1B0(1);
    D_80146875 = 1;
    return;
  case 1:
    if (g_ScenarioProgress != 1) {
      return;
    }
    func_8015B580((u32)&D_80144EF8, 1);
    func_8019FA28(0xBD, 0x10000000, 0x14000000, 2);
    front = &D_80146871;
    copied = D_80145029;
    flag = *front;
    D_8014504B = 2;
    D_80144F54 = 0;
    D_80146875 = 2;
    D_80143F1F = copied;
    *front = flag | 1;
    return;
  case 2:
    if (D_80143C40 != 0) {
      return;
    }
    func_80150224(0x12);
    D_80143BB0 = 2;
    D_80146875 = 3;
    return;
  case 3:
    if (D_80143BB0 != 2) {
      claimSignedVectorRecord(0x13, D_801492D8, D_801492DA, -0x200, 0x20, 0);
      D_80146875 = 4;
      return;
    }
    func_801647C4(0x98, 0x28, 0);
    return;
  case 4:
    if ((recordTable[(u32)D_801FE748 * 0x74u] & 1) != 0) {
      return;
    }
    func_80150224(0x13);
    D_80143BB0 = 2;
    D_80146875 = 5;
    return;
  case 5:
    if (D_80143BB0 != 2) {
      claimSignedVectorRecord(0x13, D_801492D8, D_801492DA, 0x400, 0x20, 0);
      D_80146875 = 6;
      return;
    }
    func_801647C4(0x98, 0x38, 0);
    return;
  case 6:
    if ((recordTable[(u32)D_801FE748 * 0x74u] & 1) != 0) {
      return;
    }
    func_80150224(0x14);
    D_80143BB0 = 2;
    D_80146875 = 7;
    return;
  case 7:
    if (D_80143BB0 != 2) {
      func_8015C058();
      func_8015B5A8((u32)&D_80144EF8, 1);
      func_8019FA28(0xC1, 0x1A8000, 0x1C0000, 0x82);
      state = &D_80146871;
      bits = *state;
      D_80146874 = 0;
      D_80146875 = 0;
      *state = bits & 0xFE;
      return;
    }
    func_801647C4(0x98, 0x10, 0);
    return;
  case 20:
  case 25:
    if (D_80143BB0 == 2) {
      return;
    }
    if (D_80146875 == 20) {
      func_8015B5A8((u32)&exeFlagBank, 0x77);
      D_8014504A = 0;
      func_8019FA28(0xC1, 0x1A8000, 0x1C0000, 0x83);
    } else {
      func_8015B580((u32)&D_80144EF8, 2);
      func_8015B580((u32)&D_80144EF8, 3);
      func_8019FA28(0xC1, 0x1A8000, 0x1C0000, 0x84);
      D_80143F1E = 0xFF;
    }
    func_8015B580((u32)&exeFlagBank, 0x8A);
    D_80143F1D = 0xFF;
    D_80143F1F = 0xFF;
    D_80146874 = 0;
    D_80146875 = 0;
    D_80146871 &= 0xFE;
  }
}
