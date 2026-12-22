use bof3_text::catalog::{Layout, Selector, Source, select};
use bof3_text::codecs::{decode, encode};
use bof3_text::interchange::{export, repack, validate};
use bof3_text::verification::verify;
use bof3_text::{ErrorKind, Result};

fn archive() -> Vec<u8> {
    let payload = [6, 0, 12, 0, 12, 0, b'A', 5, b'X', b'B', 0, 0, b'B', 0, 0];
    let mut bytes = vec![0; 4096];
    bytes[0] = 1;
    bytes[8..16].copy_from_slice(b"MATH_TBL");
    bytes[16] = payload.len() as u8;
    bytes[20..24].copy_from_slice(&0x8001_0000u32.to_le_bytes());
    bytes[2048..2048 + payload.len()].copy_from_slice(&payload);
    bytes[4095] = 0xdd;
    bytes
}

#[test]
fn codecs_preserve_unknown_bytes_and_check_choice_operands() -> Result<()> {
    let bytes = [0x14, 0x01, 0x00, 0xff, 0x09, 0x00, 0x04];
    let text = decode(&bytes);
    assert_eq!(
        text,
        "{choice(0x01, 0x00, 0xff)}{byte(0x09)}{end}{byte(0x04)}"
    );
    assert_eq!(encode(&text)?, bytes);
    for invalid in ["{choice(1,2)}", "{choice(1,2,256)}", "{name(-1)}", "λ"] {
        assert_eq!(encode(invalid).unwrap_err().kind(), ErrorKind::Codec);
    }
    Ok(())
}

#[test]
fn a_caller_can_change_a_shared_bank_only_if_both_rows_agree() -> Result<()> {
    let bytes = archive();
    let source = Source::new("test.EMI", &bytes)?;
    let selection = select(&[source], &Selector::default())?;
    assert_eq!(selection.layout(), Layout::Dialogue);
    let document = export(&selection)?;
    validate(source, &document)?;
    assert_eq!(repack(source, &document)?, bytes);
    let mut edit: serde_json::Value = serde_json::from_slice(&document)?;
    edit["banks"][0][1]["text"] = "C{end}".into();
    let error = repack(source, &serde_json::to_vec(&edit)?).unwrap_err();
    assert_eq!(error.kind(), ErrorKind::Conflict);
    assert_eq!(error.diagnostic().rows, [2, 3]);
    edit["banks"][0][2]["text"] = "C{end}".into();
    let changed = serde_json::to_vec(&edit)?;
    let rebuilt = repack(source, &changed)?;
    let mut expected = bytes.clone();
    expected[2060] = b'C';
    assert_eq!(rebuilt, expected);
    assert!(verify(source, &changed, &rebuilt)?.matches);
    assert!(!verify(source, &changed, &bytes)?.matches);
    let another = Source::new("other.EMI", &bytes)?;
    assert_eq!(
        select(&[source, another], &Selector::default())
            .unwrap_err()
            .kind(),
        ErrorKind::Ambiguous
    );
    assert_eq!(
        repack(another, &document).unwrap_err().kind(),
        ErrorKind::Stale
    );
    Ok(())
}

#[test]
fn a_command_can_split_a_phrase_but_operands_and_adjacent_rows_are_opaque() -> Result<()> {
    use bof3_text::{
        analysis,
        search::{self, SearchOptions, Span},
    };
    let bytes = archive();
    let source = Source::new("memory.EMI", &bytes)?;
    let selector = Selector {
        row: Some(1),
        ..Default::default()
    };
    let selected = select(&[source], &selector)?;
    let report = analysis::analyze(&selected)?;
    assert_eq!(report.rows.len(), 1);
    let row = &report.rows[0];
    assert_eq!((row.file_offset, row.capacity), (Some(2054), 6));
    assert_eq!(row.commands[0].operands, [b'X']);
    assert_eq!(encode(&row.text)?, bytes[2054..2060]);
    let query = |text: &str| {
        search::search(
            &[source],
            &SearchOptions {
                grep: text.to_owned(),
                ..Default::default()
            },
        )
    };
    for text in ["AB", "A B"] {
        let hits = query(text)?;
        assert_eq!(hits.len(), 1);
        assert_eq!(hits[0].hit.row, 1);
        assert_eq!(
            hits[0].hit.literal_spans,
            [
                Span {
                    offset: 2054,
                    length: 1
                },
                Span {
                    offset: 2057,
                    length: 1
                }
            ]
        );
    }
    for text in ["X", "color", "end", "BB"] {
        assert!(query(text)?.is_empty());
    }
    let shared = analysis::analyze(&select(
        &[source],
        &Selector {
            row: Some(3),
            ..Default::default()
        },
    )?)?;
    assert_eq!(shared.rows[0].shared_rows, [2, 3]);
    Ok(())
}

#[test]
fn stale_inputs_policy_and_metadata_are_rejected_without_modifying_the_original() -> Result<()> {
    use bof3_text::{
        discovery::{self, KnownPayload, Readability, Vocabulary, WindowIndex},
        search::{self, SearchQuery},
    };
    let bytes = archive();
    let source = Source::new("input.EMI", &bytes)?;
    let windows = WindowIndex::none();
    let payloads = KnownPayload::empty();
    let vocabulary = Vocabulary::empty();
    let filters = discovery::compose(&windows, &payloads, &vocabulary, Readability::Off);
    let index = search::build("collection", &[source], &filters)?;
    let stored = serde_json::to_vec(&index)?;
    let index = search::parse(&stored)?;
    let query = SearchQuery {
        needle: Some("AB"),
        ..Default::default()
    };
    let hits = search::search_index(&index, &[source], &filters, &query)?;
    assert_eq!(hits.total, 1);
    assert_eq!(hits.results[0]["literal_spans"][1]["offset"], 2057);
    let mut changed = bytes.clone();
    changed[4095] ^= 1;
    let stale = Source::new("input.EMI", &changed)?;
    assert_eq!(
        search::search_index(&index, &[stale], &filters, &query)
            .unwrap_err()
            .kind(),
        ErrorKind::Stale
    );
    let other = discovery::compose(&windows, &payloads, &vocabulary, Readability::On);
    assert_eq!(
        search::search_index(&index, &[source], &other, &query)
            .unwrap_err()
            .kind(),
        ErrorKind::Stale
    );
    assert_eq!(serde_json::to_vec(&index)?, stored);
    let doc = export(&select(&[source], &Selector::default())?)?;
    assert_eq!(repack(stale, &doc).unwrap_err().kind(), ErrorKind::Stale);
    let mut value: serde_json::Value = serde_json::from_slice(&doc)?;
    let apply = |value: &serde_json::Value| {
        repack(source, &serde_json::to_vec(value).unwrap()).unwrap_err()
    };
    value["banks"][0][0]["text"] = "ABCDEFG".into();
    let too_long = apply(&value);
    assert_eq!(too_long.kind(), ErrorKind::Capacity);
    let details = too_long.diagnostic();
    assert_eq!(
        (details.offset, details.needed, details.available),
        (Some(2054), Some(7), Some(6))
    );
    assert_eq!(details.rows, [1]);
    value["banks"][0][0]["text"] = "ABCD{color(0x00)}".into();
    let missing_end = apply(&value);
    assert_eq!(missing_end.kind(), ErrorKind::Capacity);
    assert_eq!(missing_end.diagnostic().needed, Some(7));
    value["banks"][0][0]["text"] = "{choice(1,2,999)}".into();
    assert_eq!(apply(&value).kind(), ErrorKind::Codec);
    value["banks"][0][0]["text"] = "C{end}".into();
    value["fingerprint"] = "0000000000000000".into();
    assert_eq!(apply(&value).kind(), ErrorKind::Stale);
    value.as_object_mut().unwrap().remove("source_sha256");
    assert_eq!(apply(&value).kind(), ErrorKind::InvalidInput);
    assert_eq!(bytes, archive());
    Ok(())
}

#[test]
fn raw_latches_need_an_explicit_extent_and_keep_the_exact_length() -> Result<()> {
    use bof3_text::interchange::{Extent, export_latch};
    let bytes = archive();
    let source = Source::new("input.EMI", &bytes)?;
    let selector = Selector {
        layout: Some(Layout::Heuristic),
        ..Default::default()
    };
    assert_eq!(
        select(&[source], &selector).unwrap_err().kind(),
        ErrorKind::Unverified
    );
    let document = export_latch(
        source,
        0,
        Extent {
            offset: 6,
            length: 4,
        },
    )?;
    let mut edit: serde_json::Value = serde_json::from_slice(&document)?;
    edit["banks"][0][0]["text"] = "ABC".into();
    assert_eq!(
        repack(source, &serde_json::to_vec(&edit)?)
            .unwrap_err()
            .kind(),
        ErrorKind::Capacity
    );
    edit["banks"][0][0]["text"] = "TEST".into();
    let rebuilt = repack(source, &serde_json::to_vec(&edit)?)?;
    let mut expected = bytes.clone();
    expected[2054..2058].copy_from_slice(b"TEST");
    assert_eq!(expected, rebuilt);
    assert!(
        export_latch(
            source,
            0,
            Extent {
                offset: usize::MAX,
                length: 1
            }
        )
        .is_err()
    );
    Ok(())
}

#[test]
fn native_request_and_typed_methods_share_the_same_documents() -> Result<()> {
    use bof3_text::interchange::{Operation, execute};
    let bytes = archive();
    let source = Source::new("input.EMI", &bytes)?;
    let request = br#"{"schema":"bof3.text-request/v1","entry":0,"layout":"dialogue"}"#;
    let doc = execute(Operation::Export, &[source], request, &[], &[])?;
    assert_eq!(doc, export(&select(&[source], &Selector::default())?)?);
    let rebuilt = execute(Operation::Repack, &[source], request, &doc, &[])?;
    assert_eq!(rebuilt, bytes);
    let result: serde_json::Value = serde_json::from_slice(&execute(
        Operation::Verify,
        &[source],
        request,
        &doc,
        &rebuilt,
    )?)?;
    assert_eq!(result["matches"], true);
    for malformed in [
        r#"{"schema":"bof3.text-request/v1","row":1,"row":2}"#,
        r#"{"schema":"bof3.text-request/v1","path":"/etc/unknown"}"#,
    ] {
        assert_eq!(
            execute(Operation::Export, &[source], malformed.as_bytes(), &[], &[])
                .unwrap_err()
                .kind(),
            ErrorKind::InvalidInput
        );
    }
    Ok(())
}

#[test]
fn choice_nul_operands_are_distinct_from_trailing_strings_and_raw_ends() -> Result<()> {
    let mut bytes = archive();
    let payload = [4, 0, 13, 0, 0x14, 1, 0, 2, b'A', 0, b'Y', 0, 0, b'B', 0];
    bytes[2048..2063].copy_from_slice(&payload);
    let source = Source::new("choice.EMI", &bytes)?;
    let selection = select(
        &[source],
        &Selector {
            row: Some(1),
            ..Default::default()
        },
    )?;
    let analysis = bof3_text::analysis::analyze(&selection)?;
    let row = &analysis.rows[0];
    assert_eq!(row.commands[0].operands, [1, 0, 2]);
    assert_eq!(row.terminator_offsets, [5, 7, 8]);
    assert_eq!(row.trailing_string_segments[0].text, "Y");
    assert_eq!(row.trailing_string_segments[0].offset, 6);
    assert_eq!(repack(source, &export(&selection)?)?, bytes);
    Ok(())
}

#[test]
fn scanner_leads_and_language_confidence_do_not_grant_verified_layouts() -> Result<()> {
    use bof3_text::discovery::{self, KnownPayload, Readability, Vocabulary, WindowIndex};
    let mut bytes = archive();
    let text = "When spring returns the people in the village will be happy to see us again.";
    let encoded = encode(text)?;
    bytes[16] = u8::try_from(encoded.len()).unwrap();
    bytes[20..24].fill(0);
    bytes[2048..2048 + encoded.len()].copy_from_slice(&encoded);
    let source = Source::new("unknown.EMI", &bytes)?;
    let (windows, payloads, vocabulary) = (
        WindowIndex::none(),
        KnownPayload::empty(),
        Vocabulary::empty(),
    );
    let filters = discovery::compose(&windows, &payloads, &vocabulary, Readability::Off);
    let scanned = discovery::scan(source, discovery::MIN_RUN, &filters)?;
    let latch = &scanned[0].latches[0];
    assert_eq!(latch.class, bof3_text::catalog::TextClass::Heuristic);
    let language = latch.language.as_ref().unwrap();
    assert_eq!(language.language, "eng");
    assert!((0.0..=1.0).contains(&language.confidence));
    assert_eq!(
        select(&[source], &Selector::default()).unwrap_err().kind(),
        ErrorKind::Unverified
    );
    Ok(())
}

fn check_literal(
    name: &str,
    entry: Option<usize>,
    original: &str,
    replacement: &str,
    rejected: &str,
) -> Result<()> {
    use bof3_text::{
        analysis,
        search::{self, SearchOptions},
    };
    let root = std::path::PathBuf::from(std::env::var_os("BOF3_TEXT_CORPUS").unwrap());
    let bytes = std::fs::read(root.join(name)).unwrap();
    let source = Source::new(name, &bytes)?;
    let layout = if entry.is_some() {
        Layout::Inline
    } else {
        Layout::ExecutableAscii
    };
    let selector = Selector {
        entry,
        layout: Some(layout),
        ..Default::default()
    };
    let selected = select(&[source], &selector)?;
    let report = analysis::analyze(&selected)?;
    let row = report
        .rows
        .iter()
        .rfind(|row| row.text == original)
        .unwrap();
    let start = row.file_offset.unwrap();
    let end = start + row.capacity;
    let exported = export(&selected)?;
    assert_eq!(repack(source, &exported)?, bytes);
    let mut body: serde_json::Value = serde_json::from_slice(&exported)?;
    let field = &mut body["strings"][row.row]["text"];
    assert_eq!(field, original);
    *field = replacement.into();
    let edited = serde_json::to_vec(&body)?;
    let rebuilt = repack(source, &edited)?;
    assert!(verify(source, &edited, &rebuilt)?.matches);
    assert_eq!(&rebuilt[..start], &bytes[..start]);
    assert_eq!(&rebuilt[end..], &bytes[end..]);
    assert_ne!(&rebuilt[start..end], &bytes[start..end]);
    let edited_source = Source::new(name, &rebuilt)?;
    let visible = replacement.strip_suffix("{nul}").unwrap_or(replacement);
    let hits = search::search(
        &[edited_source],
        &SearchOptions {
            selector,
            grep: visible.trim().into(),
            ..Default::default()
        },
    )?;
    assert!(
        hits.iter()
            .any(|hit| hit.hit.string_offset == start && hit.hit.text == replacement),
        "{name} {entry:?} expected {replacement:?} at {start:#x}, got {hits:?}"
    );
    if row.codec.as_deref() == Some("game-prefixed-literal") {
        let hit = &hits
            .iter()
            .find(|hit| hit.hit.string_offset == start)
            .unwrap()
            .hit;
        assert_eq!(row.required_length_bytes, Some(1));
        assert_eq!(usize::from(rebuilt[start]), replacement.chars().count());
        assert_eq!(hit.match_offset, start + 1);
        assert_eq!(hit.match_length, replacement.chars().count());
        assert_eq!(hit.literal_spans.len(), 1);
        assert_eq!(hit.literal_spans[0].offset, hit.match_offset);
        assert_eq!(hit.literal_spans[0].length, hit.match_length);
    }
    body["strings"][row.row]["text"] = rejected.into();
    assert!(repack(source, &serde_json::to_vec(&body)?).is_err());
    body["strings"][row.row]["text"] = format!(
        "{}{}",
        if row.codec.as_deref() == Some("shift-jis-title-format") {
            format!("{original}　")
        } else {
            "Z".repeat(row.capacity + 1)
        },
        if original.ends_with("{nul}") {
            "{nul}"
        } else {
            ""
        }
    )
    .into();
    let error = repack(source, &serde_json::to_vec(&body)?).unwrap_err();
    assert_eq!(error.kind(), ErrorKind::Capacity);
    Ok(())
}

#[test]
#[ignore = "requires BOF3_TEXT_CORPUS with US executable files"]
fn cd_diagnostics_preserve_argument_types_and_original_references() -> Result<()> {
    for (name, original, replacement, rejected) in [
        (
            "SLUS_004.22",
            "\t%08x,%04x,%04x,%s\n",
            "\t%08x:%04x,%04x,%s\n",
            "\t%08x,%04x,%04x,%d\n",
        ),
        (
            "SLUS_004.22",
            "\t(%02x:%02x:%02x) %8d %s\n",
            "\t[%02x:%02x:%02x] %8d %s\n",
            "\t(%02x:%02x:%02x) %3d %s\n",
        ),
        (
            "LOGO/LOGO.EXE",
            "DMA STATUS ERROR %x\n",
            "DMA status error %x\n",
            "DMA STATUS ERROR %s\n",
        ),
    ] {
        check_literal(name, None, original, replacement, rejected)?;
    }
    Ok(())
}

#[test]
#[ignore = "requires BOF3_TEXT_CORPUS with US field and scenario archives"]
fn scenario_names_and_counters_keep_their_exact_allocation_and_neighbors() -> Result<()> {
    for (name, entry, original, replacement, rejected) in [
        (
            "BIN/SCENARIO/SCENA10.EMI",
            0,
            "Choose parts",
            "Select parts",
            "Select",
        ),
        ("BIN/WORLD00/AREA021.EMI", 13, "%d", "%i", "%s"),
        (
            "BIN/WORLD01/AREA042.EMI",
            13,
            "%02d.%02d",
            "%02d.%02i",
            "%02d%02d",
        ),
        (
            "BIN/WORLD01/AREA075.EMI",
            13,
            "%02d.%02dM",
            "%02d.%02dY",
            "%2d.%02dM",
        ),
        (
            "BIN/WORLD02/AREA104.EMI",
            14,
            "%02d.%d%d",
            "%02d.%d%i",
            "%02d.%d%s",
        ),
        ("BIN/WORLD03/AREA135.EMI", 14, "%d", "%i", "%s"),
    ] {
        check_literal(name, Some(entry), original, replacement, rejected)?;
    }
    for (name, entry) in [
        ("BIN/WORLD00/AREA016.EMI", 13),
        ("BIN/WORLD01/AREA045.EMI", 13),
        ("BIN/WORLD01/AREA065.EMI", 13),
        ("BIN/WORLD02/AREA087.EMI", 13),
        ("BIN/WORLD02/AREA088.EMI", 13),
        ("BIN/WORLD03/AREA115.EMI", 13),
        ("BIN/WORLD03/AREA151.EMI", 13),
    ] {
        check_literal(name, Some(entry), "Manillo", "Manilla", "{end}")?;
    }
    for name in [
        "BIN/WORLD00/AREA030.EMI",
        "BIN/WORLD02/AREA089.EMI",
        "BIN/WORLD03/AREA129.EMI",
    ] {
        check_literal(name, Some(5), "*%2d", "+%2d", "%s")?;
    }
    Ok(())
}

#[test]
#[ignore = "requires BOF3_TEXT_CORPUS with the original US SHOP archive"]
fn shop_title_substitutions_fill_exactly_the_card_title_and_terminator() -> Result<()> {
    let root = std::path::PathBuf::from(std::env::var_os("BOF3_TEXT_CORPUS").unwrap());
    let name = "BIN/ETC/SHOP.EMI";
    let bytes = std::fs::read(root.join(name)).unwrap();
    let source = Source::new(name, &bytes)?;
    let selected = select(
        &[source],
        &Selector {
            entry: Some(0),
            layout: Some(Layout::Inline),
            ..Default::default()
        },
    )?;
    let report = bof3_text::analysis::analyze(&selected)?;
    let title = report
        .rows
        .iter()
        .find(|row| row.codec.as_deref() == Some("shift-jis-title-format"))
        .unwrap();
    assert_eq!((title.capacity, title.encoded_size), (65, 64));
    let original = &title.text;
    let replacement = original.replacen('３', "４", 1);
    check_literal(
        name,
        Some(0),
        original,
        &replacement,
        &original.replacen("%s", "　", 1),
    )?;
    let mut body: serde_json::Value = serde_json::from_slice(&export(&selected)?)?;
    body["strings"][title.row]["text"] = replacement.into();
    for row in report
        .rows
        .iter()
        .filter(|row| row.codec.as_deref() == Some("shift-jis-digit"))
    {
        assert_eq!((row.capacity, row.encoded_size), (3, 2));
        body["strings"][row.row]["text"] = "９".into();
    }
    let edited = serde_json::to_vec(&body)?;
    let rebuilt = repack(source, &edited)?;
    assert!(verify(source, &edited, &rebuilt)?.matches);
    let start = title.file_offset.unwrap();
    let mut formatted = rebuilt[start..start + 65].to_vec();
    let mut args = [0usize, 1, 2, 3, 4, 5, 6].into_iter();
    for pair in formatted[..64].as_chunks_mut::<2>().0 {
        if pair == b"%s" {
            let index = args.next().unwrap();
            let word = 0x800 + 0x14834 + 4 * index;
            let address = u32::from_le_bytes(rebuilt[word..word + 4].try_into().unwrap());
            let digit = 0x800 + usize::try_from(address - 0x801d0c00).unwrap();
            assert_eq!(digit, 0x800 + 0x1480c + 4 * index);
            assert_eq!(&rebuilt[digit..digit + 3], &[0x82, 0x58, 0]);
            pair.copy_from_slice(&rebuilt[digit..digit + 2]);
        }
    }
    assert_eq!(args.next(), None);
    assert!(!formatted[..64].contains(&0));
    assert_eq!(formatted[64], 0);
    assert_eq!(
        &rebuilt[start + 65..start + 68],
        &bytes[start + 65..start + 68]
    );
    Ok(())
}

#[test]
#[ignore = "requires BOF3_TEXT_CORPUS with US menu archives"]
fn status_controls_formats_and_caption_pointers_use_the_selected_copy() -> Result<()> {
    for (name, entry) in [("BIN/ETC/START.EMI", 8), ("BIN/ETC/STATUS.EMI", 0)] {
        for (original, replacement, rejected) in [
            ("Speak", "Talk", "{x}"),
            ("Move", "Motion", "bad#"),
            ("○", "△", ""),
            (".", "!", ""),
            ("Start", "Begin", "{x}"),
            ("ITEM", "Gear", "{x}"),
            ("Manual", "Player", "{x}"),
            ("CombatAbil", "Battle", "{x}"),
            ("GENE", "Gene", "{x}"),
            ("  {byte(0xA0)}b", "Buff", "{byte(0x15)}"),
            ("d↗△↗", "Stat", "{x}"),
            ("%3d/   ", "%2d/   ", "%s"),
            ("%8d", "%7d", "%9d"),
            ("--------", "------", "x"),
            ("%3d/%3d", "%2d/%2d", "%2d"),
            ("%02d %02d", "%2d %2d", "%2d %s"),
            ("  :", " : ", "|"),
        ] {
            check_literal(name, Some(entry), original, replacement, rejected)?;
        }
    }
    Ok(())
}

#[test]
#[ignore = "requires BOF3_TEXT_CORPUS with US battle archives"]
fn battle_statistics_and_shared_item_categories_stay_in_their_fields() -> Result<()> {
    for (name, i) in [
        ("BATE", 0),
        ("SHISU", 0),
        ("START", 8),
        ("STATUS", 0),
        ("SHOP", 0),
    ] {
        check_literal(
            &format!("BIN/ETC/{name}.EMI"),
            Some(i),
            "Bttn",
            "Btns",
            "{x}",
        )?;
    }
    for (name, entry, original, replacement, rejected) in [
        ("COMMU02", 8, "Ƶ", "Z", ""),
        (
            "COMMU02B",
            7,
            "{byte(0xE2)}{byte(0xFC)}{byte(0xD1)}{byte(0xD8)}{byte(0xF0)}",
            "Alice",
            "{byte(0x00)}",
        ),
        ("COMMU03", 6, "BWD  PLAY  FWD", "REV  PLAY  FWD", "×"),
        ("SHOP", 0, "MSTR", "HERO", "{x}"),
        ("SHOP", 0, "  {byte(0xA0)}b", "Help", "{byte(0x01)}"),
        ("SHOP", 0, "★", "○", "{x}"),
    ] {
        check_literal(
            &format!("BIN/ETC/{name}.EMI"),
            Some(entry),
            original,
            replacement,
            rejected,
        )?;
    }
    check_literal("BIN/ETC/SHOP.EMI", Some(0), "%3dZ", "%3iZ", "%2dZ")?;
    check_literal("BIN/ETC/SHISU.EMI", Some(0), "SHISU", "SUSHI", "{end}")?;
    for (original, replacement, invalid) in [
        ("Whelp", "Ryu", "{end}"),
        ("Beyd", "Teep", "{x}"),
        ("  %3d", " +%3d", "%s"),
        (" ---", "--", "%d"),
        ("---", "- -", "x"),
        (
            "{byte(0x12)}{byte(0x27)}{byte(0x12)}0",
            "Test",
            "{byte(0x01)}",
        ),
    ] {
        check_literal("BIN/ETC/BATE.EMI", Some(0), original, replacement, invalid)?;
    }
    for (original, replacement, invalid) in [
        ("Ƶ", "Z", "{end}"),
        ("?", "!", "{end}"),
        ("????????????", "???????READY", "short"),
    ] {
        check_literal(
            "BIN/BMAGIC/MAGIC060.EMI",
            Some(0),
            original,
            replacement,
            invalid,
        )?;
    }
    check_literal("BIN/ETC/GAME.EMI", Some(0), "%3d/%3d", "%3d-%3d", "%3d/%3s")?;
    check_literal("BIN/ETC/GAME.EMI", Some(0), "*%2d", "+%2d", "%s")?;
    check_literal("BIN/BATTLE/BATTLE.EMI", Some(3), "/", "-", "%")?;
    check_literal("BIN/BATTLE/BATTLE.EMI", Some(3), "Atk", "Attack", "{end}")?;
    check_literal("BIN/WORLD00/AREA030.EMI", Some(4), "△", "○", "")?;
    check_literal(
        "BIN/BMAGIC/MAGIC003.EMI",
        Some(3),
        "MISS{nul}",
        "FAIL{nul}",
        "FAIL",
    )?;
    for (original, replacement, invalid) in [
        ("Pwr", "Pow", "{x}"),
        ("ITEM", "GEAR", "{x}"),
        ("%3d/%3d", "%3d-%3d", "%3d/%3s"),
    ] {
        check_literal(
            "BIN/BATTLE/BATTLE.EMI",
            Some(15),
            original,
            replacement,
            invalid,
        )?;
    }
    Ok(())
}
