#include "bof3/bof3.h"

typedef struct DrawMaskedMarkerLayerEntry {
  u16 mask;
  u8  field_02;
  u8  field_03;
} DrawMaskedMarkerLayerEntry;

extern u8 D_8014832E; /* @source 0x8014832E @kind unknown */
extern u16 markerLayerMaskTable; /* @source 0x80145AB4 @kind unknown */
extern u16 panelGateMaskState; /* @source 0x80145AC0 @kind unknown */
extern u16 D_80146258; /* @source 0x80146258 @kind unknown */
extern u16 D_8014625A; /* @source 0x8014625A @kind unknown */
extern s16 renderCellXState; /* @source 0x8014930A @kind unknown */
extern s16 renderCellYState; /* @source 0x8014930E @kind unknown */
extern u8 D_80145024; /* @source 0x80145024 @kind unknown */
extern u8* g_PrimCursor; /* @source 0x8014598C @kind bss */
extern const DrawMaskedMarkerLayerEntry D_801F53CC[]; /* @source 0x801F53CC @kind unknown */

void appendRenderPrim(u8 arg0, u8 arg1); /* @source 0x8014E5A0 */
void emitSemiTransparentSprite(s16 arg0, s16 arg1, u8 arg2);
void renderAnchorQuadPanel(s16 arg0, s16 arg1);
u8 func_801B6610(s16 arg0, s16 arg1);
s32 GetGraphType(void);
extern s32 readMapCellCode(s16 arg0, s16 arg1); /* @source 0x80166CB0 */

/* @source 0x801F3B00
 * @behavior Draws the masked marker sprite layers selected by the shared field
 *           state and appends the transformed background panel. Returns
 *           immediately unless shared byte 0x8014832E has one of bits 0x1B set;
 *           otherwise opens the drawing mode selected by GetGraphType, reserves
 *           twelve bytes through appendRenderPrim, probes the shared coordinates
 *           0x8014930A/0x8014930E through readMapCellCode, and draws the marker
 *           layers from the local table at 0x801F53CC while masking against
 *           0x80145AB4/0x80145AC0, calls func_801B6610, and appends the quad
 *           panel through renderAnchorQuadPanel.
 * @status exact
 * @match 100.00
 * @residual none
 */
void drawMaskedMarkerLayers(s16 arg0, s16 arg1) {
  s32 marker;
  s32 i;

  if (!(D_8014832E & 0x1b)) {
    return;
  }

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0,
              GetGraphType() == 1 ? 0x22c
                                  : (GetGraphType() == 2 ? 0x22c : 0x9c),
              0);
  appendRenderPrim(1, 0x0c);
  emitSemiTransparentSprite((s16)arg0, (s16)arg1, 0);

  marker = readMapCellCode(PSX_REF(s16, 0x8014930au),
                         PSX_REF(s16, 0x8014930eu));
  if (((u32)((marker + 0x60) & 0xff) >= 2) && ((marker & 0xff) != 0xae) &&
      !(PSX_REF(u16, 0x8014625au) & 0x1000)) {
    emitSemiTransparentSprite((s16)(arg0 + 0x30), (s16)arg1, 1);
    for (i = 0; i < 6; i++) {
      if (markerLayerMaskTable & (D_801F53CC[i].mask)) {
        emitSemiTransparentSprite(
            (s16)(arg0 + 0x38), (s16)(arg1 + 0x8),
            (u8)(D_801F53CC[i].field_02 + 1));
        break;
      }
    }
  } else {
    for (i = 0; i < 6; i++) {
      if (markerLayerMaskTable & (D_801F53CC[i].mask)) {
        emitSemiTransparentSprite((s16)(arg0 + 0x38), (s16)(arg1 + 0x8),
                                  D_801F53CC[i].field_02);
        break;
      }
    }
  }

  if ((u32)((marker + 0x60) & 0xff) >= 2) {
    emitSemiTransparentSprite((s16)(arg0 + 0x30), (s16)(arg1 + 0x10), 2);
    for (i = 0; i < 8; i++) {
      if (panelGateMaskState & (D_801F53CC[i].mask)) {
        emitSemiTransparentSprite(
            (s16)(arg0 + 0x38), (s16)(arg1 + 0x10),
            (u8)(D_801F53CC[i].field_02 + 1));
        break;
      }
    }
  } else {
    for (i = 0; i < 8; i++) {
      if (panelGateMaskState & (D_801F53CC[i].mask)) {
        emitSemiTransparentSprite((s16)(arg0 + 0x38), (s16)(arg1 + 0x10),
                                  D_801F53CC[i].field_02);
        break;
      }
    }
  }

  if ((func_801B6610(PSX_REF(s16, 0x8014930au),
                      PSX_REF(s16, 0x8014930eu)) & 0xff) ||
      (PSX_REF(u16, 0x8014625au) & 0x1000) ||
      ((PSX_REF(u8, 0x80145024u) & 0x7f) == 0x0c) ||
      (D_80146258 & 0x4000)) {
    emitSemiTransparentSprite((s16)(arg0 + 0x30), (s16)(arg1 + 0x18), 3);
  }
  renderAnchorQuadPanel((s16)(arg0 + 0x18), (s16)(arg1 + 0x18));
}
