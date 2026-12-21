#include "bof3/bof3.h"

extern int rand(void);

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map row g_battle_work. The original re-materialises the cell with its own
 * lui plus offset load before each store group that follows a store through
 * the loaded pointer, so the plain named cell and per-statement access stay. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle work record pointer in main RAM, outside this overlay's
 * image, so Splat binds it through this target's generated auto-symbol row.
 * Only its words 0x34, 0x38 and 0x3C are read here. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Scratchpad angle halfword at 0x1F800004. The original folds the base once
 * into $s0 and stores work byte 0xB shifted left eight into it at halfword
 * width, then reads the signed halfword back for the second rotator. */
extern s16 scratchpadAngleState; /* @source 0x1F800004 @kind data */

/* Eight-entry table of three-byte records at 0x801EF700, the target's
 * textbin row. The body selects one record with (rand() & 7) * 3 and copies
 * its three bytes into the work record's tint channels 0x5D through 0x5F. */
extern u8 tintSeedTable[]; /* @source 0x801EF700 @kind data */

/* Shared rotator pair at 0x801782FC and 0x801783C8: the sine and cosine
 * samples of a 12-bit turn in the fixed-point scale the shift pair below
 * scales by eight. Both are called with the shifted angle alone. */
extern s32 mathSineFixed(s32 angle); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 angle); /* @source 0x801783C8 */

/* @source 0x801EEFBC
 * @behavior Overlay work-byte-2 handler, entry zero of the pointer run at
 *           0x801EF71C that dispatchDrawPop (0x801EEF34) indexes with the work
 *           record byte 0x2; no jal word in the payload names this address.
 *           It reads the scratchpad work-object pointer cell 0x1F800044 once
 *           and pre-decrements work byte 9 at byte width, returning while the
 *           truncated stored byte is nonzero. On zero it reloads the cell,
 *           takes work byte 0xB masked with 15 as the heading, publishes that
 *           heading shifted left eight to the scratchpad halfword at
 *           0x1F800004 and samples 0x801782FC at the same shifted heading.
 *           The sample shifted left 15 and then right arithmetic 12 offsets
 *           shared record word 0x34 from 0x801EB4E0 into work word 0x34 over a
 *           fresh cell read. The second rotator 0x801783C8 reads the signed
 *           halfword back from 0x1F800004 and its sample with the same shift
 *           pair offsets shared record word 0x38 into work word 0x38 over a
 *           fresh cell read; shared record word 0x3C replaces work word 0x3C
 *           with no bias, its store filling the rand() call delay slot.
 *           One rand() call masked with 7 and scaled by three indexes the
 *           eight three-byte records at 0x801EF700; the chosen record's three
 *           bytes go into work bytes 0x5D, 0x5E and 0x5F, each over its own
 *           cell read. The body then seeds work word 0x14 with 0x80, work word
 *           0x20 with -8 and work byte 9 with 1 over one cell read, then sets
 *           work byte 0xA to 0x10 and advances work byte 2 by one, each over
 *           its own cell read. Takes no arguments, returns nothing, and the
 *           0x18-byte frame keeps $ra at 0x14 and $s0 at 0x10.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedPoseTint(void) {
    u8 *work;
    u8 *work2;
    u8 *work3;
    u8 *work4;
    u8 *work5;
    s16 *angle;
    s32 direction;
    s32 sample;
    s32 index;

    work = g_battle_work;
    if (--work[9] != 0) {
        return;
    }
    work2 = g_battle_work;
    angle = &scratchpadAngleState;
    direction = work2[0xB] & 15;
    *angle = (u8)direction << 8;
    sample = mathSineFixed(direction << 8);
    work3 = g_battle_work;
    *(s32 *)(work3 + 0x34) = *(s32 *)(battleCurrentLocalWork + 0x34) + ((sample << 15) >> 12);
    sample = mathCosineFixed(*angle);
    work4 = g_battle_work;
    *(s32 *)(work4 + 0x38) = *(s32 *)(battleCurrentLocalWork + 0x38) + ((sample << 15) >> 12);
    *(s32 *)(work4 + 0x3C) = *(s32 *)(battleCurrentLocalWork + 0x3C);
    index = (rand() & 7) * 3;
    g_battle_work[0x5D] = tintSeedTable[index];
    g_battle_work[0x5E] = tintSeedTable[index + 1];
    g_battle_work[0x5F] = tintSeedTable[index + 2];
    work5 = g_battle_work;
    *(s32 *)(work5 + 0x14) = 0x80;
    *(s32 *)(work5 + 0x20) = -8;
    work5[9] = 1;
    g_battle_work[0xA] = 0x10;
    g_battle_work[2]++;
}
