#include "bof3/battle/battle03_internal.h"

/* @behavior Resets the current battle scratch work record: stores 4 in its byte
 * +0x29, clears the six words +0x0C..+0x20, copies the global byte D_801462EC
 * into byte +0x08, clears byte +0x48, stores the map height sampled at
 * +0x34/+0x38 in halfword +0x3E, clears byte +0x2B and reseeds the
 * scratch state bytes +0x01..+0x04 with 2/0/0/0.
 * @source 0x801DEF0C
 * @status exact
 * @match 100.00
 * @residual none
 */
void resetScratchWorkRecord(void) {
  Battle03LocalWork* work1;
  Battle03LocalWork* work2;
  Battle03LocalWork* work3;
  Battle03LocalWork* work4;
  u32*               word;
  s32*               signedWord;
  s16                height;

  work1 = D_1F800044;
  work1->unk_29 = 4;
  work2 = D_1F800044;
  word = &work1->unk_0c;
  *word = 0;
  signedWord = &work1->unk_10;
  *signedWord = 0;
  word = &work1->unk_14;
  *word = 0;
  word = &work1->unk_18;
  *word = 0;
  signedWord = &work1->unk_1c;
  *signedWord = 0;
  word = &work1->unk_20;
  *word = 0;
  work2->unk_08 = D_801462EC;
  work3 = D_1F800044;
  work3->unk_48 = 0;
  height = sampleMapHeight(D_1F800044->unk_34, D_1F800044->unk_38);
  work4 = D_1F800044;
  work4->unk_3e = height;
  work4->unk_2b = 0;
  D_1F800044->unk_01 = 2;
  D_1F800044->unk_02 = 0;
  D_1F800044->unk_03 = 0;
  D_1F800044->unk_04 = 0;
}
