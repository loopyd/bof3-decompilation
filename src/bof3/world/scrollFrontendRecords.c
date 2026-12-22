#include "bof3/bof3.h"

/* Shared scroll request/completion word at 0x80149310. The exact sibling
 * stepViewReferenceDistances (emi/scenario/scena14/00) consumes its 0x77FF
 * value and publishes 0x63FF, while the two scroll steps of this overlay read
 * the same pair in the opposite direction, so the role stays address-anchored
 * as the shared scroll word those reviewed records name.
 * @source 0x80149310 @kind data
 */
extern u32 D_80149310;

/* Shared view-origin mirror word pair. The first coordinate is stepped by the
 * scroll request and the second is passed unchanged to the distance helper.
 * @source 0x80149308 @kind data
 */
extern s32 renderPairXState;
/* @source 0x8014930C @kind data */
extern s32 D_8014930C;

/* Shared render-cell reference halfword: the original adds 0x14 with a
 * halfword read-modify-write.
 * @source 0x80149320 @kind data
 */
extern u16 cellRefXState;

/* Shared view-origin word the scroll request steps beside the mirror pair.
 * @source 0x80143F7C @kind data
 */
extern s32 viewOriginXState;

/* Halfword that receives the signed distance answer of the moved view pair.
 * @source 0x80143F86 @kind data
 */
extern u16 D_80143F86;

/* Front-end record table of the shared main-executable data segment: twenty
 * 0x74-byte rows based at 0x80143FC8. The row fields this body touches are the
 * occupancy byte at +0x00 (0x80143FC8), the handler selector byte at +0x05
 * (0x80143FCD), the position words at +0x34 (0x80143FFC) and +0x38
 * (0x80144000), and the distance halfword at +0x3E (0x80144006). The original
 * re-materialises each field base with its own `lui` and adds the scaled row
 * offset, so each address-derived column keeps its own symbol.
 * @source 0x80143FC8 @kind table
 */
extern u8 recordTable[];
/* @source 0x80143FCD @kind unknown */
extern u8 frontEntryHandlerState[];
/* @source 0x80143FFC @kind unknown */
extern u8 effectGridXCoordinates[];
/* @source 0x80144000 @kind unknown */
extern u8 effectGridYCoordinates[];
/* @source 0x80144006 @kind unknown */
extern u8 entryHeightThresholdTable[];

/* Shared first work-record position pair and its distance halfword; the tail
 * of this body steps the first coordinate and refreshes the distance exactly
 * as the exact sibling stepViewReferenceDistances does.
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

/* Shared view helper: receives the distance answer widened from its signed
 * halfword. Only its address is established here.
 * @source 0x80154FD8
 */
extern void func_80154FD8(u32 arg0);

/* Shared view helper run after each scroll step; only its address is
 * established here.
 * @source 0x80154698
 */
extern void func_80154698(void);

/* @source 0x801F32D4
 * @behavior Overlay scroll step reached from outside the payload, taking no
 *           arguments and returning nothing. While the shared scroll word
 *           0x80149310 reads 0x63FF it consumes that request by rewriting the
 *           word as 0x77FF, subtracts 0x140000 (20.0 in 16.16) from the
 *           shared view-origin mirror word 0x80149308 and the view-origin word
 *           0x80143F7C, subtracts 0x14 (20 cells) from the render-cell
 *           reference halfword 0x80149320, stores the signed halfword distance
 *           sampleMapHeight answers for the moved 0x80149308/0x8014930C pair
 *           into 0x80143F86, hands that distance to the shared view helper
 *           func_80154FD8 and runs func_80154698. It then walks the twenty
 *           0x74-byte front-end records of 0x80143FC8: for every row whose
 *           occupancy byte at +0x00 has bit 0 set and whose handler selector at
 *           +0x05 reads 0x37 it subtracts 0x140000 from the row word at +0x34
 *           (0x80143FFC) and stores the distance of the row words at
 *           +0x34/+0x38 into the row halfword at +0x3E (0x80144006). After the
 *           scan it subtracts 0x140000 from the first shared work-record
 *           coordinate 0x80147A8C and stores the distance of the pair
 *           0x80147A8C/0x80147A90 into 0x80147A96. A scroll word other than
 *           0x63FF leaves every cell untouched. The 0x20-byte frame keeps $ra,
 *           $s0, $s1 and $s2.
 *
 * Name evidence: 0x80149310 is the shared scroll word the reviewed exact lift
 * stepViewReferenceDistances names and its own comment records this overlay's
 * step reading it, the 0x74-byte rows at 0x80143FC8 are the shared front-end
 * record table whose byte 5 selector the exact lifts seedFrontEndSelector and
 * claimQueueFlagLower bind to handler 0x37, and this body consumes the 0x63FF
 * scroll request while shifting those front-end records with the view, so the
 * name states the scroll operation and its record target.
 *
 * Shape evidence: the scroll block and the work-record tail transcribe the
 * statement order, pointer-local form and record-argument form of the exact
 * sibling stepViewReferenceDistances at 0x801F924C of emi/scenario/scena14/00,
 * whose own state-0 core measured byte-identical (164 bytes) to the arm of
 * this overlay's 0x801F3460 at offset 0x8CC; this span's own 0x63FF/0x77FF
 * tokens and -0x140000 direction come from its bytes, and the record-table
 * field forms follow the exact lifts findRecordIndex and claimRecordDistance.
 * The 396-byte span opens on its own addiu sp prologue and closes on jr ra
 * inside its declared boundary, the target-wide data-candidates report lists
 * no candidate, and a payload scan of out/binaries/emi/world03 finds no
 * byte-identical twin, so the data, carve and clone levers were declined.
 * @status exact
 * @match 100.00
 * @residual none
 */
void scrollFrontendRecords(void) {
  s32 x;
  s32 y;
  s16 distance;
  u32 row;
  u8 i;

  i = 0;
  if (D_80149310 == 0x63FFu) {
    s32* origin = &renderPairXState;
    s32* view = &viewOriginXState;
    s32* record;

    D_80149310 = 0x77FFu;
    *origin += -0x140000;
    cellRefXState = (u16)(cellRefXState - 0x14);
    *view += -0x140000;
    distance = sampleMapHeight(renderPairXState, D_8014930C);
    D_80143F86 = (u16)distance;
    func_80154FD8(distance);
    func_80154698();
    for (; i < 20; i++) {
      row = (u32)i * 0x74u;
      if ((recordTable[row] & 1) && frontEntryHandlerState[row] == 0x37u) {
        x = *(s32*)(effectGridXCoordinates + row);
        y = *(s32*)(effectGridYCoordinates + row);
        x += -0x140000;
        *(s32*)(effectGridXCoordinates + row) = x;
        *(s16*)(entryHeightThresholdTable + row) = sampleMapHeight(x, y);
      }
    }
    record = &D_80147A8C;
    *record += -0x140000;
    workDistanceState = (u16)sampleMapHeight(*record, D_80147A90);
  }
}
