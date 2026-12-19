#include "bof3/ui/game00_internal.h"

/**
 * @source 0x8019FF88
 * @behavior publishes a pending frontend request: a nonzero kind first sets bit
 * 3 of the world-flags halfword D_8014625A, then the active flag pendingRequestActiveState,
 * the handler index kind (pendingRequestKindState), a cleared byte pendingRequestCursorState and the two
 * argument words pendingRequestContextState/pendingRequestPayloadState are stored; while the record count
 * D_80146254 is nonzero it walks that many 0x140-byte-stride records at
 * workRecordKindTable, copying the per-kind byte requestRecordKindTable[kind] into each record's
 * leading byte and setting bit 1 of each record's second byte at partyStatModifiers.
 * @status exact
 * @match 100.00
 * @residual none
 * Matching shape: the partyStatModifiers pointer local has to be published before the
 * flag store, otherwise the record-count guard is allocated $v0 after the store
 * constant; the requestRecordKindTable[kind] load stays inside the loop and the record
 * stores keep the explicit byte-offset local.
 */
void publishFrontendRequest(u8 kind, u32 context_a, u32 context_b) {
  u8* flags;
  s32 i;

  flags = partyStatModifiers;
  if (kind != 0) {
    D_8014625A |= 8;
  }
  pendingRequestActiveState = 1;
  pendingRequestKindState = kind;
  pendingRequestCursorState = 0;
  pendingRequestContextState = context_a;
  pendingRequestPayloadState = context_b;

  for (i = 0; i < D_80146254; i++) {
    s32 offset;

    offset = i * 0x140;
    workRecordKindTable[offset] = requestRecordKindTable[kind];
    flags[offset] |= 2;
  }
}
