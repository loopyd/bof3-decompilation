#include "bof3/bof3.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */
extern u8 g_ScenarioProgress; /* @source 0x80146864 @kind data */
extern s32 D_80143E6C; /* @source 0x80143E6C @kind data */
extern s32 D_801FE740; /* @source 0x801FE740 @kind data */

void func_801AFE18(void* arg0);
void renderCrossedTintQuad(void* arg0, void* arg1);
void func_801F9500(void* arg0, void* arg1);
void func_801F97CC(void* arg0, void* arg1);

/* @source 0x801F8D30
 * @behavior Per-frame work-state handler 23 of the overlay's 27-entry handler
 * table at 0x801FE57C: it advances the payload data cell D_801FE740 by the
 * arithmetic half of work word 0x20 and, when the result equals work word
 * 0x14, replaces it by its negation. It then fills a 0x20-byte projection
 * scratch through func_801AFE18 and branches on bit 0 of the shared main-RAM
 * word D_80143E6C (0x80143E6C): when set it calls renderCrossedTintQuad with the work
 * pointers 0x34 and 0x0C, adds 0x4000 to work word 0x34 or 0x38 depending on
 * bit 0 of work byte 6, calls func_801F9500 with the same two pointers and
 * subtracts 0x4000 from work word 0x34 or 0x38 on the same bit; when clear it
 * calls func_801F97CC with the work pointer at 0x34 and the payload data cell
 * D_801FE738. Finally, when the shared progress byte g_ScenarioProgress
 * (0x80146864) equals work byte 7 it increments the work state byte at offset
 * 1. It takes no arguments, returns nothing and its 0x38-byte frame keeps
 * $ra and the D_801FE740 address in $s0 across the calls plus the scratch.
 *
 * Evidence: the handler address is word 23 (0x801FE5D8) of the overlay work
 * state handler table at 0x801FE57C; the scratch buffer and pointer pair match
 * the exact sibling advanceWorkTripleRender (0x801F8BC4), the D_801FE740
 * data cell is the one storeNegatedTripleStep (0x801F8C78) seeded, and
 * the shared progress and flag cells are main-executable symbols outside this
 * payload.
 * Levers: the data lever is ineligible because the span opens on its own
 * prologue, closes on jr $ra and holds no data blob; the carve lever is
 * ineligible because 0x801F8D30 is one declared row ending at the next
 * declared entry 0x801F8EA8; the clone lever is ineligible because no
 * byte-identical twin exists.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceReflectedValueRender(void) {
  u8 scratch[0x20];
  s32* cell;

  cell = &D_801FE740;
  *cell += *(s32*)(scratchpadWorkPointer + 0x20) >> 1;
  if (*cell == *(s32*)(scratchpadWorkPointer + 0x14)) {
    *cell = -*cell;
  }
  func_801AFE18(scratch);
  if (D_80143E6C & 1) {
    renderCrossedTintQuad(scratchpadWorkPointer + 0x34,
                  scratchpadWorkPointer + 0x0C);
    if (!(scratchpadWorkPointer[6] & 1)) {
      *(s32*)(scratchpadWorkPointer + 0x34) += 0x4000;
    } else {
      *(s32*)(scratchpadWorkPointer + 0x38) += 0x4000;
    }
    func_801F9500(scratchpadWorkPointer + 0x34,
                  scratchpadWorkPointer + 0x0C);
    if (!(scratchpadWorkPointer[6] & 1)) {
      *(s32*)(scratchpadWorkPointer + 0x34) -= 0x4000;
    } else {
      *(s32*)(scratchpadWorkPointer + 0x38) -= 0x4000;
    }
  } else {
    func_801F97CC(scratchpadWorkPointer + 0x34, cell - 2);
  }
  if (g_ScenarioProgress == scratchpadWorkPointer[7]) {
    scratchpadWorkPointer[1]++;
  }
}
