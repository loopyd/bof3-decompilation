#include "bof3/bof3.h"
#include "gpu/prim.h"

extern u8 D_801F68A0;
extern u8 D_801F689C;
extern u8 shadeCycleTable[];

/* Shared scenario progress byte the world overlays branch on. */
extern u8 g_ScenarioProgress; /* @source 0x80146864 */

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes. */
extern void stateClearWorkHead(void); /* @source 0x80196070 @kind function */

/* @source 0x801F3148
 * @behavior Overlay shade pass, entry 1 of the two-entry handler run at
 *           0x801F4DFC that the dispatcher 0x801F30C8 indexes with work record
 *           byte 1. It post-increments work byte 9 and, on every call whose
 *           pre-increment value has reached 0x10, re-seeds the payload shade
 *           byte 0x801F68A0 with the byte at 0x801F4DF0 indexed by the selector
 *           0x801F689C, clears work byte 9 and clamps that selector from its
 *           post-increment value back to zero. Every call also opens the shared
 *           primitive cursor g_PrimCursor as a draw-mode packet through
 *           SetDrawMode with dfe 0, dtd 1 and the texture page
 *           GetTPage(2, 2, 0x140, 0x140), reserves 0xC bytes at ordering index
 *           6 through GpuAppendPrim, and stamps a 0x24-byte POLY_G4 on the
 *           cursor with SetPolyG4. The quad spans (0, 0) to (0x140, 0x140),
 *           fills the red byte of all four vertices with the payload shade
 *           0x801F68A0 and clears green and blue, so each call re-queues a
 *           semi-transparent 320-by-320 red wash; SetSemiTrans on the cursor
 *           followed by GpuAppendPrim(2, 0x24) closes the pass. It then reads
 *           the shared scenario progress byte 0x80146864 and, when it reads 4,
 *           calls the shared work-state reset helper 0x80196070. Takes no
 *           argument, returns nothing, and its 0x20-byte frame keeps $ra at
 *           0x1C and $s0 at 0x18 across the calls.
 *
 *           Evidence from the original bytes at 0x801F3148: the first 0x148
 *           bytes are word-identical to the exact sibling toggleShadeExpiryShade
 *           at 0x801F2F6C (lui/lw of the 0x1F800044 pointer cell, lbu 0x9,
 *           addiu 1, sltiu 0x10, bnez with the post-increment sb in its delay
 *           slot; lbu 0x801F689C feeding addu of %lo(shadeCycleTable); sb $zero,0x9
 *           of the reloaded cell; lbu/addiu/sb of 0x801F689C with beqz and a
 *           store of zero; then the GetTPage/SetDrawMode/GpuAppendPrim/SetPolyG4
 *           sequence with the two chained shade pairs and the closing
 *           GpuAppendPrim(2, 0x24)). This span alone appends the tail
 *           lui/lbu of 0x80146864, addiu $v0,$zero,4, bne and jal 0x80196070.
 *           The pointer word at 0x801F4E00 is entry 1 of the 0x801F4DFC run
 *           whose entry 0 is stateWorkSelectWork2, so the table position and
 *           the shade body name this function as the second shade pass.
 * @status exact
 * @match 100.00
 * @residual none
 */
void toggleShadeProgressClear(
    void) {
  POLY_G4* quad;
  u8** slots;

  slots = SPAD_PTR_TABLE(u8);
  if (slots[0x11][9]++ >= 0x10) {
    D_801F68A0 = shadeCycleTable[D_801F689C];
    slots[0x11][9] = 0;
    if (D_801F689C++ != 0) {
      D_801F689C = 0;
    }
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(2, 2, 0x140, 0x140), 0);
  GpuAppendPrim(6, 0xC);
  quad = (POLY_G4*)g_PrimCursor;
  SetPolyG4(quad);
  quad->r0 = quad->r1 = D_801F68A0;
  quad->g0 = quad->g1 = 0;
  quad->b0 = quad->b1 = 0;
  quad->r2 = quad->r3 = D_801F68A0;
  quad->g2 = quad->g3 = 0;
  quad->b2 = quad->b3 = 0;
  quad->x0 = 0;
  quad->y0 = 0;
  quad->x1 = 0x140;
  quad->y1 = 0;
  quad->x2 = 0;
  quad->y2 = 0x140;
  quad->x3 = 0x140;
  quad->y3 = 0x140;
  SetSemiTrans((POLY_G4*)g_PrimCursor, 1);
  GpuAppendPrim(2, 0x24);
  if (g_ScenarioProgress == 4) {
    stateClearWorkHead();
  }
}
