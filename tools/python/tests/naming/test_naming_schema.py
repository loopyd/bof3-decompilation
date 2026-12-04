"""Semantic-name grammar: caps, prohibitions and the placeholder exemption."""

from __future__ import annotations

from harness.naming import schema


TOKENS = schema.token_index(
    ["emi/bmagic/magic001/00", "emi/world02/area108/14", "emi/plchar/plp467/00"]
)


def report(name: str, **kwargs) -> schema.NameReport:
    return schema.name_report(name, tokens_by_target=TOKENS, **kwargs)


def test_name_tokens_keeps_digits_in_their_token() -> None:
    assert schema.name_tokens("DrawBand64At") == ("Draw", "Band64", "At")
    assert schema.name_tokens("func_80100000") == ("func", "80100000")


def test_target_token_is_composed_from_the_overlay_id() -> None:
    assert schema.target_tokens("emi/bmagic/magic001/00") == (
        "Magic00100",
        "BmagicMagic00100",
    )
    assert schema.target_tokens("emi/battle/batl_end/00") == (
        "BatlEnd00",
        "BattleBatlEnd00",
    )
    assert schema.target_token("emi/world02/area108/14") == "Area10814"
    assert schema.target_tokens("exe/slus_004_22") == ()
    assert schema.target_token("exe/logo") is None


def test_short_descriptive_name_passes() -> None:
    assert report("renderDrawQuadBand", target="emi/bmagic/magic001/00").passed


def test_identifier_case_follows_the_owned_filename() -> None:
    assert report("RenderDrawQuadBand").violations == ("case",)
    assert report("g_battle_work").violations == ()
    assert report("WEAPON_OBJECTS").violations == ()


def test_caps_are_reported() -> None:
    too_many_tokens = report("advanceWorkByteAndReparkOnRandomValue")
    assert too_many_tokens.violations == ("tokens", "size-word")
    exactly_four = report("stateAdvanceWorkByte2")
    assert exactly_four.violations == ("size-word",)
    too_long = report("rendertranslucentgouraudquadbandstreamarraybuffer")
    assert too_long.violations == ("length",)


def test_category_denylist_is_refused() -> None:
    assert report("helperAdvanceWorkByte").violations == ("category", "size-word")


def test_own_and_foreign_target_tokens_are_refused() -> None:
    own = report("stateAdvanceBmagicMagic00100", target="emi/bmagic/magic001/00")
    assert "own-token" in own.violations
    assert "family-fragment" in own.violations
    foreign = report("stateAdvanceWorld02Area10814", target="emi/bmagic/magic001/00")
    assert "foreign-token" in foreign.violations


def test_address_suffix_is_refused() -> None:
    assert report("stateAdvanceWorkByte_801EEFA4").violations == (
        "size-word",
        "address",
    )


def test_raw_placeholder_is_judged_like_any_other_name() -> None:
    # A placeholder claims nothing but its address, so the address rule applies.
    assert report("func_801EEFA4", target="emi/bmagic/magic001/00").violations == (
        "category",
        "address",
    )
    assert report("D_801CE404", target="emi/plchar/plp467/00").violations == (
        "address",
    )
    assert report("T_801CE404", target="emi/plchar/plp467/00").violations == (
        "address",
    )


def test_spelled_positions_are_refused() -> None:
    assert report("headerRunEntryTwo").violations == ("ordinal",)
    assert report("overlayHandlerTwentyFive").violations == ("ordinal",)
    assert report("handlersLastEntry").violations == ("ordinal",)
    assert report("dispatchSecondLevelFrame").violations == ("ordinal",)
    # A digit tail is a different claim: only that one can be licensed by shape.
    assert report("stateAdvanceWorkByte2").violations == ("size-word",)


def test_roman_numerals_are_refused() -> None:
    assert report("phaseIV").violations == ("roman",)
    assert report("channelXII").violations == ("roman",)
    # One letter names a coordinate, index or size here, not a position.
    assert report("countdownEntryXOffsets").violations == ()
    assert report("renderVelocityV").violations == ()


def test_position_spelling_names_the_claim() -> None:
    assert schema.position_spelling("headerRunEntryTwo") == "ordinal"
    assert schema.position_spelling("phaseIV") == "roman"
    assert schema.position_spelling("renderDrawQuadBand") is None
    assert schema.position_spelling("stateAdvanceWorkByte2") is None


def test_data_role_word_is_required_only_for_proved_data() -> None:
    assert report("dispatchWorkByte", kind="data").violations == ("size-word", "role")
    assert report("dispatchWorkTable", kind="data").passed
    assert report("dispatchWorkByte", kind="function").violations == ("size-word",)
    assert report("dispatchWorkByte").violations == ("size-word",)


def test_violation_order_is_stable() -> None:
    name = "helperAdvanceWorkByteAndReparkBmagicMagic00100_801EEFA4"
    assert report(name, target="emi/bmagic/magic001/00").violations == (
        "length",
        "tokens",
        "category",
        "size-word",
        "address",
        "own-token",
        "family-fragment",
    )


def test_index_covers_only_overlay_targets() -> None:
    rows = schema.token_index(["emi/plchar/plp467/00", "exe/logo"])
    assert rows == {"emi/plchar/plp467/00": ("Plp46700", "PlcharPlp46700")}
