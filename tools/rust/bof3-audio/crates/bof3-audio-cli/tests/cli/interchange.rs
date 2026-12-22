use super::{Directory, fixture};
use bof3_audio::{catalog::SourceInput, interchange};
use serde_json::Value;
use std::{
    fs,
    path::{Path, PathBuf},
    process::Command,
};

fn check_delivery<T>(root: &Path, delivery: &interchange::Delivery<T>) {
    for file in &delivery.files {
        assert_eq!(
            fs::read(root.join(&file.name)).unwrap(),
            file.bytes,
            "{}",
            file.name
        );
    }
}

fn repack(mode: &str, input: &Path, output: &Path) -> Value {
    let run = || {
        Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
            .args(["pack", "--mode", mode, "--input"])
            .arg(input)
            .arg("--output")
            .arg(output)
            .arg("--json")
            .output()
            .unwrap()
    };
    let first = run();
    assert!(
        first.status.success(),
        "{}",
        String::from_utf8_lossy(&first.stderr)
    );
    let report: Value = serde_json::from_slice(&first.stdout).unwrap();
    let written = fs::read(output.join("pack.json")).unwrap();
    assert_eq!(report, serde_json::from_slice::<Value>(&written).unwrap());
    assert_eq!(report["output"], output.to_str().unwrap());
    let second = run();
    assert_eq!(second.status.code(), Some(2));
    assert!(String::from_utf8_lossy(&second.stderr).contains("already exists"));
    assert_eq!(fs::read(output.join("pack.json")).unwrap(), written);
    report
}

#[path = "../../../bof3-audio/src/tests/support/bank.rs"]
mod bank;

#[test]
fn cli_matches_bank_export_and_packs_original_bytes() {
    let directory = Directory::new();
    let bytes = bank::archive(false);
    let input = directory.write("a&<\"'\t\n.EMI", &bytes);
    // The supported CLI takes the same route and reports its explicit context.
    let result = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
        .args(["extract", "--mode", "audio", "--kind", "bank", "--archive"])
        .arg(&input)
        .arg("--output")
        .arg(directory.0.join("cli-export"))
        .arg("--json")
        .output()
        .unwrap();
    assert!(
        result.status.success(),
        "{}",
        String::from_utf8_lossy(&result.stderr)
    );
    let report: serde_json::Value = serde_json::from_slice(&result.stdout).unwrap();
    assert_eq!(report["reference_rate"], 44100);

    let media = SourceInput {
        name: input.to_str().unwrap(),
        bytes: &bytes,
    };
    let delivery = interchange::export_banks(
        &[media],
        &interchange::BankOptions {
            role: None,
            id: None,
            reference_rate: 44100,
        },
    )
    .unwrap();
    let export = directory.0.join("cli-export");
    check_delivery(&export, &delivery);
    let packed = directory.0.join("packed");
    let report = repack("audio", &export, &packed);
    assert_eq!(report["archives"][0]["byte_equal"], true);
    assert_eq!(
        fs::read(packed.join(report["archives"][0]["path"].as_str().unwrap())).unwrap(),
        bytes
    );
}
#[test]
fn invalid_extract_arguments_cannot_publish() {
    for args in [
        vec!["extract", "--mode", "music", "--kind", "bank"],
        vec!["extract", "--mode", "audio", "--kind", "xa_stream"],
        vec![
            "extract", "--mode", "audio", "--kind", "bank", "--type", "sfx",
        ],
        vec![
            "extract", "--mode", "audio", "--kind", "bank", "--output", "--json",
        ],
    ] {
        let result = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
            .args(args)
            .output()
            .unwrap();
        assert_eq!(result.status.code(), Some(2));
    }
}
#[test]
fn cli_rejects_unsupported_modes_and_repeated_arguments() {
    for args in [
        vec!["pack", "--mode", "unknown"],
        vec!["pack", "--mode", "audio", "--input", "x", "--input", "y"],
    ] {
        let output = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
            .args(args)
            .output()
            .unwrap();
        assert!(!output.status.success());
        let error = String::from_utf8(output.stderr).unwrap();
        assert!(
            error.contains("unsupported") || error.contains("repeated"),
            "{error}"
        );
    }
}
#[test]
fn cli_rejects_incomplete_music_packing_arguments() {
    for args in [
        vec!["pack", "--mode", "music"],
        vec!["pack", "--mode", "music", "--input", "x"],
    ] {
        let result = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
            .args(args)
            .output()
            .unwrap();
        assert!(!result.status.success());
        assert!(String::from_utf8_lossy(&result.stderr).contains("required"));
    }
}
#[test]
fn music_pack_reconstructs_an_edited_sequence() {
    let root = Directory::new();
    let source = root.write("synthetic.EMI", &fixture::synthetic_archive(false));
    let export = root.0.join("export");
    let report = music_export(&source, &export);
    let song = export.join(report["songs"][0]["path"].as_str().unwrap());
    let midi = song.parent().unwrap().join("sequence-000.mid");
    let mut bytes = fs::read(&midi).unwrap();
    let offset = bytes
        .windows(3)
        .position(|event| event == [0x90, 60, 100])
        .unwrap();
    bytes[offset + 2] = 80;
    fs::write(midi, bytes).unwrap();
    let report = repack("music", &export, &root.0.join("result"));
    assert_eq!(
        report["archives"][0]["changed_entries"],
        serde_json::json!([2])
    );
    assert_eq!(
        report["songs"][0]["sequences"][0]["changed_source_events"],
        1
    );
}
#[test]
fn cli_rejects_music_options_in_audio_mode_and_wrong_media_flags() {
    for args in [
        vec!["extract", "--mode", "audio", "--allow-approximations"],
        vec!["extract", "--mode", "music", "--reference-rate", "44100"],
        vec!["extract", "--mode", "music", "--kind", "xa_cue"],
    ] {
        let output = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
            .args(args)
            .output()
            .unwrap();
        assert!(!output.status.success());
    }
}
fn music_export(source: &Path, output: &Path) -> Value {
    let result = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
        .args(["extract", "--mode", "music", "--archive"])
        .arg(source)
        .arg("--output")
        .arg(output)
        .args(["--allow-approximations", "--json"])
        .output()
        .unwrap();
    assert!(
        result.status.success(),
        "{}",
        String::from_utf8_lossy(&result.stderr)
    );
    let report: serde_json::Value = serde_json::from_slice(&result.stdout).unwrap();

    let persisted: Value =
        serde_json::from_slice(&fs::read(output.join("extract.json")).unwrap()).unwrap();
    assert_eq!(persisted, report);
    assert_eq!(report["output"], output.to_str().unwrap());
    report
}
#[test]
#[ignore = "requires BOF3_AUDIO_CORPUS"]
fn original_song_cli_rebuilds_music_with_initialized_pitch_and_rejects_invalid_overrides() {
    let root = Directory::new();
    let corpus = PathBuf::from(std::env::var_os("BOF3_AUDIO_CORPUS").unwrap()).join("BIN/BGM");
    let invalid = root.write("invalid-context.json", b"{}");
    for name in ["BGM000.EMI", "BGM002.EMI", "BGM004.EMI"] {
        let source = corpus.join(name);
        let output = root.0.join(name);
        let report = music_export(&source, &output);
        assert!(
            !report["songs"][0]["sequences"]
                .as_array()
                .unwrap()
                .is_empty()
        );
        let packed = root.0.join(format!("{name}-packed"));
        let report = repack("music", &output, &packed);
        let archive = &report["archives"][0];
        assert_eq!(archive["byte_equal"], true);
        assert_eq!(
            fs::read(packed.join(archive["path"].as_str().unwrap())).unwrap(),
            fs::read(&source).unwrap()
        );
        let rejected = root.0.join(format!("{name}-invalid"));
        let result = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
            .args(["extract", "--mode", "music", "--archive"])
            .arg(&source)
            .arg("--pitch-context")
            .arg(&invalid)
            .args(["--allow-approximations", "--output"])
            .arg(&rejected)
            .output()
            .unwrap();
        assert_eq!(result.status.code(), Some(2));
        assert!(String::from_utf8_lossy(&result.stderr).contains("missing field"));
        assert!(!rejected.exists());
    }
}
#[path = "../../../bof3-audio/src/tests/support/xa.rs"]
mod xa;
fn sector(file: u8, channel: u8, coding: u8, value: u8) -> Vec<u8> {
    let mut data = xa::sector(file, channel, coding, value);
    data[2332..].fill(0);
    data
}
#[test]
fn cli_dispatches_xa_roots_without_an_executable_and_preserves_existing_output() {
    let directory = Directory::new();
    let input = directory.0.join("audio&'\".STR");
    let mut opaque = sector(255, 255, 0, 0xaa);
    opaque[2] = 0;
    opaque[6] = 0;
    fs::write(
        &input,
        [
            sector(1, 0, 0, 0x11),
            opaque,
            sector(1, 1, 1, 0x23),
            sector(2, 0, 0, 0x67),
            sector(1, 0, 0, 0x45),
        ]
        .concat(),
    )
    .unwrap();

    let output = directory.0.join("cli");
    let result = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
        .args([
            "extract",
            "--mode",
            "audio",
            "--kind",
            "xa_stream",
            "--xa-arithmetic",
            "combined-rounded",
            "--xa-history",
            "zero",
            "--archive",
        ])
        .arg(&input)
        .arg("--output")
        .arg(&output)
        .arg("--json")
        .output()
        .unwrap();
    assert!(
        result.status.success(),
        "{}",
        String::from_utf8_lossy(&result.stderr)
    );
    let json: serde_json::Value = serde_json::from_slice(&result.stdout).unwrap();
    assert_eq!(json["assets"], 3);

    let bytes = fs::read(&input).unwrap();
    let media = SourceInput {
        name: input.to_str().unwrap(),
        bytes: &bytes,
    };
    let delivery = interchange::export_xa(
        &[media],
        &interchange::XaOptions {
            id: None,
            kind: interchange::XaKind::Stream,
            history: interchange::InitialHistory::Zero,
            arithmetic: interchange::Arithmetic::CombinedRounded,
        },
    )
    .unwrap();
    check_delivery(&output, &delivery);
    let packed = directory.0.join("packed");
    let report = repack("audio", &output, &packed);
    assert_eq!(report["sources"][0]["byte_equal"], true);
    assert_eq!(
        fs::read(packed.join(report["sources"][0]["path"].as_str().unwrap())).unwrap(),
        bytes
    );
}

#[test]
fn cli_rejects_inapplicable_xa_extraction_options() {
    let root = Directory::new();
    let output = root.0.join("invalid");
    for extra in [
        vec![],
        vec!["--xa-arithmetic", "bogus"],
        vec![
            "--xa-arithmetic",
            "combined-rounded",
            "--reference-rate",
            "44100",
        ],
    ] {
        let result = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
            .args([
                "extract",
                "--mode",
                "audio",
                "--kind",
                "xa_stream",
                "--output",
            ])
            .arg(&output)
            .args(extra)
            .output()
            .unwrap();
        assert_eq!(result.status.code(), Some(2));
        assert!(!output.exists());
    }
}
fn source_archive() -> emi_ex_v2::image::ArchiveImage {
    use bof3_audio::catalog::{AssetData, Catalog, SourceInput};
    use emi_ex_v2::image::ArchiveImage;
    use std::{fs, path::PathBuf};
    let corpus = PathBuf::from(std::env::var_os("BOF3_AUDIO_CORPUS").unwrap());
    let archive =
        ArchiveImage::from_bytes(fs::read(corpus.join("BIN/BGM/BGM000.EMI")).unwrap()).unwrap();
    let mut header = archive.entry(0).unwrap().to_vec();
    let catalog = Catalog::from_sources(&[SourceInput {
        name: "BGM000.EMI",
        bytes: archive.bytes(),
    }])
    .unwrap();
    let AssetData::Bank { metadata: bank, .. } =
        &catalog.select("audio", Some("bank"), "0").unwrap().data
    else {
        panic!("expected bank")
    };
    // Valid edited source fixture: one stopped key, other tone contexts in the
    // declared pitch table. Archive allocation and original PCM stay intact.
    for program in &bank.programs {
        for tone in &program.tones {
            let at = 0x820 + program.tone_block * 512 + tone.index * 32;
            header[at + 4..at + 8].copy_from_slice(&[60, 0, 60, 60]);
        }
    }
    header[0x826..0x828].copy_from_slice(&[108, 108]);
    archive.replace_entries(&[(0, header.as_slice())]).unwrap()
}

#[test]
#[ignore = "requires BOF3_AUDIO_CORPUS"]
fn stopped_music_cli_preserves_xml_key_mapping_and_whole_archive_round_trip() {
    use std::{fs, process::Command};
    let root = std::env::temp_dir().join(format!("bof3-stopped-music-{}", std::process::id()));
    fs::create_dir(&root).unwrap();
    let archive = source_archive();
    let input = root.join("edited.emi");
    fs::write(&input, archive.bytes()).unwrap();
    let extracted = root.join("extracted");
    let strict = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
        .args(["extract", "--mode", "music", "--archive"])
        .arg(&input)
        .arg("--output")
        .arg(&extracted)
        .output()
        .unwrap();
    assert!(!strict.status.success());
    assert!(String::from_utf8_lossy(&strict.stderr).contains("allow-approximations"));
    assert!(!extracted.exists());
    let extract = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
        .args([
            "extract",
            "--mode",
            "music",
            "--allow-approximations",
            "--archive",
        ])
        .arg(&input)
        .arg("--output")
        .arg(&extracted)
        .arg("--json")
        .output()
        .unwrap();
    assert!(
        extract.status.success(),
        "{}",
        String::from_utf8_lossy(&extract.stderr)
    );
    let report: serde_json::Value = serde_json::from_slice(&extract.stdout).unwrap();
    assert!(
        report["songs"][0]["playback_approximations"]
            .as_array()
            .unwrap()
            .iter()
            .any(|s| s.as_str().unwrap().contains("stopped-pitch keys [108]"))
    );
    let song = extracted.join(report["songs"][0]["path"].as_str().unwrap());
    let xml = fs::read_to_string(song).unwrap();
    assert!(xml.contains("<stopped_key tone=\"0\" key=\"108\""));
    assert!(xml.contains("scope=\"key_on_only\""));
    let output = root.join("packed");
    let pack = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
        .args(["pack", "--mode", "music", "--input"])
        .arg(&extracted)
        .arg("--output")
        .arg(&output)
        .arg("--json")
        .output()
        .unwrap();
    assert!(
        pack.status.success(),
        "{}",
        String::from_utf8_lossy(&pack.stderr)
    );
    let report: serde_json::Value = serde_json::from_slice(&pack.stdout).unwrap();
    assert_eq!(report["archives"][0]["byte_equal"], true);
    assert_eq!(
        fs::read(output.join(report["archives"][0]["path"].as_str().unwrap())).unwrap(),
        archive.bytes()
    );
    fs::remove_dir_all(root).unwrap();
}

#[test]
fn missing_parent_and_prior_output_cannot_publish() {
    let root = Directory::new();
    let source = root.write("synthetic.EMI", &fixture::synthetic_archive(false));
    let export = root.0.join("export");
    music_export(&source, &export);
    let run = |output: &Path| {
        Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
            .args(["pack", "--mode", "music", "--input"])
            .arg(&export)
            .arg("--output")
            .arg(output)
            .output()
            .unwrap()
    };
    let missing = run(&root.0.join("absent/child"));
    assert_eq!(missing.status.code(), Some(2));
    assert!(String::from_utf8_lossy(&missing.stderr).contains("parent directory"));
    let output = root.0.join("existing");
    fs::create_dir(&output).unwrap();
    fs::write(output.join("sentinel"), "keep").unwrap();
    let prior = run(&output);
    assert_eq!(prior.status.code(), Some(2));
    assert!(String::from_utf8_lossy(&prior.stderr).contains("already exists"));
    assert_eq!(fs::read(output.join("sentinel")).unwrap(), b"keep");
}

#[cfg(unix)]
#[test]
fn extract_rejects_aliases_and_links_without_changing_any_payload() {
    use std::os::unix::fs::symlink;
    let directory = Directory::new();
    let bytes = bank::archive(false);
    let input = directory.write("source.EMI", &bytes);
    let previous = directory.0.join("previous");
    fs::create_dir(&previous).unwrap();
    fs::write(previous.join("sentinel"), b"previous publication").unwrap();
    let output = directory.0.join("output");
    let run = |source: &Path, destination: &Path| {
        let result = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
            .args(["extract", "--mode", "audio", "--kind", "bank", "--archive"])
            .arg(source)
            .arg("--output")
            .arg(destination)
            .arg("--json")
            .output()
            .unwrap();
        assert_eq!(result.status.code(), Some(2));
        assert_eq!(fs::read(&input).unwrap(), bytes);
        assert_eq!(
            fs::read(previous.join("sentinel")).unwrap(),
            b"previous publication"
        );
        assert!(!output.exists());
        for path in [&directory.0, &previous] {
            assert!(fs::read_dir(path).unwrap().all(|entry| {
                !entry
                    .unwrap()
                    .file_name()
                    .to_string_lossy()
                    .starts_with(".bof3-extract-")
            }));
        }
    };
    run(&input, &input);
    run(&input, &previous);
    let link = directory.0.join("link.EMI");
    symlink(&input, &link).unwrap();
    run(&link, &output);
    run(&input, &link);
    let parent = directory.0.join("alias");
    symlink(&previous, &parent).unwrap();
    run(&input, &parent.join("publication"));
    assert!(!previous.join("publication").exists());
    let hardlink = directory.0.join("hardlink.EMI");
    fs::hard_link(&input, &hardlink).unwrap();
    run(&hardlink, &output);
    run(&input, &hardlink);
    assert_eq!(fs::read(&hardlink).unwrap(), bytes);
}
