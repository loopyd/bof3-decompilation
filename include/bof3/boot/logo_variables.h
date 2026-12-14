#ifndef EXE_LOGO_SYMBOLS_VARIABLES_H
#define EXE_LOGO_SYMBOLS_VARIABLES_H

#include "bof3/bof3.h"

/* CAPCOM30.STR base LBA used by the LOGO.EXE scheduler. */
extern u_long capcomStrLba; /* @source 0x801D8BB0 @kind data */

extern u8 D_801EB440; /* @source 0x801EB440 @kind unknown */
extern s32 streamColumnBuffer; /* @source 0x801EB444 @kind unknown */
extern s32 streamRingBuffer; /* @source 0x801EB448 @kind unknown */
extern s32 streamVlcBufferBase; /* @source 0x801EB44C @kind unknown */
extern s32 streamAlternateVlcBuffer; /* @source 0x801EB450 @kind unknown */
extern s32 streamInitClear; /* @source 0x801EB454 @kind unknown */
extern CdlATV streamCdMix; /* @source 0x801EB470 @kind unknown */

/* CAPCOM30.STR stream state for the frame pump bootPumpStreamFrame and the stream
 * setup startStreamDecoder. streamVlcBufferIndex selects one of the two CD/MDEC work buffers
 * stored at 0x801EB44C and 0x801EB450. STREAM_VLC_BUFFERS views the pair
 * from the scalar streamVlcBufferBase that bootShutdownStream reads.
 * streamDecodeCallback advances the 24x240 frame column streamColumnRect.
 * previousStreamFrame and currentStreamFrame hold the previous and current frame numbers.
 * startStreamDecoder passes streamFilterFile and streamFilterChannel to the CD filter
 * command. Before command 2, func_801D0320 writes the BCD minute, second
 * and sector at streamDiscPosition.
 *
 * streamTransferPending is volatile because streamDecodeCallback, the MDEC output callback
 * installed for the stream, publishes it while waitStreamTransfer busy-waits; the
 * original reloads the flag on every spin iteration. */
#define STREAM_VLC_BUFFERS(base) ((u_long**)&(base))
extern u_long streamVlcBufferIndex; /* @source 0x801EB458 @kind unknown */
extern RECT streamColumnRect; /* @source 0x801EB45C @kind unknown */
extern u_long previousStreamFrame; /* @source 0x801EB464 @kind unknown */
extern u_long currentStreamFrame; /* @source 0x801EB468 @kind unknown */
extern volatile s32 streamTransferPending; /* @source 0x801EB46C @kind unknown */
extern u8  streamFilterFile; /* @source 0x801EB474 @kind unknown */
extern u8  streamFilterChannel; /* @source 0x801EB475 @kind unknown */
extern u8  streamDiscPosition; /* @source 0x801EB4AC @kind unknown */

/* LOGO.EXE double-buffered display environments produced by setupStreamDisplay:
 * two 0x14-byte DISPENVs at 0x801EB480/0x801EB494 and the 0/1 buffer index
 * selected by flipStreamBuffer at 0x801EB4A8. */
extern DISPENV streamDisplayEnvironments[2]; /* @source 0x801EB480 @kind unknown */
extern s32     streamDisplayIndex;    /* @source 0x801EB4A8 @kind unknown */

/* Word published by func_801D263C for the stream's MDEC output callback
 * streamDecodeCallback, which consumes and clears it once the pending state is
 * handled. */
extern s32 streamDecodePending; /* @source 0x801EB678 @kind unknown */

#endif
