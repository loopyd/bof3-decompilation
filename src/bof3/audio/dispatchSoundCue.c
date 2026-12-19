#include "bof3/core/slus_internal.h"

/* PsyQ 4.7 libsnd.h official prototypes (declared directly: libsnd.h
 * conflicts with reviewed declarations in symbols/functions.h). */
extern short SsUtKeyOnV(short voice, short vabId, short prog, short tone,
                        short note, short fine, short voll, short volr);
extern short SsUtSetDetVVol(short, short, short);

/* @behavior Sound cue dispatcher: runs a per-cue handler, eases channel
 * volumes while a fade is active, and keys on/upvolumes cue channels via
 * PsyQ SsUtKeyOnV/SsUtSetDetVVol.
 * @source 0x8015DF18
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchSoundCue(u32 cue_id) {

  u32 saved;
  s32 hi;
  s32 lo8;
  s32 lo;
  s16 result;
  s32 shifted;
  s32 fade;
  s32 product;

  s32 top;

  hi = (cue_id & 0xF00) >> 8;
  lo8 = cue_id & 0xFF;
  currentCueHandlerState = (s16)hi;
  currentCueRowState = (s16)lo8;
  saved = cue_id;
  soundCueHandlerTable[hi](cue_id);

  if (cueVolumeEnableState == 0x80) {
    switch (cueLayerCountState) {
    case 3:
      fade = outerFadeState;
      lo = outerLeftVolumeState * (0x80 - fade);
      if (lo < 0) {
        lo += 0x7F;
      }
      outerLeftVolumeState = (s16)(lo >> 7);
      product = outerRightVolumeState * fade;
      fade = product;
      shifted = fade >> 7;
      if (fade < 0) {
        fade += 0x7F;
        shifted = fade >> 7;
      }
      outerRightVolumeState = (s16)shifted;
      /* fallthrough */
    case 2:
      fade = middleFadeState;
      lo = middleLeftVolumeState * (0x80 - fade);
      if (lo < 0) {
        lo += 0x7F;
      }
      middleLeftVolumeState = (s16)(lo >> 7);
      product = middleRightVolumeState * fade;
      fade = product;
      shifted = fade >> 7;
      if (fade < 0) {
        fade += 0x7F;
        shifted = fade >> 7;
      }
      middleRightVolumeState = (s16)shifted;
      /* fallthrough */
    case 1:
      fade = innerFadeState;
      lo = innerLeftVolumeState * (0x80 - fade);
      if (lo < 0) {
        lo += 0x7F;
      }
      innerLeftVolumeState = (s16)(lo >> 7);
      product = innerRightVolumeState * fade;
      fade = product;
      shifted = fade >> 7;
      if (fade < 0) {
        fade += 0x7F;
        shifted = fade >> 7;
      }
      innerRightVolumeState = (s16)shifted;
      /* fallthrough */
    case 0:
      fade = baseFadeState;
      lo = channelLeftVolumeState * (0x80 - fade);
      if (lo < 0) {
        lo += 0x7F;
      }
      channelLeftVolumeState = (s16)(lo >> 7);
      product = channelRightVolumeState * fade;
      fade = product;
      shifted = fade >> 7;
      if (fade < 0) {
        fade += 0x7F;
        shifted = fade >> 7;
      }
      channelRightVolumeState = (s16)shifted;
    }
    top = saved & 0xF000;
    if (top == 0) {
      cueLeftVolumeState = 0x17FF;
      cueRightVolumeState = 0x17FF;
    }
  }

  if (cueVoiceGateState == 0) {
    switch (cueLayerCountState) {
    case 3:
      result = SsUtKeyOnV(outerVoiceState, cueVabIdState, outerProgramState,
                          outerToneState, outerNoteState,
                          outerFineState, outerLeftVolumeState,
                          outerRightVolumeState);
      outerVoiceHandleState = result;
      if (cueVolumeEnableState == 0x80) {
        SsUtSetDetVVol(result, cueLeftVolumeState, cueRightVolumeState);
      }
      /* fallthrough */
    case 2:
      result = SsUtKeyOnV(middleVoiceState, cueVabIdState, middleProgramState,
                          middleToneState, middleNoteState,
                          middleFineState, middleLeftVolumeState,
                          middleRightVolumeState);
      middleVoiceHandleState = result;
      if (cueVolumeEnableState == 0x80) {
        SsUtSetDetVVol(result, cueLeftVolumeState, cueRightVolumeState);
      }
      /* fallthrough */
    case 1:
      result = SsUtKeyOnV(innerVoiceState, cueVabIdState, innerProgramState,
                          innerToneState, innerNoteState,
                          innerFineState, innerLeftVolumeState,
                          innerRightVolumeState);
      innerVoiceHandleState = result;
      if (cueVolumeEnableState == 0x80) {
        SsUtSetDetVVol(result, cueLeftVolumeState, cueRightVolumeState);
      }
      /* fallthrough */
    case 0:
      result = SsUtKeyOnV(channelVoiceState, cueVabIdState, channelProgramState,
                          channelToneState, channelNoteState,
                          channelFineState, channelLeftVolumeState,
                          channelRightVolumeState);
      keyOnResultState = result;
      if (cueVolumeEnableState == 0x80) {
        SsUtSetDetVVol(result, cueLeftVolumeState, cueRightVolumeState);
      }
      cueVoiceGateState = -1;
      acceptedCueVoiceState = (u16)channelVoiceState;
      previousCueArbitrationState = currentCueArbitrationState;
      return;
    }
    return;
  }

  if ((s16)acceptedCueVoiceState != channelVoiceState) {
    switch (cueLayerCountState) {
    case 3:
      result = SsUtKeyOnV(outerVoiceState, cueVabIdState, outerProgramState,
                          outerToneState, outerNoteState,
                          outerFineState, outerLeftVolumeState,
                          outerRightVolumeState);
      outerVoiceHandleState = result;
      if (cueVolumeEnableState == 0x80) {
        SsUtSetDetVVol(result, cueLeftVolumeState, cueRightVolumeState);
      }
      /* fallthrough */
    case 2:
      result = SsUtKeyOnV(middleVoiceState, cueVabIdState, middleProgramState,
                          middleToneState, middleNoteState,
                          middleFineState, middleLeftVolumeState,
                          middleRightVolumeState);
      middleVoiceHandleState = result;
      if (cueVolumeEnableState == 0x80) {
        SsUtSetDetVVol(result, cueLeftVolumeState, cueRightVolumeState);
      }
      /* fallthrough */
    case 1:
      result = SsUtKeyOnV(innerVoiceState, cueVabIdState, innerProgramState,
                          innerToneState, innerNoteState,
                          innerFineState, innerLeftVolumeState,
                          innerRightVolumeState);
      innerVoiceHandleState = result;
      if (cueVolumeEnableState == 0x80) {
        SsUtSetDetVVol(result, cueLeftVolumeState, cueRightVolumeState);
      }
      /* fallthrough */
    case 0:
      result = SsUtKeyOnV(channelVoiceState, cueVabIdState, channelProgramState,
                          channelToneState, channelNoteState,
                          channelFineState, channelLeftVolumeState,
                          channelRightVolumeState);
      keyOnResultState = result;
      if (cueVolumeEnableState == 0x80) {
        SsUtSetDetVVol(result, cueLeftVolumeState, cueRightVolumeState);
      }
      acceptedCueVoiceState = (u16)channelVoiceState;
      previousCueArbitrationState = currentCueArbitrationState;
    }
    return;
  }

  if ((s16)previousCueArbitrationState <= (s16)currentCueArbitrationState) {
    switch (cueLayerCountState) {
    case 3:
      result = SsUtKeyOnV(outerVoiceState, cueVabIdState, outerProgramState,
                          outerToneState, outerNoteState,
                          outerFineState, outerLeftVolumeState,
                          outerRightVolumeState);
      outerVoiceHandleState = result;
      if (cueVolumeEnableState == 0x80) {
        SsUtSetDetVVol(result, cueLeftVolumeState, cueRightVolumeState);
      }
      /* fallthrough */
    case 2:
      result = SsUtKeyOnV(middleVoiceState, cueVabIdState, middleProgramState,
                          middleToneState, middleNoteState,
                          middleFineState, middleLeftVolumeState,
                          middleRightVolumeState);
      middleVoiceHandleState = result;
      if (cueVolumeEnableState == 0x80) {
        SsUtSetDetVVol(result, cueLeftVolumeState, cueRightVolumeState);
      }
      /* fallthrough */
    case 1:
      result = SsUtKeyOnV(innerVoiceState, cueVabIdState, innerProgramState,
                          innerToneState, innerNoteState,
                          innerFineState, innerLeftVolumeState,
                          innerRightVolumeState);
      innerVoiceHandleState = result;
      if (cueVolumeEnableState == 0x80) {
        SsUtSetDetVVol(result, cueLeftVolumeState, cueRightVolumeState);
      }
      /* fallthrough */
    case 0:
      result = SsUtKeyOnV(channelVoiceState, cueVabIdState, channelProgramState,
                          channelToneState, channelNoteState,
                          channelFineState, channelLeftVolumeState,
                          channelRightVolumeState);
      keyOnResultState = result;
      if (cueVolumeEnableState == 0x80) {
        SsUtSetDetVVol(result, cueRightVolumeState, cueRightVolumeState);
      }
      acceptedCueVoiceState = (u16)channelVoiceState;
      previousCueArbitrationState = currentCueArbitrationState;
    }
    return;
  }

  cue_id = (s32)(s16)acceptedCueVoiceState;
  if (voiceKeyStatusTable[(s32)cue_id] == 0) {
    switch (cueLayerCountState) {
    case 3:
      result = SsUtKeyOnV(outerVoiceState, cueVabIdState, outerProgramState,
                          outerToneState, outerNoteState,
                          outerFineState, outerLeftVolumeState,
                          outerRightVolumeState);
      outerVoiceHandleState = result;
      if (cueVolumeEnableState == 0x80) {
        SsUtSetDetVVol(result, cueLeftVolumeState, cueRightVolumeState);
      }
      /* fallthrough */
    case 2:
      result = SsUtKeyOnV(middleVoiceState, cueVabIdState, middleProgramState,
                          middleToneState, middleNoteState,
                          middleFineState, middleLeftVolumeState,
                          middleRightVolumeState);
      middleVoiceHandleState = result;
      if (cueVolumeEnableState == 0x80) {
        SsUtSetDetVVol(result, cueLeftVolumeState, cueRightVolumeState);
      }
      /* fallthrough */
    case 1:
      result = SsUtKeyOnV(innerVoiceState, cueVabIdState, innerProgramState,
                          innerToneState, innerNoteState,
                          innerFineState, innerLeftVolumeState,
                          innerRightVolumeState);
      innerVoiceHandleState = result;
      if (cueVolumeEnableState == 0x80) {
        SsUtSetDetVVol(result, cueLeftVolumeState, cueRightVolumeState);
      }
      /* fallthrough */
    case 0:
      result = SsUtKeyOnV(channelVoiceState, cueVabIdState, channelProgramState,
                          channelToneState, channelNoteState,
                          channelFineState, channelLeftVolumeState,
                          channelRightVolumeState);
      keyOnResultState = result;
      if (cueVolumeEnableState == 0x80) {
        SsUtSetDetVVol(result, cueLeftVolumeState, cueRightVolumeState);
      }
      acceptedCueVoiceState = (u16)channelVoiceState;
      previousCueArbitrationState = currentCueArbitrationState;
    }
  }
}
