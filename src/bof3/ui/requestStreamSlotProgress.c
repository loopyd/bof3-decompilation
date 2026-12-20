#include "bof3/ui/commu00_internal.h"

/* Stream slot starter of the shared EMI loader: records the stream index hint
 * byte and starts the content family's variant slot. */
extern void initFamilyStreamSlot(u8 index, u8 family); /* @source 0x8016728C */

/* @source 0x801F1824
 * @behavior Sets the 0x20 transfer-ready flag in the shared EMI loader state
 * byte, requests the stream slot for the low seven bits of the stream index
 * hint in family 0, and advances the fairy progress byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
void requestStreamSlotProgress(void) {
  emiLoaderState = 0x20;
  initFamilyStreamSlot(D_80145024 & 0x7F, 0);
  fairyProgressScalarState += 1;
}
