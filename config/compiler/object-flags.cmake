# Per-object compiler-flag overrides for BOF3 lifts.
#
# The canonical build compiles every C source with BOF3_CFLAGS
# (-O2 -G0 -funsigned-char -msoft-float -gcoff). Some originals were compiled at
# a different profile; for those, record the verified profile here so the object
# actually builds with it. Sources without an entry keep the canonical flags.
#
# Key: source path relative to src/, sanitized (every non-alphanumeric byte ->
# underscore), prefixed with BOF3_OBJFLAGS_. This mirrors CMake's
# string(MAKE_C_IDENTIFIER ...) and the parser in
# tools/python/harness/commands/compile_commands.py, so the build and the
# compile database stay in sync.
#
# Value: a bin/harness lift flag-search candidate that REPLACES the canonical -O level and
# appends scheduling flags (the canonical -G0/-funsigned-char/... base is kept).
#
# Add an entry ONLY after `bin/harness lift flag-search TARGET@0xADDR` reports the profile as
# an exact byte-match, then re-confirm with `bin/harness lift byte-match TARGET@0xADDR`.
#
# Format:  set(BOF3_OBJFLAGS_<sanitized_src_relative_path> <flags...>)
# Example: set(BOF3_OBJFLAGS_emi_etc_game_01_armFadeDelay_c -O1)
#
# Per-object compiler variant override:
#   set(BOF3_OBJCOMPILER_<sanitized_src_relative_path> <catalog-id>)
# The <catalog-id> must match an entry in config/compiler/variants.json.
# CMake wraps the compile command in `cmake -E env PSX_GCC=<verified-path>`
# when this is set. No entry means canonical gcc-2.7.2-psx is used.

# computeAverageLocalValue retains the original signed division checks, including break 7
# and break 6. The selector-specific flag search verified this expansion.
set(BOF3_OBJFLAGS_bof3_battle_computeAverageLocalValue_c -O2 -Wa,--expand-div)

set(BOF3_OBJFLAGS_bof3_ui_armFadeDelay_c -O1)

# preDispatchGate keeps &GAME_FRONT_INPUT_GATE in a base register and reaches the
# nearby front-state fields as negative displacements (lhu/sh -0xF3/-0x23/-0x13).
# The canonical second CSE pass (-frerun-cse-after-loop, implied by -O2) folds
# `front_gate - 0xF3` (front_gate is the fixed address &GAME_FRONT_INPUT_GATE)
# into a fresh symbol-relative lui+lhu per access. Disabling that pass keeps the
# access register-relative off the single base, matching the original byte-for-
# byte with no register pinning. Verified by bin/harness lift flag-search (100% exact).
set(BOF3_OBJFLAGS_bof3_ui_preDispatchGate_c -O2 -fno-rerun-cse-after-loop)

# pickRandomUnblockedId (battle/03) uses a signed modulo (rand() % count) whose original expansion
# includes the full MIPS division-trap sequence (break 7 / break 6). The
# canonical maspsx pass omits these traps; --expand-div restores them.
# Verified by bin/harness lift flag-search (no -O variant matches) + manual maspsx test.
set(BOF3_OBJFLAGS_bof3_battle_pickRandomUnblockedId_c -O2 -Wa,--expand-div)

# pickRandomUnblockedId is a byte-identical duplicate of pickRandomUnblockedId (battle/03).
# Same signed modulo (rand() % count) requiring --expand-div for the MIPS
# division-trap sequence.
set(BOF3_OBJFLAGS_bof3_battle_pickRandomUnblockedId2_c -O2 -Wa,--expand-div)

# markBattlersMeetingOpposing keeps the original's signed division-trap
# sequences (break 7 / break 6). This object-local assembler expansion restores
# those exact checks. /* @source 0x801DB058 */
set(BOF3_OBJFLAGS_bof3_battle_markBattlersMeetingOpposing_c -O2 -Wa,--expand-div)

# calculateScaledValueAmount scales a slot amount with a signed division whose original
# expansion keeps the full MIPS division-trap sequence (break 7 / break 6).
# The canonical maspsx pass omits those traps; --expand-div restores them.
# /* @source 0x801E0ABC */
set(BOF3_OBJFLAGS_bof3_world_calculateScaledValueAmount_c -O2 -Wa,--expand-div)

# These AREA030 objects retain the original signed-division checks (break 7 / break 6).
set(BOF3_OBJFLAGS_bof3_world_initializeSelectedColumnCounts_c -O2 -Wa,--expand-div)
set(BOF3_OBJFLAGS_bof3_world_stateMotionStepMode_c -O2 -Wa,--expand-div)

# The scroll updater retains the original signed-division checks (break 7 / break 6).
# The selector-specific expansion check verified the complete function.
set(BOF3_OBJFLAGS_bof3_world_stateComputeScrollStep_c -O2 -Wa,--expand-div)

# Renderer and state selectors retain the original signed-division trap expansions.
set(BOF3_OBJFLAGS_bof3_world_renderLevelBandQuads_c -O2 -Wa,--expand-div)
set(BOF3_OBJFLAGS_bof3_world_renderLevelSteppedQuads_c -O2 -Wa,--expand-div)
set(BOF3_OBJFLAGS_bof3_world_stateSeedSlotRate_c -O2 -Wa,--expand-div)

# renderRotatedPanelGrid (emi/world04/area196/13 0x801F3030) divides the
# second-loop quad size by the shared halfword D_8014932C plus 0x1194, and the
# original keeps the full MIPS signed-division trap sequences (break 7 and
# break 6) at 0x801F3638 through 0x801F365C. The canonical maspsx pass omits
# those checks; --expand-div restores the exact expansion.
set(BOF3_OBJFLAGS_bof3_world_renderRotatedPanelGrid_c -O2 -Wa,--expand-div)

# copyCurrentBattlerQueued reloads the scratchpad work-pointer cell per access as a fresh
# lui+lw pair; the canonical -G0 build CSEs the cell address into one
# lui+addiu register. With -G4 the small-data threshold keeps the access
# split per load, matching the original byte-for-byte.
# Verified by bin/harness lift flag-search (100% exact; -G8 also exact).
set(BOF3_OBJFLAGS_bof3_battle_copyCurrentBattlerQueued_c -O2 -G4)

# resetSelectionState hoists the single call's argument setup (move a0,zero) to the
# top of the entry block, so the jal delay slot gets a nop instead of the move.
# The original was built without the pre-reload scheduler. Disabling instruction
# scheduling restores the original order; every clean-C shape tried (u8/u16/u32 arg
# local, block-scoped stores) stays at 61/64, so this is a build-profile lever, not
# a source ceiling. /* @source 0x801970EC */
# Verified by bin/harness lift flag-search (100.00% exact; canonical -O2 is 95.31%).
set(BOF3_OBJFLAGS_bof3_ui_resetSelectionState_c -O2 -fno-schedule-insns)
set(BOF3_OBJCOMPILER_bof3_audio_dispatchSoundCue_c gcc-2.6.3-psx)

# renderEntryValueLine keeps the original's unsigned division-trap sequence (break 7);
# the original expands `divu zero,v0,v1` into bnez/nop/break 0x7 + mflo at
# 0x801D1BD0..0x801D1BDC. The canonical maspsx pass omits that check, so the
# clean-C shape matches everywhere except the three-instruction expansion.
# --expand-div restores the exact expansion. /* @source 0x801D1B28 */
# Verified by bin/harness lift flag-search (see lane w1-l4).
set(BOF3_OBJFLAGS_bof3_ui_renderEntryValueLine_c -O2 -Wa,--expand-div)

# initWorkCursorMotion and advanceWorkCursorMotion keep the original signed
# division-trap sequences (break 7 / break 6) in the three staged divisions of
# 0x801FD3BC and the 0x10 division of 0x801FD568. The canonical maspsx pass
# omits those checks; --expand-div restores the same expansion used by the
# other signed-division lifts above. /* @source 0x801FD3BC, 0x801FD568 */
set(BOF3_OBJFLAGS_bof3_scenario_initWorkCursorMotion_c -O2 -Wa,--expand-div)
set(BOF3_OBJFLAGS_bof3_scenario_advanceWorkCursorMotion_c -O2 -Wa,--expand-div)

# seedWorkStepVector (emi/world02/area111/13 0x801F3D3C) divides two coordinate
# deltas and a signed distance delta by 0x20, and the original keeps the full
# MIPS signed-division trap sequences (break 7 / break 6). The canonical maspsx
# pass omits those checks; --expand-div restores them.
set(BOF3_OBJFLAGS_bof3_world_seedWorkStepVector_c -O2 -Wa,--expand-div)

# armWorkMotionPhase (emi/world02/area099/13 0x801F2E9C) divides 16 by the shared
# page byte and two scaled speeds by four times the record phase byte; the
# original keeps the full MIPS signed-division trap sequences (break 7 / break 6)
# around all three divisions. The canonical maspsx pass omits those checks;
# --expand-div restores them. /* @source 0x801F2E9C */
set(BOF3_OBJFLAGS_bof3_world_armWorkMotionPhase_c -O2 -Wa,--expand-div)

# computeWorkRampValues (emi/etc/shisu/00 0x801D1EE8) divides four scaled ratios and
# closes with a /100 of their weighted sum; the original keeps the full MIPS
# signed-division trap sequences (break 7 / break 6) around all six divisions.
# The canonical maspsx pass omits those checks; --expand-div restores the exact
# expansion used by the signed-division lifts above.
# /* @source 0x801D1EE8 */
set(BOF3_OBJFLAGS_bof3_ui_computeWorkRampValues_c -O2 -Wa,--expand-div)

# publishAverageEligibleDistance (emi/bmagic/magic048/03 0x801EF6A0) closes by
# dividing the accumulated signed halfword sum by the available-record count, and
# the original keeps the full MIPS signed-division trap sequences (break 7 / break
# 6). The canonical maspsx pass omits those checks; --expand-div restores them.
set(BOF3_OBJFLAGS_bof3_bmagic_publishAverageEligibleDistance_c -O2 -Wa,--expand-div)

# computeLevelExpProgress (emi/etc/bate/00 0x801D504C) closes with an unsigned
# division whose original keeps the MIPS division-trap expansion (divu, bnez,
# nop, break 7) at 0x801D50B0..0x801D50BC. The canonical maspsx pass omits that
# check and measures 140 bytes against the original 156, exactly the four
# missing trap instructions; --expand-div restores the expansion used by the
# other division lifts above. /* @source 0x801D504C */
set(BOF3_OBJFLAGS_bof3_ui_computeLevelExpProgress_c -O2 -Wa,--expand-div)
