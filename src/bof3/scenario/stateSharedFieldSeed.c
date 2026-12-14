#include "bof3/bof3.h"
/* @source 0x801FE464 @kind data */
extern u8 sharedFieldSeed0;
/* @source 0x801FE465 @kind data */
extern u8 sharedFieldSeed1;
/* @source 0x801FE466 @kind data */
extern u8 sharedFieldSeed2;
/* @source 0x801FE467 @kind data */
extern u8 sharedFieldSeed3;
/* @source 0x801FE468 @kind data */
extern u8 sharedFieldSeed4;
/* @source 0x801FE469 @kind data */
extern u8 sharedFieldSeed5;
/* @source 0x801FE46A @kind data */
extern u8 sharedFieldSeed6;
/* @source 0x801FE46B @kind data */
extern u8 sharedFieldSeed7;
/* @source 0x80144DF2 @kind data */
extern u8 stateSelectionCounter;
/* @source 0x80144DF5 @kind data */
extern u8 stateSelectionCounter2;
/* @source 0x80144DF8 @kind data */
extern u16 sharedCurrentHp;
/* @source 0x80144E00 @kind data */
extern u16 sharedMaxHp;
/* @source 0x80144E04 @kind data */
extern u16 sharedPower;
/* @source 0x80144E06 @kind data */
extern u16 sharedDefense;
/* @source 0x80144E08 @kind data */
extern u16 sharedAgility;
/* @source 0x80144E0A @kind data */
extern u16 sharedIntelligence;
/* @source 0x80144E20 @kind data */
extern u16 sharedBaseMaxHp;
/* @source 0x80144E24 @kind data */
extern u16 sharedBasePower;
/* @source 0x80144E26 @kind data */
extern u16 sharedBaseDefense;
/* @source 0x80144E28 @kind data */
extern u16 sharedBaseAgility;
/* @source 0x80144E2A @kind data */
extern u16 sharedBaseIntelligence;

/* @source 0x801FD29C
 * @behavior Load the eight overlay seed bytes at 0x801FE464..0x801FE46B
 * before writing shared RAM. Seed 0 sets current HP. Seeds 1 through 5
 * set maximum HP, power, defense, agility and intelligence, along with
 * their base values at +0x20. Seeds 6 and 7 initialize the bytes at
 * 0x80144DF2 and 0x80144DF5. Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSharedFieldSeed(void) {
  s32 seed0;
  s32 seed6;
  s32 seed7;
  s32 seed1;
  s32 seed2;
  s32 seed3;
  s32 seed4;
  s32 seed5;

  seed0 = sharedFieldSeed0;
  seed6 = sharedFieldSeed6;
  seed7 = sharedFieldSeed7;
  seed1 = sharedFieldSeed1;
  seed2 = sharedFieldSeed2;
  seed3 = sharedFieldSeed3;
  seed4 = sharedFieldSeed4;
  seed5 = sharedFieldSeed5;

  sharedCurrentHp = seed0;
  stateSelectionCounter = seed6;
  stateSelectionCounter2 = seed7;
  sharedMaxHp = seed1;
  sharedBaseMaxHp = seed1;
  sharedPower = seed2;
  sharedBasePower = seed2;
  sharedDefense = seed3;
  sharedBaseDefense = seed3;
  sharedAgility = seed4;
  sharedBaseAgility = seed4;
  sharedIntelligence = seed5;
  sharedBaseIntelligence = seed5;
}
