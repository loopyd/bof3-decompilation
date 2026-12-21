#include "bof3/bof3.h"

/* Four-byte entry of this payload's sprite-layer table at 0x801F6858: the
 * leading halfword is the layer mask compared with the shared mask words and
 * the byte at 0x02 selects the sprite record drawn for that layer. The six
 * entries at 0x801F6858 are the ones the first two layers scan; the eight-entry
 * scans below run past them into the neighbouring tail words, exactly as the
 * original bounds do. */
typedef struct DrawMaskedMarkerLayerEntry {
  u16 mask;
  u8  field_02;
  u8  field_03;
} DrawMaskedMarkerLayerEntry;

/* Shared mask word tested against the six-entry first and second layer scans.
 * @source 0x80145AB4 @kind data */
extern u16 markerLayerMaskTable; /* @source 0x80145AB4 */

/* Shared mask word tested against the eight-entry third layer scan.
 * @source 0x80145AC0 @kind data */
extern u16 panelGateMaskState; /* @source 0x80145AC0 */

/* Shared halfword whose bit 0x4000 selects the fourth layer.
 * @source 0x80146258 @kind data */
extern u16 D_80146258;

/* Shared byte whose low seven bits select the fourth layer at 0x0C.
 * @source 0x80145024 @kind data */
extern u8 D_80145024;

/* Shared byte whose bits 0x1B gate the whole drawer.
 * @source 0x8014832E @kind data */
extern u8 D_8014832E;

/* Primitive cursor the drawing mode is opened on.
 * @source 0x8014598C @kind bss */
extern u8* g_PrimCursor;

/* Sprite-layer table carrying the masks and record indices drawn below.
 * @source 0x801F6858 @kind table */
extern const DrawMaskedMarkerLayerEntry D_801F6858[];

/* Semi-transparent sprite emitter of this target at 0x801F39F0: it selects its
 * draw mode and queues one SPRT sized from the four-byte table entry its third
 * argument indexes, so no call site here consumes a result. */
void emitSemiTransSprite(s16 arg0, s16 arg1, u8 arg2);

/* Overlay panel this target still provides at 0x801F3EE4 as an asm sibling: it
 * pushes a matrix, rotates the absolute pair and appends one transformed G4
 * panel. */
void renderAnchorQuadPanel(s16 arg0, s16 arg1);

/* Resident map probe returning the map code under the given coordinates. */
extern s32 readMapCellCode(s16 arg0, s16 arg1); /* @source 0x80166CB0 */

/* Resident gate probe tested before the fourth layer. */
u8 func_801B6610(s16 arg0, s16 arg1);

/* Resident primitive append helper reserving the given size. */
void appendRenderPrim(u8 arg0, u8 arg1);

/* Resident graph-type selector. */
s32 GetGraphType(void);

/* @source 0x801F3B18
 * @behavior Returns immediately unless the shared byte 0x8014832E has any of
 *           the bits 0x1B set. Then picks tpage 0x22C when the graph type reads
 *           1 or 2 and 0x9C otherwise, opens that drawing mode on the primitive
 *           cursor, reserves twelve bytes through the resident append helper at
 *           0x8014E5A0 and draws the first sprite layer at the two signed
 *           arguments. Reads the map code under the shared probe coordinates
 *           0x8014930A and 0x8014930E. Unless that map code is 0xA0, 0xA1 or
 *           0xAE, or the shared halfword 0x8014625A has bit 0x1000 set, it also
 *           draws a second layer 0x30 to the right and takes the incremented
 *           record index, while those three exceptional cases skip that layer
 *           and take the plain record index. The same split repeats for a third
 *           layer 0x10 below, tested against the shared mask 0x80145AC0 over
 *           eight candidate entries. All three layers walk the four-byte table
 *           at 0x801F6858, comparing its mask halfword with the shared mask word
 *           0x80145AB4 for the first pair and indexing its byte at offset 0x02.
 *           A fourth layer 0x30 to the right and 0x18 below is drawn through the
 *           local emitter at 0x801F39F0 when the map probe still reads zero, or
 *           any of bit 0x1000 of 0x8014625A, the masked byte 0x80145024 equal to
 *           0x0C or bit 0x4000 of 0x80146258 is set, and the local panel at
 *           0x801F3EE4 is always appended from 0x18 to the right and 0x18 below.
 *           The 0x3CC bytes follow the reviewed statement order of the exact
 *           drawMaskedMarkerLayers span in emi/world00/area016/13 with this
 *           overlay's own table at 0x801F6858 and callee addresses. Both
 *           arguments are narrowed with sll/sra 16 at their first use. Returns
 *           nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void drawMaskedMarkerLayers(
    s16 arg0, s16 arg1) {
  s32 mapCode;
  s32 i;

  if (!(D_8014832E & 0x1b)) {
    return;
  }

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0,
              GetGraphType() == 1 ? 0x22c
                                  : (GetGraphType() == 2 ? 0x22c : 0x9c),
              0);
  appendRenderPrim(1, 0x0c);
  emitSemiTransSprite(
      (s16)arg0, (s16)arg1, 0);

  mapCode = readMapCellCode(PSX_REF(s16, 0x8014930au),
                          PSX_REF(s16, 0x8014930eu));
  if (((u32)((mapCode + 0x60) & 0xff) >= 2) && ((mapCode & 0xff) != 0xae) &&
      !(PSX_REF(u16, 0x8014625Au) & 0x1000)) {
    emitSemiTransSprite(
        (s16)(arg0 + 0x30), (s16)arg1, 1);
    for (i = 0; i < 6; i++) {
      if (markerLayerMaskTable & (D_801F6858[i].mask)) {
        emitSemiTransSprite(
            (s16)(arg0 + 0x38), (s16)(arg1 + 0x8),
            (u8)(D_801F6858[i].field_02 + 1));
        break;
      }
    }
  } else {
    for (i = 0; i < 6; i++) {
      if (markerLayerMaskTable & (D_801F6858[i].mask)) {
        emitSemiTransSprite(
            (s16)(arg0 + 0x38), (s16)(arg1 + 0x8),
            D_801F6858[i].field_02);
        break;
      }
    }
  }

  if ((u32)((mapCode + 0x60) & 0xff) >= 2) {
    emitSemiTransSprite(
        (s16)(arg0 + 0x30), (s16)(arg1 + 0x10), 2);
    for (i = 0; i < 8; i++) {
      if (panelGateMaskState & (D_801F6858[i].mask)) {
        emitSemiTransSprite(
            (s16)(arg0 + 0x38), (s16)(arg1 + 0x10),
            (u8)(D_801F6858[i].field_02 + 1));
        break;
      }
    }
  } else {
    for (i = 0; i < 8; i++) {
      if (panelGateMaskState & (D_801F6858[i].mask)) {
        emitSemiTransSprite(
            (s16)(arg0 + 0x38), (s16)(arg1 + 0x10),
            D_801F6858[i].field_02);
        break;
      }
    }
  }

  if ((func_801B6610(PSX_REF(s16, 0x8014930au),
                     PSX_REF(s16, 0x8014930eu)) & 0xff) ||
      (PSX_REF(u16, 0x8014625Au) & 0x1000) ||
      ((PSX_REF(u8, 0x80145024u) & 0x7f) == 0x0c) ||
      (D_80146258 & 0x4000)) {
    emitSemiTransSprite(
        (s16)(arg0 + 0x30), (s16)(arg1 + 0x18), 3);
  }
  renderAnchorQuadPanel((s16)(arg0 + 0x18), (s16)(arg1 + 0x18));
}
