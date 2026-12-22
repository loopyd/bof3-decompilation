#include "bof3/world/area03004_internal.h"
extern s32 advanceFrontWorkSequence(void); /* @source 0x8014D978 */

extern u8 entryTableHeadFlags; /* @source 0x80143FC8 @kind bss */

extern s16 workOffsetReferenceState; /* @source 0x8014423C @kind unknown */
extern s32 checkDistanceChance(u32 arg0, u32 arg1);

/* @source 0x801DF334
 * @behavior updates the AREA030 work record's signed offset, motion words,
 * range and step mode using its countdown, selected scale record and random
 * draws. Threshold transitions publish the shared mode bytes and advance
 * handler byte 1. Other paths update the motion words and select the
 * two-byte step-mode row from work byte 8. Preserves the separate
 * scratch-pointer captures, signed clamps and guarded division.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateMotionStepMode(void) {
  /* Reconstruct the original 16-byte reservation without body accesses.
   * Its original declaration and purpose are unknown. */
  u8 unusedStackReservation[16];
  u8* upperThresholdWork;
  u8* upperMotionWork;
  u8* transitionWork;
  u8* upperMode;
  u8* lowerMode;
  u8* entryMode;
  u8* work;
  u8* countdownSelectionWork;
  u32* outwardPositionOutput;
  u32* inwardPositionOutput;
  u8* outwardConditionWork;
  u8* outwardPositionWork;
  u8* outwardVelocityWork;
  u8* inwardConditionWork;
  u8* inwardPositionWork;
  u8* inwardModeWork;
  u8* countdownGuardWork;
  u8* accumulatedAngleWork;
  u8* boundedAngleWork;
  u8* stepSelectionWork;
  u8* requestSelectionWork;
  u8* activeMotionWork;
  u8* activeModeWork;
  u8* inactiveGuardWork;
  u8* inactiveMotionWork;
  u8* nextCountdownWork;
  u8* seedMotionWork;
  u8* negativeMotionWork;
  u8* clampMotionWork;
  u8* relativeAngleWork;
  u8* clearMotionWork;
  u8* capabilityWork;
  u8* directionMotionWork;
  u8* stationaryMotionWork;
  u8* stepModeWork;
  u8* activeStateWork;
  u8* chanceGuardWork;
  u8* chanceSoundWork;
  u8* chanceFlagWork;
  u8* chanceStepWork;
  u8* chanceIdleWork;
  u8* chanceTimerWork;
  u8* chanceMotionWork;
  u8* chanceStateWork;
  u8* soundWork;
  u8* flagWork;
  u8* stepWork;
  u8* requestWork;
  u8* timerWork;
  u8* idleWork;
  u8* motionWork;
  u8* countWork;
  u8* angleWork;
  u8* scaleBytes;
  Area030WorkRecord* classificationRange;
  Area030WorkRecord* retryRange;
  Area030WorkRecord* deltaRange;
  Area030WorkRecord* activeRange;
  Area030WorkRecord* inactiveRange;
  Area030WorkRecord* countdownRange;
  s32 reference;
  s32 inwardReference;
  s32 outwardReference;
  s32 outwardAngle;
  s32 spread;
  s32 rawLower;
  u8 lower;
  u8 upper;
  s32 angle;
  s8 sampledAngle;
  s8 sampledMode3Angle;
  u8 retainedMode3Angle;
  u8 selectedMode3Angle;
  u8 retainedAngle;
  u8 selectedAngle;
  s32 seedAngle;
  u8 level;
  s32 roll;
  s32 value;
  u32 mode3Motion;
  u32 accumulatedMotion;
  s32 sampledMotion;
  s32 positiveDirection;
  s32 selectedMotion;
  s32 limit;
  s32 initialCurrent;
  s32 retryCurrent;
  s32 countdownCurrent;
  s8 delta;
  s32 position;
  s32 inwardStepPosition;
  s32 publishedInwardPosition;
  s32 publishedOutwardPosition;
  s32 velocity;
  s32 selectedInwardVelocity;
  s32 classificationVelocity;
  s32 initialOutwardVelocity;
  s32 outwardTimer;
  s32 timerValue;
  s32 outwardTimerNegative;
  s32 inwardTimerNegative;
  s32 numerator;
  s32 denominator;
  u8 count;
  u8 threshold;

  entryMode = (u8*)setupFrontScriptHooks;
  reference = ((u8*)&workOffsetReferenceState)[0];
  spread = entryMode[3] * 4;
  work = scratchpadWorkPointer;
  do {
    do {
      rawLower = reference - spread - 0x0C;
    } while (0);
    lower = (u8)rawLower;
    do {
      reference += spread;
      reference += 0x0C;
      upper = (u8)reference;
    } while (0);
  } while (0);
  scaleBytes = (u8*)&areaScaleRecordTable[work[6]];

  if (FIELD_REF(s32, work, 0x38) <= 0x8000) {
    transitionStatusState = -7;
    entryStateTable = 0;
    workRecordTypeTable = 6;
    frontendRequestSelectorState = 0;
    work[1] = (u8)(work[1] + 1);
    return;
  }

  if (work[4] == 3) {
    if ((u8)advanceFrontWorkSequence() != 0) {
      soundWork = scratchpadWorkPointer;
      applyMainLookupRecord(areaScaleRecordTable[soundWork[6]].entry_10);

      flagWork = scratchpadWorkPointer;
      flagWork[0] = (u8)(flagWork[0] | 0x20);

      stepWork = scratchpadWorkPointer;
      stepWork[0x2A] = D_801E2330[stepWork[8]].byte_01;

      requestWork = scratchpadWorkPointer;
      selectActiveWorkSequence(D_801E2330[requestWork[8]].request_00);

      timerWork = scratchpadWorkPointer;
      FIELD_REF(s16, timerWork, 0x3E) = -0x20;
      timerWork[4] = 0;

      idleWork = scratchpadWorkPointer;
      idleWork[0x48] = 2;

      motionWork = scratchpadWorkPointer;
      FIELD_REF(s32, motionWork, 0x10) = 0;

      entryTableHeadFlags = (u8)(entryTableHeadFlags & 0xBF);
    }

    countWork = scratchpadWorkPointer;
    if (FIELD_REF(u16, countWork, 0x58) >= 0x15) {
      mode3Motion = FIELD_REF(u32, countWork, 0x10);
      countWork[0x0A] = (u8)(countWork[0x0A] + mode3Motion);

      angleWork = scratchpadWorkPointer;
      sampledMode3Angle = (s8)angleWork[0x0A];
      if (sampledMode3Angle >= -0x30) {
        retainedMode3Angle = (u8)sampledMode3Angle;
        if (sampledMode3Angle < 0x31) {
          selectedMode3Angle = retainedMode3Angle;
        } else {
          selectedMode3Angle = 0x30;
        }
      } else {
        selectedMode3Angle = 0xD0;
      }
      angleWork[0x0A] = selectedMode3Angle;
    }
    return;
  }

  if (selectionCount == 0) {
    angle = (s8)work[0x0A];
    if (angle > (s8)reference) {
      work[0x0B] = (u8)(work[0x0B] + 1);

      upperThresholdWork = scratchpadWorkPointer;
      upperMode = (u8*)setupFrontScriptHooks;
      count = upperThresholdWork[0x0B];
      threshold = upperMode[8];
      if (count >= threshold) {
        upperThresholdWork[0x0B] = 0;
        if (transitionStatusState < 0) {
          upperMotionWork = scratchpadWorkPointer;
          if (FIELD_REF(s32, upperMotionWork, 0x10) > 0) {
            if ((u8)checkDistanceChance((u8)upper, 1) != 0) {
              s32 transitionStatus;
              u8 transitionMode;
              do {
                transitionStatus = -7;
              } while (0);
              transitionWork = scratchpadWorkPointer;
              do {
                transitionStatusState = transitionStatus;
                transitionMode = 6;
              } while (0);
              entryStateTable = 0;
              workRecordTypeTable = transitionMode;
              frontendRequestSelectorState = 0;
              transitionWork[1] = (u8)(transitionWork[1] + 1);
              return;
            }
          }
        }
      }
    } else if (angle < (s8)rawLower) {
      work[0x0B] = (u8)(work[0x0B] + 1);

      reference = (s32)(u32)scratchpadWorkPointer;
      lowerMode = (u8*)setupFrontScriptHooks;
      count = ((u8*)(u32)reference)[0x0B];
      threshold = lowerMode[9];
      if (count >= threshold) {
        ((u8*)(u32)reference)[0x0B] = 0;
        if ((u8)checkDistanceChance((u32)lower, 2) != 0) {
          u8 transitionMode;
          do {
            transitionMode = 7;
          } while (0);
          transitionWork = scratchpadWorkPointer;
          do {
            workRecordTypeTable = transitionMode;
          } while (0);
          frontendRequestSelectorState = 0;
          entryStateTable = 0;
          transitionWork[1] = (u8)(transitionWork[1] + 1);
          return;
        }
      }
    } else {
      work[0x0B] = 0;
    }
  }

  countdownSelectionWork = scratchpadWorkPointer;
  if (countdownSelectionWork[9] == 0) {
    classificationRange = workRecordCursorState;
    limit = classificationRange->limit_8C;
    initialCurrent = classificationRange->value_8E;
    reference = limit >> 2;

    if (initialCurrent < reference) {
      level = 3;
    } else if (initialCurrent < (limit >> 1)) {
      level = 2;
    } else {
      level = initialCurrent < reference * 3;
    }

    roll = rand();
    if ((roll & 0x0F) < scaleBytes[level << 2]) {
      chanceGuardWork = scratchpadWorkPointer;
      timerValue = FIELD_REF(s16, chanceGuardWork, 0x3E);
      if (timerValue >= -0x3F &&
          (s8)chanceGuardWork[0x0A] > 0) {
        recordTable[0].flags_00 =
            (u8)(recordTable[0].flags_00 | 0x40);
        queueFrontendCue(0x206);

        chanceSoundWork = scratchpadWorkPointer;
        applyMainLookupRecord(areaScaleRecordTable[chanceSoundWork[6]].entry_12);

        chanceFlagWork = scratchpadWorkPointer;
        chanceFlagWork[0] = (u8)(chanceFlagWork[0] & 0xDF);

        chanceStepWork = scratchpadWorkPointer;
        chanceStepWork[0x2A] = 0;

        chanceIdleWork = scratchpadWorkPointer;
        chanceIdleWork[0x48] = 0;

        chanceTimerWork = scratchpadWorkPointer;
        FIELD_REF(s16, chanceTimerWork, 0x3E) = 0;
        selectActiveWorkSequence(0);

        chanceMotionWork = scratchpadWorkPointer;
        FIELD_REF(s32, chanceMotionWork, 0x10) = -3;
        adjustClampCurrentRange(-5);

        chanceStateWork = scratchpadWorkPointer;
        chanceStateWork[4] = 3;
        return;
      }
    }

    roll = rand();
    scaleBytes += level * 4;
    if ((roll & 0x0F) < scaleBytes[1]) {
      retryRange = workRecordCursorState;
      limit = retryRange->limit_8C;
      retryCurrent = retryRange->value_8E;

      if (retryCurrent > (limit >> 4)) {
        roll = rand();
        seedMotionWork = scratchpadWorkPointer;
        value = areaScaleRecordTable[seedMotionWork[6]].unk_1C[1] & 7;
        seedAngle = (s8)seedMotionWork[0x0A];
        FIELD_REF(s32, seedMotionWork, 0x10) = (roll & value) + 1;

        if (seedAngle < 0) {
          roll = rand();
          negativeMotionWork = scratchpadWorkPointer;
          FIELD_REF(u32, negativeMotionWork, 0x10) =
              FIELD_REF(u32, negativeMotionWork, 0x10) + (u32)(roll & 1);
        }

        clampMotionWork = scratchpadWorkPointer;
        sampledMotion = FIELD_REF(s32, clampMotionWork, 0x10);
        if (sampledMotion >= 0) {
          if (sampledMotion < 6) {
            selectedMotion = sampledMotion;
          } else {
            selectedMotion = 5;
          }
        } else {
          selectedMotion = 0;
        }
        FIELD_REF(s32, clampMotionWork, 0x10) = selectedMotion;

        if (transitionStatusState < 0) {
          relativeAngleWork = scratchpadWorkPointer;
          value = (s8)relativeAngleWork[0x0A] - workOffsetReferenceState;
          if (value < -0x30) {
            deltaRange = workRecordCursorState;
            FIELD_REF(u8, deltaRange, 0x75) = 0xFD;
          } else if (value < -0x18) {
            deltaRange = workRecordCursorState;
            FIELD_REF(u8, deltaRange, 0x75) = 0xFE;
          } else {
            deltaRange = workRecordCursorState;
            FIELD_REF(u8, deltaRange, 0x75) = 0xFF;
          }
        }
      } else {
        clearMotionWork = scratchpadWorkPointer;
        FIELD_REF(s32, clearMotionWork, 0x10) = 0;
        FIELD_REF(u8, retryRange, 0x75) = 0;
      }

      capabilityWork = scratchpadWorkPointer;
      if (areaScaleRecordTable[capabilityWork[6]].unk_20[0] != 0) {
        roll = rand();
        if ((roll & 1) != 0) {
          roll = rand();
          if ((roll & 1) != 0) {
            do {
              positiveDirection = 0x1000;
            } while (0);
            directionMotionWork = scratchpadWorkPointer;
            FIELD_REF(s32, directionMotionWork, 0x0C) = positiveDirection;
          } else {
            directionMotionWork = scratchpadWorkPointer;
            FIELD_REF(s32, directionMotionWork, 0x0C) = -0x1000;
          }
        } else {
          stationaryMotionWork = scratchpadWorkPointer;
          FIELD_REF(s32, stationaryMotionWork, 0x0C) = 0;
        }
      } else {
        FIELD_REF(s32, capabilityWork, 0x0C) = 0;
      }

      stepModeWork = scratchpadWorkPointer;
      stepModeWork[8] = 1;
      activeStateWork = scratchpadWorkPointer;
      activeStateWork[4] = 0;
    } else {
      roll = rand();
      if ((roll & 0x0F) < scaleBytes[2]) {
        activeMotionWork = scratchpadWorkPointer;
        FIELD_REF(s32, activeMotionWork, 0x0C) = 0;
        FIELD_REF(s32, activeMotionWork, 0x10) = 0;

        activeRange = workRecordCursorState;
        FIELD_REF(u8, activeRange, 0x75) = 1;

        activeModeWork = scratchpadWorkPointer;
        activeModeWork[4] = 1;
      } else {
        inactiveGuardWork = scratchpadWorkPointer;
        if (inactiveGuardWork[0x0A] != 0) {
          inactiveRange = workRecordCursorState;
          FIELD_REF(u8, inactiveRange, 0x75) = 0;

          inactiveMotionWork = scratchpadWorkPointer;
          FIELD_REF(s32, inactiveMotionWork, 0x10) = -1;
          FIELD_REF(s32, inactiveMotionWork, 0x0C) = 0;
          inactiveMotionWork[4] = 2;
        }
      }
    }

    roll = rand();
    nextCountdownWork = scratchpadWorkPointer;
    nextCountdownWork[9] = (u8)((8 - level) * ((roll & 3) + 1));
  } else {
    countdownSelectionWork[9] = (u8)(countdownSelectionWork[9] - 1);

    countdownRange = workRecordCursorState;
    delta = FIELD_REF(s8, countdownRange, 0x75);
    reference = delta;
    if (reference > 0) {
      if ((D_80143E6C & 0x0F) == 0) {
        countdownGuardWork = scratchpadWorkPointer;
        if (FIELD_REF(s32, countdownGuardWork, 0x10) >= 0) {
          limit = countdownRange->limit_8C;
          countdownCurrent = countdownRange->value_8E;
          if (countdownCurrent < (limit >> 1)) {
            adjustClampCurrentRange((s8)reference);
          }
        }
      }
    } else if ((D_80143E6C & 1) != 0) {
      adjustClampCurrentRange((s8)delta);
    }

    accumulatedAngleWork = scratchpadWorkPointer;
    accumulatedMotion = FIELD_REF(u32, accumulatedAngleWork, 0x10) +
                        FIELD_REF(u32, accumulatedAngleWork, 0x1C);
    accumulatedAngleWork[0x0A] = (u8)(accumulatedAngleWork[0x0A] + accumulatedMotion);
  }

  boundedAngleWork = scratchpadWorkPointer;
  sampledAngle = (s8)boundedAngleWork[0x0A];
  if (sampledAngle >= -0x30) {
    retainedAngle = (u8)sampledAngle;
    if (sampledAngle < 0x31) {
      selectedAngle = retainedAngle;
    } else {
      selectedAngle = 0x30;
    }
  } else {
    selectedAngle = 0xD0;
  }
  boundedAngleWork[0x0A] = selectedAngle;

  if (viewGateState == 0) {
    viewScaleState = 0;
  }

  outwardConditionWork = scratchpadWorkPointer;
  outwardReference = workOffsetReferenceState;
  outwardAngle = (s8)outwardConditionWork[0x0A];
  if (outwardAngle > outwardReference && FIELD_REF(s32, outwardConditionWork, 0x10) > 0) {
    position = FIELD_REF(s32, outwardConditionWork, 0x38);
    outwardTimer = FIELD_REF(s16, outwardConditionWork, 0x3E);
    do {
      FIELD_REF(u32, outwardConditionWork, 0x38) = (u32)position - 0x1000u;
    } while (0);
    outwardTimerNegative = outwardTimer < 0;
    timerValue = outwardTimer;
    if (outwardTimerNegative) {
      timerValue += 8;
      FIELD_REF(u16, outwardConditionWork, 0x3E) = (u16)timerValue;
    }

    outwardPositionWork = scratchpadWorkPointer;
    publishedOutwardPosition = FIELD_REF(s32, outwardPositionWork, 0x38);
    if (publishedOutwardPosition > 0x150000) {
      viewScaleState = 0x10;
      outwardPositionOutput = &D_8014930C;
      *outwardPositionOutput = (u32)publishedOutwardPosition;
      if (publishedOutwardPosition > 0x3C0000) {
        *outwardPositionOutput = 0x3C0000;
      }
    }

    outwardVelocityWork = scratchpadWorkPointer;
    initialOutwardVelocity = FIELD_REF(s32, outwardVelocityWork, 0x0C);
    if (initialOutwardVelocity < 0) {
      if (FIELD_REF(s32, outwardVelocityWork, 0x34) <= 0x60000) {
        FIELD_REF(u32, outwardVelocityWork, 0x0C) = 0u - (u32)initialOutwardVelocity;
        outwardVelocityWork = scratchpadWorkPointer;
      }
    } else {
      if (initialOutwardVelocity > 0) {
        if (FIELD_REF(s32, outwardVelocityWork, 0x34) > 0x13FFFF) {
          FIELD_REF(u32, outwardVelocityWork, 0x0C) = 0u - (u32)initialOutwardVelocity;
        }
      } else {
        FIELD_REF(s32, outwardVelocityWork, 0x0C) = 0;
      }
      outwardVelocityWork = scratchpadWorkPointer;
    }

    FIELD_REF(u32, outwardVelocityWork, 0x34) =
        FIELD_REF(u32, outwardVelocityWork, 0x34) +
        FIELD_REF(u32, outwardVelocityWork, 0x0C);
    classificationVelocity = FIELD_REF(s32, outwardVelocityWork, 0x0C);
    if (classificationVelocity < -0x800) {
      outwardVelocityWork[8] = 0;
    } else if (classificationVelocity > 0x800) {
      outwardVelocityWork[8] = 2;
    } else {
      outwardVelocityWork[8] = 1;
    }
  } else {
    inwardConditionWork = scratchpadWorkPointer;
    inwardReference = workOffsetReferenceState;
    if ((s8)inwardConditionWork[0x0A] < inwardReference && transitionStatusState < 0) {
      do {
        denominator = 0x3E - FIELD_REF(s16, inwardConditionWork, 0x3A);
      } while (0);
      numerator =
          (s32)(0xF0000u - FIELD_REF(u32, inwardConditionWork, 0x34));
      numerator >>= 4;
      if (denominator != 0) {
        denominator = numerator / denominator;
        FIELD_REF(s32, inwardConditionWork, 0x0C) = denominator;
        if (denominator >= -0x1000) {
          if (denominator < 0x1001) {
            selectedInwardVelocity = denominator;
          } else {
            selectedInwardVelocity = 0x1000;
          }
        } else {
          selectedInwardVelocity = -0x1000;
        }
        FIELD_REF(s32, inwardConditionWork, 0x0C) = selectedInwardVelocity;
      } else {
        FIELD_REF(s32, inwardConditionWork, 0x0C) = 0;
      }

      inwardConditionWork = scratchpadWorkPointer;
      inwardStepPosition = FIELD_REF(s32, inwardConditionWork, 0x34);
      velocity = FIELD_REF(s32, inwardConditionWork, 0x0C);
      do {
        denominator = FIELD_REF(s16, inwardConditionWork, 0x3E);
        FIELD_REF(u32, inwardConditionWork, 0x34) = (u32)inwardStepPosition + (u32)velocity;
      } while (0);
      inwardTimerNegative = denominator < 0;
      timerValue = denominator;
      if (inwardTimerNegative) {
        timerValue += 8;
        FIELD_REF(s16, inwardConditionWork, 0x3E) = (s16)timerValue;
      }

      inwardPositionWork = scratchpadWorkPointer;
      publishedInwardPosition = (s32)(FIELD_REF(u32, inwardPositionWork, 0x38) + 0x1000u);
      FIELD_REF(s32, inwardPositionWork, 0x38) = publishedInwardPosition;
      if (publishedInwardPosition > 0x150000) {
        u16 indicatorValue;
        s32 maximumInwardPosition;
        do {
          inwardPositionOutput = &D_8014930C;
        } while (0);
        do {
          indicatorValue = 0x10;
          maximumInwardPosition = 0x3C0000;
        } while (0);
        viewScaleState = indicatorValue;
        *inwardPositionOutput = (u32)publishedInwardPosition;
        if (publishedInwardPosition > maximumInwardPosition) {
          *inwardPositionOutput = (u32)maximumInwardPosition;
        }
      }

      inwardModeWork = scratchpadWorkPointer;
      if (inwardModeWork[4] != 0) {
        inwardModeWork[8] = 5;
      } else {
        inwardModeWork[8] = 1;
      }
    }
  }

  stepSelectionWork = scratchpadWorkPointer;
  stepSelectionWork[0x2A] = D_801E2330[stepSelectionWork[8]].byte_01;

  requestSelectionWork = scratchpadWorkPointer;
  func_8014D8D4(D_801E2330[requestSelectionWork[8]].request_00);
  advanceFrontWorkSequence();
}
