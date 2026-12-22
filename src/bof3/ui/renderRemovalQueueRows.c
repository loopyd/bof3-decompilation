#include "bof3/bof3.h"

/* Shared removal queue in main RAM, outside every overlay payload. The byte run
 * at 0x80145E30 holds the queued slot index entries and 0x80145E44 counts the
 * appended entries; the commu00 lifts record the removal scan appending cleared
 * slot indices here and the state resolver queueing a record with the 0x80 bit
 * set, which this row drawer marks by submitting the second row image. */
extern u8 removalQueueTable[]; /* @source 0x80145E30 @kind table */
extern u8 removalQueueCount; /* @source 0x80145E44 @kind data */

/* Five-byte-stride label table in main RAM. This first-section row drawer
 * indexes it with the low seven bits of a removal-queue entry byte. */
extern u8 D_801457E8[][5]; /* @source 0x801457E8 @kind table */

/* Shared text buffer the section entry count is printed into before it is
 * submitted. */
extern u8 D_80145AD4[]; /* @source 0x80145AD4 @kind unknown */

/* Two-digit field format "%2d" in the data run at the head of this overlay's
 * own payload. */
extern const char D_801D0C0C[]; /* @source 0x801D0C0C @kind data */

/* This section's title as the overlay data run holds it: the plural "faeries"
 * first at 0x801D195C and the singular "faery" 8 bytes later at 0x801D1964. */
extern const char D_801D195C[]; /* @source 0x801D195C @kind data */
extern const char D_801D1964[]; /* @source 0x801D1964 @kind data */

/* Fixed halfwords of the image offset table that sits on the 0x80010000
 * main-RAM base: added to that base each is the handle drawEncodedTextAt takes as
 * its fifth argument. */
extern u16 D_8001006E; /* @source 0x8001006E @kind data */
extern u16 D_80010070; /* @source 0x80010070 @kind data */
extern u16 D_80010072; /* @source 0x80010072 @kind data */
extern u16 D_80010074; /* @source 0x80010074 @kind data */

/* @source 0x8014F800 @kind function */
extern void drawEncodedTextAt(s16 arg0, s16 arg1, s32 arg2, u32 arg3, u32 arg4);

/* @source 0x8014FF0C @kind function */
extern void drawTextBufferAt(s16 arg0, s16 arg1, s32 arg2, const void* arg3);

/* @source 0x801D0F50 */
extern void renderRowIconSprite(s16 arg0, s16 arg1, u8 arg2);

/* @source 0x801D1048
 * @behavior Submits the header and entry grid of the first of this overlay's
 *           three list sections, the removal-queue section the step 1
 *           dispatcher at 0x801D0D4C selects when its walk lands on section 0
 *           and calls it with (0x28, 0x28, row). It first submits the section
 *           image through drawEncodedTextAt at (arg0 + 0x28, arg1) with colour 0
 *           and flag 0xFF, the handle being the 0x80010000 main-RAM base plus
 *           the fixed table halfword at 0x8001006E, draws the section icon 1
 *           through renderRowIconSprite at (arg0 + 8, arg1 + 0x14), and submits
 *           a second image at (arg0 + 0x18, arg1 + 0x14) with the halfword at
 *           0x80010070 on the same base. It prints the section entry count, the
 *           shared counter at 0x80145E44, through the overlay format "%2d" at
 *           0x801D0C0C into the shared text buffer at 0x80145AD4 and submits
 *           that buffer through drawTextBufferAt at (arg0 + 0x6C, arg1 + 0x14),
 *           then submits the section title at (arg0 + 0x84, arg1 + 0x14) with
 *           mask 7: the singular "faery" at 0x801D1964 once the counter reads 1,
 *           or the plural "faeries" at 0x801D195C otherwise. It then walks up
 *           to seven entries of the removal-queue byte run at 0x80145E30,
 *           stopping at the first position arg2 * 7 + i the counter does not
 *           reach. Entry i is submitted through drawEncodedTextAt at
 *           (arg0 + 0x14, arg1 + 0x2C + i * 0x10) with colour 0 and mask 5,
 *           carrying the five-character label that the low seven bits of the
 *           entry byte select from the name table at 0x801457E8; when the high
 *           bit 0x80 is set it also submits a second image at (arg0 + 0x48,
 *           arg1 + 0x2C + i * 0x10) with colour 0 and flag 0xFF using the
 *           halfword at 0x80010074 on the 0x80010000 base, and otherwise the
 *           halfword at 0x80010072. The count is re-read on every loop test,
 *           the entry byte is read once for the label and again for the high
 *           bit, and the body writes no memory of its own and returns no value.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRemovalQueueRows(s16 arg0, s16 arg1, u8 arg2) {
    s32 i;

    drawEncodedTextAt(arg0 + 0x28, arg1, 0, 0xFF, 0x80010000u + D_8001006E);
    renderRowIconSprite(arg0 + 8, arg1 + 0x14, 1);
    drawEncodedTextAt(arg0 + 0x18, arg1 + 0x14, 0, 0xFF, 0x80010000u + D_80010070);
    sprintf((char *)D_80145AD4, (const char *)D_801D0C0C, removalQueueCount);
    drawTextBufferAt(arg0 + 0x6C, arg1 + 0x14, 0, D_80145AD4);
    if (removalQueueCount == 1) {
        drawEncodedTextAt(arg0 + 0x84, arg1 + 0x14, 0, 7, (u32)D_801D1964);
    } else {
        drawEncodedTextAt(arg0 + 0x84, arg1 + 0x14, 0, 7, (u32)D_801D195C);
    }

    for (i = 0; i < 7; i++) {
        if (i + arg2 * 7 >= removalQueueCount) {
            break;
        }
        drawEncodedTextAt(arg0 + 0x14, arg1 + 0x2C + i * 0x10, 0, 5,
                      (u32)D_801457E8[removalQueueTable[arg2 * 7 + i] & 0x7F]);
        if ((removalQueueTable[arg2 * 7 + i] & 0x80) != 0) {
            drawEncodedTextAt(arg0 + 0x48, arg1 + 0x2C + i * 0x10, 0, 0xFF,
                          0x80010000u + D_80010074);
        } else {
            drawEncodedTextAt(arg0 + 0x48, arg1 + 0x2C + i * 0x10, 0, 0xFF,
                          0x80010000u + D_80010072);
        }
    }
}
