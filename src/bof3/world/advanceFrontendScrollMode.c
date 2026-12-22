#include "bof3/bof3.h"

/* Shared sub-state/mode byte of the front-end state machine at 0x801448EC.
 * The original loads it with a signed byte load and switches on that value,
 * and the exact world siblings advanceFrontendMode and stateMatchedRowScript
 * bind it as the mode/sub-state byte of the same shared tuple.
 * @source 0x801448EC @kind data
 */
extern s8 fairyProgress;

/* Shared countdown halfword of the same front-end state tuple; the scroll
 * modes decrement it and publish the next mode when it reaches zero.
 * @source 0x801448EE @kind data
 */
extern u16 frontendCountdownState;

/* Shared state-entry byte of the front-end state tuple, cleared with the mode
 * byte by the two selector-request arms.
 * @source 0x801448EB @kind data
 */
extern u8 uiMode;

/* Shared scenario progress byte: the selector-request arms publish 0x20.
 * @source 0x80146867 @kind data
 */
extern u8 D_80146867;

/* Shared scroll request/completion word at 0x80149310; the two scroll modes
 * consume its 0x77FF and 0x63FF values in opposite directions.
 * @source 0x80149310 @kind data
 */
extern u32 D_80149310;

/* Shared view-origin mirror word pair.
 * @source 0x80149308 @kind data
 */
extern s32 renderPairXState;
/* @source 0x8014930C @kind data */
extern s32 D_8014930C;

/* Shared render-cell reference halfword stepped by 0x14 with each scroll.
 * @source 0x80149320 @kind data
 */
extern u16 cellRefXState;

/* Shared view-origin word stepped beside the mirror pair.
 * @source 0x80143F7C @kind data
 */
extern s32 viewOriginXState;

/* Halfword that receives the signed distance of the moved view pair.
 * @source 0x80143F86 @kind data
 */
extern u16 D_80143F86;

/* Shared first work-record position pair and its distance halfword.
 * @source 0x80147A8C @kind data
 */
extern s32 D_80147A8C;
/* @source 0x80147A90 @kind data */
extern s32 D_80147A90;
/* @source 0x80147A96 @kind data */
extern u16 workDistanceState;

/* Fixed-point distance helper of the main executable: answers the signed
 * halfword distance between the two 16.16 coordinates passed.
 * @source 0x8015477C
 */
extern s16 sampleMapHeight(s32 arg0, s32 arg1);

/* Shared view helper receiving the distance answer widened from its signed
 * halfword; only its address is established here.
 * @source 0x80154FD8
 */
extern void func_80154FD8(u32 arg0);

/* Shared view helper run after each scroll step; only its address is
 * established here.
 * @source 0x80154698
 */
extern void func_80154698(void);

/* Shared front selector request helper of the main executable. The exact
 * sibling dispatchEntryProgress declares the same four-argument form with a
 * seed, two context words and a kind byte; the generated undefined-funcs map
 * binds the address.
 * @source 0x8019FA28 @kind function
 */
extern void func_8019FA28(u16 selection_seed, u32 context_a, u32 context_b,
                          u8 context_kind);

/* @source 0x801F3460
 * @behavior Overlay front-end mode stepper reached from outside the payload,
 *           taking no arguments and returning nothing. It switches on the
 *           signed shared sub-state byte 0x801448EC. Mode 0 and mode 0xA first
 *           handle the shared scroll word 0x80149310: mode 0 consumes a 0x77FF
 *           request by rewriting the word as 0x63FF and adds 0x140000 (20.0 in
 *           16.16) to the view-origin mirror word 0x80149308, the view-origin
 *           word 0x80143F7C and the first work-record coordinate 0x80147A8C
 *           while adding 0x14 to the render-cell reference halfword 0x80149320;
 *           mode 0xA consumes a 0x63FF request symmetrically by rewriting the
 *           word as 0x77FF and subtracting 0x140000 and 0x14 from those cells.
 *           In both scroll modes the body refreshes the view distance halfword
 *           0x80143F86 through sampleMapHeight, passes that signed halfword to
 *           func_80154FD8, runs func_80154698 and refreshes the work-record
 *           distance halfword 0x80147A96, then decrements the countdown
 *           halfword 0x801448EE and stores 2 (mode 0) or 0xC (mode 0xA) into the
 *           mode byte when the countdown reaches zero. Mode 2 and mode 0xC
 *           store 0x20 into the scenario progress byte 0x80146867, clear the
 *           state-entry byte 0x801448EB and the mode byte, and request a front
 *           selection context through func_8019FA28 with kind 0x81: selection
 *           0xA7 with context words 0x280000 and 0x630000 in mode 2, and
 *           selection 0x94 with context words 0xA0000 and 0x190000 in mode
 *           0xC. Every other mode value returns untouched. The 0x20-byte frame
 *           keeps $ra, $s0 and $s1.
 *
 * Name evidence: 0x801448EC is the shared front-end mode/sub-state byte the
 * exact lifts advanceFrontendMode, stateMatchedRowScript and
 * dispatchEntryProgress step, and this body advances it through the two
 * scroll-consumption modes 0 and 0xA and the two selector-request modes 2 and
 * 0xC, so the name carries the front-end mode advancement and the scroll
 * work. The two scroll modes bind the same shared scroll word, view cells and
 * work-record distance cells the reviewed exact lift stepViewReferenceDistances
 * names.
 *
 * Shape evidence: the mode-0 and mode-0xA scroll cores transcribe the statement
 * order, pointer-local form and record-argument form of the exact sibling
 * stepViewReferenceDistances at 0x801F924C of emi/scenario/scena14/00; a payload
 * comparison of this span's 164 bytes at offset 0x8CC against that function's
 * offset 0x2668 measured all bytes equal, so that arm supplies the shape while
 * this span's own switch, frame, countdown tails and selector-request arms come
 * from its bytes and follow the exact world siblings stateMatchedRowScript and
 * dispatchEntryProgress. The 620-byte span opens on its own addiu sp prologue
 * and closes on jr ra inside its declared boundary, the target-wide
 * data-candidates report lists no candidate, and a payload scan of
 * out/binaries/emi/world03 finds no byte-identical twin, so the data, carve and
 * clone levers were declined.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceFrontendScrollMode(void) {
  s8* mode;
  s16 distance;

  mode = &fairyProgress;
  switch (*mode) {
  case 0:
    if (D_80149310 == 0x77FFu) {
      s32* origin = &renderPairXState;
      s32* view = &viewOriginXState;
      s32* record = &D_80147A8C;
      D_80149310 = 0x63FFu;
      *origin += 0x140000;
      cellRefXState = (u16)(cellRefXState + 0x14);
      *view += 0x140000;
      distance = sampleMapHeight(renderPairXState, D_8014930C);
      D_80143F86 = (u16)distance;
      func_80154FD8(distance);
      func_80154698();
      *record += 0x140000;
      workDistanceState = (u16)sampleMapHeight(*record, D_80147A90);
    }
    frontendCountdownState = (u16)(frontendCountdownState - 1);
    if (frontendCountdownState == 0) {
      *mode = 2;
    }
    break;
  case 2:
    D_80146867 = 0x20;
    uiMode = 0;
    *mode = 0;
    func_8019FA28(0xA7, 0x280000, 0x630000, 0x81);
    break;
  case 0xA:
    if (D_80149310 == 0x63FFu) {
      s32* origin = &renderPairXState;
      s32* view = &viewOriginXState;
      s32* record = &D_80147A8C;
      D_80149310 = 0x77FFu;
      *origin += -0x140000;
      cellRefXState = (u16)(cellRefXState - 0x14);
      *view += -0x140000;
      distance = sampleMapHeight(renderPairXState, D_8014930C);
      D_80143F86 = (u16)distance;
      func_80154FD8(distance);
      func_80154698();
      *record += -0x140000;
      workDistanceState = (u16)sampleMapHeight(*record, D_80147A90);
    }
    frontendCountdownState = (u16)(frontendCountdownState - 1);
    if (frontendCountdownState == 0) {
      *mode = 0xC;
    }
    break;
  case 0xC:
    D_80146867 = 0x20;
    uiMode = 0;
    *mode = 0;
    func_8019FA28(0x94, 0xA0000, 0x190000, 0x81);
    break;
  }
}
