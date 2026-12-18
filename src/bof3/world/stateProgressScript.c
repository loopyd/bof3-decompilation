#include "bof3/bof3.h"

/* Shared progress halfword of the state-entry tuple 0x801448EB..0x801448ED,
 * the countdown the countdown arms of this body decrement and reload. This
 * target's generated undefined-syms map binds the address through the
 * neighbouring lifts and the remaining asm, so no target-map row is added.
 * @source 0x801448EE @kind data
 */
extern u16 D_801448EE;

/* Shared progress byte of the same state-entry tuple.
 * @source 0x801448EB @kind data
 */
extern u8 D_801448EB;

/* Shared state byte the whole front-end script family switches on; the original
 * reads it with a signed `lb` and dispatches through the leading table data of
 * this payload at 0x801F2C18.
 * @source 0x801448EC @kind data
 */
extern s8 D_801448EC;

/* Shared phase byte of the 0x80143BB0 pair the family arms transitions on.
 * @source 0x80143BB0 @kind data
 */
extern u8 D_80143BB0;

/* Shared mode halfword whose low three bits this body sets on the 0x0B arm and
 * clears on the 0x14 arm.
 * @source 0x80146258 @kind data
 */
extern u16 D_80146258;

/* Shared main-RAM flag bank of the main executable, used only as the base
 * argument of the shared flag helpers below.
 * @source 0x80144F28 @kind data
 */
extern u8 D_80144F28;

/* Shared status halfword whose bit 0x80 the 0x10 arm raises.
 * @source 0x801490A4 @kind data
 */
extern u16 D_801490A4;

/* Shared word pair the 0x0F arm copies from the 0x140-byte record at
 * 0x80145EC4/0x80145EC8 into 0x80149308/0x8014930C.
 * @source 0x80145EC4 @kind data
 */
extern u32 D_80145EC4;
/* @source 0x80145EC8 @kind data */
extern u32 D_80145EC8;
/* @source 0x80149308 @kind data */
extern u32 D_80149308;
/* @source 0x8014930C @kind data */
extern u32 D_8014930C;

/* Shared gate byte the 0x10 arm tests before it raises the status bit.
 * @source 0x80149332 @kind data
 */
extern u8 D_80149332;

/* Shared state byte the 0x32 arm sets to 1.
 * @source 0x8014933B @kind data
 */
extern u8 D_8014933B;

/* Shared pad halfword the 0x0C arm tests after its countdown is below 0x1C2.
 * @source 0x80145AA8 @kind data
 */
extern u16 D_80145AA8;

/* Shared scenario progress byte the 0x0E and 0x32 arms gate on and the 0x33
 * arm increments. The composed shared symbol map of this target already binds
 * the name, so no target-map row is added here.
 * @source 0x80146864 @kind data
 */
extern u8 g_ScenarioProgress;

/* Five-byte marker-run records of this payload that the flag arms queue with
 * mode 0 after their pair of flag-helper calls.
 * @source 0x801F4D9E @kind data */
extern u8 D_801F4D9E[];
/* @source 0x801F4DA8 @kind data */
extern u8 D_801F4DA8[];
/* @source 0x801F4DB2 @kind data */
extern u8 D_801F4DB2[];

/* Shared front-end and flag helpers of the main executable, outside this
 * payload; this target's generated undefined_funcs_auto.txt binds their
 * addresses, so the raw names stay and no map row is owed. */
void func_8015C058(void);
void func_801BE1B0(u32 arg0);
void func_80150224(s32 action_id);
void func_8015B580(u32 arg0, s32 arg1);
s32 func_8015B5D4(u32 arg0, s32 arg1);
void func_801C601C(u32 arg0);

/* In-payload run emitter of this target at 0x801F4300. */
void queueMarkerRun(u8* record, u8 mode);

/* @source 0x801F3D28
 * @behavior Front-end progress script of this overlay: it switches on the signed
 *           shared state byte D_801448EC, guarded by an unsigned `sltiu` bound
 *           of 0x34 so negative values return untouched, and its jump table is
 *           the leading table data of the payload at 0x801F2C18. State 0 runs
 *           the front-end release helper 0x8015C058 and the shared request
 *           0x801BE1B0 with 5 whenever the phase byte D_80143BB0 does not read
 *           2, then clears D_801448EB and D_801448EC. State 0x0A requests 3
 *           through 0x80150224, stores 2 into D_80143BB0, clears the countdown
 *           halfword D_801448EE, stores 0x0B into D_801448EC and raises bits 0
 *           to 2 of the mode halfword D_80146258. State 0x0B stores 0x0C into
 *           D_801448EC while D_80143BB0 does not read 2. State 0x0C increments
 *           the countdown halfword and, while that halfword stays below 0x1C2,
 *           stores 0x14 into D_801448EC when the pad halfword D_80145AA8 reads
 *           nonzero; once it reaches 0x1C2 it stores 0x0D instead. State 0x0D
 *           requests 4 through 0x80150224, stores 2 into D_80143BB0, runs
 *           0x801C601C with 2 and stores 0x0E, all while D_80143BB0 does not
 *           read 2. State 0x0E, while g_ScenarioProgress reads 1, clears flag
 *           0x7A through 0x8015B580, queues the marker runs at 0x801F4D9E and
 *           0x801F4D9E + 5 with mode 0, stores 0x3C into the countdown and
 *           0x0F into D_801448EC. State 0x0F decrements the countdown and, at
 *           zero, stores 0x10 into D_801448EC and copies the shared words
 *           0x80145EC4 and 0x80145EC8 into 0x80149308 and 0x8014930C. State 0x10,
 *           while the gate byte D_80149332 reads zero, stores 0x14 into
 *           D_801448EC and raises bit 0x80 of the status halfword 0x801490A4.
 *           State 0x14 runs the release helper 0x8015C058, clears D_801448EB and
 *           D_801448EC and clears bits 0 to 2 of the mode halfword. State 0x1E
 *           tests flag 0x7B through 0x8015B5D4: when the flag is clear it asks
 *           0x8015B580 for the same flag, queues the runs at 0x801F4DA8 and
 *           0x801F4DA8 + 5 with mode 0, stores 0x3C into the countdown and
 *           0x1F into the state byte, otherwise it stores 0x14. States 0x1F and
 *           0x29 decrement the countdown and store 0x14 into the state byte at
 *           zero. State 0x28 mirrors state 0x1E against flag 0x7C with the runs
 *           at 0x801F4DB2, the same 0x3C countdown and state 0x29, and the same
 *           0x14 fallback. State 0x32, while g_ScenarioProgress reads 1, stores
 *           1 into D_8014933B, 0x3C into the countdown and 0x33 into the state
 *           byte. State 0x33 decrements the countdown and, at zero, clears
 *           D_801448EB and D_801448EC and increments g_ScenarioProgress. Every
 *           other value returns untouched. No image word of this target holds
 *           this address and no jal in the payload targets it, so the body is
 *           reached by the overlay loader and takes no arguments; its
 *           0x18-byte frame holds ra and s0 only.
 *
 * Naming evidence: 0x801448EC and 0x801448EE are the shared state-entry tuple
 *   bytes the front-end family lifts dispatchEntryMode, statePackedWindowMatch
 *   and runFrontEndStartup step, the flags and helpers 0x8015B5D4, 0x8015B580,
 *   0x8015C058 and 0x80150224 are the shared front-end services that family
 *   names, and the 0x34-entry switch is the leading table disassembly of this
 *   payload. The body is the overlay's own front-end progress script, and its
 *   jump table sits at 0x801F2C18, where the payload's leading table data holds
 *   the 52 words.
 *
 * Shape evidence: the switch form and the shared progress tuple follow the
 *   exact lift dispatchEntryMode (0x801F3C24 of emi/world03/area148/13) of the
 *   same family, whose switch dispatches on the same signed state byte through
 *   a `[[matching.section_placements]]` row for its leading `.rodata` table.
 *   One payload scan over out/binaries found these 1072 bytes at offset 0x1128
 *   in this payload alone, so no byte-identical twin exists to clone.
 *
 * Representation: the countdown halfword 0x801448EE, the phase byte
 *   0x80143BB0 and the progress byte g_ScenarioProgress are read and written
 *   through pointer locals in the arms that modify them, the spelling the
 *   family lifts callSharedModeTable and dispatchEntryMode2 use, because a
 *   plain scalar extern folds the address into the load and store immediates
 *   instead of materialising one base with `lui` plus `addiu`. The 0x10 arm
 *   declares its status pointer inside the guarded block rather than beside the
 *   case label, which is what leaves the constant in $a0 and the pointer in
 *   $v0, and the 0x1F and 0x29 arms carry two separate though identical countdown
 *   blocks so the compiler folds them after the 0x28 arm rather than after the
 *   0x1E arm. A first seed with plain scalars measured 269 instructions at 1076
 *   bytes against the original 268 at 1072, with every difference inside the
 *   countdown, phase, status and progress arms; a second seed that still held
 *   the status pointer outside its guard and shared one 0x1F and 0x29 block
 *   measured 269 at 1076 with the countdown merge placed ahead of the 0x28 arm.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateProgressScript(
    void) {
  switch (D_801448EC) {
  case 0:
    if (D_80143BB0 != 2) {
      func_8015C058();
      func_801BE1B0(5);
      D_801448EB = 0;
      D_801448EC = 0;
    }
    break;
  case 10:
    func_80150224(3);
    D_80143BB0 = 2;
    D_801448EE = 0;
    D_801448EC = 0xB;
    D_80146258 |= 7;
    break;
  case 11:
    if (D_80143BB0 != 2) {
      D_801448EC = 0xC;
    }
    break;
  case 12:
    {
      u16* countdown = &D_801448EE;

      *countdown = *countdown + 1;
      if (*countdown < 0x1C2) {
        if (D_80145AA8 != 0) {
          D_801448EC = 0x14;
        }
      } else {
        D_801448EC = 0xD;
      }
    }
    break;
  case 13:
    {
      u8* phase = &D_80143BB0;

      if (*phase != 2) {
        func_80150224(4);
        *phase = 2;
        func_801C601C(2);
        D_801448EC = 0xE;
      }
    }
    break;
  case 14:
    if (g_ScenarioProgress == 1) {
      func_8015B580((u32)&D_80144F28, 0x7A);
      queueMarkerRun(D_801F4D9E, 0);
      queueMarkerRun(D_801F4D9E + 5, 0);
      D_801448EE = 0x3C;
      D_801448EC = 0xF;
    }
    break;
  case 15:
    {
      u16* countdown = &D_801448EE;

      *countdown = *countdown - 1;
      if (*countdown == 0) {
        D_801448EC = 0x10;
        D_80149308 = D_80145EC4;
        D_8014930C = D_80145EC8;
      }
    }
    break;
  case 16:
    if (D_80149332 == 0) {
      u16* status = &D_801490A4;

      D_801448EC = 0x14;
      *status |= 0x80;
    }
    break;
  case 20:
    func_8015C058();
    D_801448EB = 0;
    D_801448EC = 0;
    D_80146258 &= 0xFFF8;
    break;
  case 30:
    if (func_8015B5D4((u32)&D_80144F28, 0x7B) == 0) {
      func_8015B580((u32)&D_80144F28, 0x7B);
      queueMarkerRun(D_801F4DA8, 0);
      queueMarkerRun(D_801F4DA8 + 5, 0);
      D_801448EE = 0x3C;
      D_801448EC = 0x1F;
    } else {
      D_801448EC = 0x14;
    }
    break;
  case 31:
    {
      u16* countdown = &D_801448EE;

      *countdown = *countdown - 1;
      if (*countdown == 0) {
        D_801448EC = 0x14;
      }
    }
    break;
  case 40:
    if (func_8015B5D4((u32)&D_80144F28, 0x7C) == 0) {
      func_8015B580((u32)&D_80144F28, 0x7C);
      queueMarkerRun(D_801F4DB2, 0);
      queueMarkerRun(D_801F4DB2 + 5, 0);
      D_801448EE = 0x3C;
      D_801448EC = 0x29;
    } else {
      D_801448EC = 0x14;
    }
    break;
  case 41:
    {
      u16* countdown = &D_801448EE;

      *countdown = *countdown - 1;
      if (*countdown == 0) {
        D_801448EC = 0x14;
      }
    }
    break;
  case 50:
    if (g_ScenarioProgress == 1) {
      D_8014933B = 1;
      D_801448EE = 0x3C;
      D_801448EC = 0x33;
    }
    break;
  case 51:
    {
      u16* countdown = &D_801448EE;

      *countdown = *countdown - 1;
      if (*countdown == 0) {
        u8* progress = &g_ScenarioProgress;

        D_801448EB = 0;
        D_801448EC = 0;
        *progress = *progress + 1;
      }
    }
    break;
  }
}
