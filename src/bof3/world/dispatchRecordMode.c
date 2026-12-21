#include "bof3/bof3.h"

/* Progress byte of the shared state-entry tuple 0x801448EB..0x801448ED, which
 * the sibling world handlers of this family write with one `sb` per arm.
 * @source 0x801448EB @kind data
 */
extern u8 uiMode;
/* @source 0x801448EC @kind data */
extern u8 fairyProgress;

/* Five-byte marker-run records of this payload at 0x801F4D94. The mode-code
 * arm hands the first record and its next record 0x05 bytes later to the run
 * emitter queueMarkerRun.
 * @source 0x801F4D94 @kind data
 */
extern u8 D_801F4D94[];

/* Shared front-end helpers of the main executable, outside this payload; this
 * target's generated undefined_funcs_auto.txt binds their addresses, so the raw
 * names stay and no map row is owed. */
void startFrontendSession(void); /* @source 0x8015C088 */
void func_801C16B8(void);

/* In-payload run emitter of this target at 0x801F4300. */
void queueMarkerRun(u8* record, u8 mode);

/* @source 0x801F4230
 * @behavior Overlay handler that switches on the unsigned halfword at offset
 *           0x7C of its first argument. Value 0xC000 queues the two marker runs
 *           at 0x801F4D94 and 0x801F4D94 + 5 with mode 0 through the local run
 *           emitter. Value 0xC001 runs the shared front-end startup helper
 *           0x8015C088 and the shared reinitializer 0x801C16B8, stores 0x34
 *           into the shared progress byte uiMode and zeroes the shared
 *           state byte fairyProgress. Value 0xC002 runs the same startup helper,
 *           stores 0x34 into uiMode and 0x0A into fairyProgress. Every other
 *           value returns untouched. No image word of this target holds this
 *           address and no jal in the payload targets it, so the body is
 *           reached by the overlay loader; the argument role stays structural.
 *           Its 0x18-byte frame keeps ra and s0, which holds the run record
 *           base in the 0xC000 arm.
 *
 * Naming evidence: the argument is read only through the halfword field at
 *   +0x7C, whose three values 0xC000, 0xC001 and 0xC002 select distinct state
 *   transitions, and two of those arms write the shared progress tuple bytes
 *   0x801448EB and 0x801448EC that the family lifts statePackedWindowMatch and
 *   runFrontEndStartup name as that tuple. The body is therefore the record
 *   mode-code dispatcher of this overlay, and the leading dispatch category
 *   mirrors the dispatchEntryMode family.
 *
 * Shape evidence: the switch form, the shared progress tuple stores and the
 *   front-end startup helper call follow this span own original bytes; one
 *   payload scan over out/binaries found these 208 bytes at offset 0x1630 in
 *   this payload alone, so no byte-identical twin exists to clone.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchRecordMode(
    u8* record) {
  switch (FIELD_REF(u16, record, 0x7C)) {
  case 0xC000:
    queueMarkerRun(D_801F4D94, 0);
    queueMarkerRun(D_801F4D94 + 5, 0);
    break;
  case 0xC001:
    startFrontendSession();
    func_801C16B8();
    uiMode = 0x34;
    fairyProgress = 0;
    break;
  case 0xC002:
    startFrontendSession();
    uiMode = 0x34;
    fairyProgress = 0xA;
    break;
  }
}
