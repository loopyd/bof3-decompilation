use super::Directory;
use std::{
    fs,
    path::{Path, PathBuf},
    process::Command,
};

#[path = "../../../bof3-audio/src/tests/support/catalog.rs"]
mod fixtures;
use fixtures::archive;

fn cli(root: &Path, args: &[&str]) -> std::process::Output {
    Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
        .args(args)
        .arg("--disc-root")
        .arg(root)
        .output()
        .unwrap()
}

#[test]
fn cli_disc_root_archive_list_json_human_and_query_have_consistent_identities() {
    let fixture = Directory::new();
    let a = fixture.write("a%.EMI", &archive());
    let b = fixture.write("b#.EMI", &archive());
    let result = cli(
        &fixture.0,
        &["index", "--mode", "music", "--kind", "sequence", "--json"],
    );
    assert!(result.status.success(), "{:?}", result.stderr);
    let json: serde_json::Value = serde_json::from_slice(&result.stdout).unwrap();
    assert_eq!(json["schema"], "bof3.audio-catalog/v1");
    assert_eq!(json["assets"].as_array().unwrap().len(), 8);
    let mapping = &json["runtime_mapping"];
    assert_eq!(mapping["profile"]["id"], "bof3-us-slus-00422");
    let mapped = cli(&fixture.0, &["map", "--mode", "music", "--json"]);
    assert!(mapped.status.success());
    assert_eq!(
        &serde_json::from_slice::<serde_json::Value>(&mapped.stdout).unwrap(),
        mapping
    );
    let vocals = cli(
        &fixture.0,
        &["index", "--mode", "audio", "--type", "vocals", "--json"],
    );
    assert!(vocals.status.success());
    let filtered: serde_json::Value = serde_json::from_slice(&vocals.stdout).unwrap();
    assert_eq!(filtered["assets"], serde_json::json!([]));
    let id = json["assets"][0]["id"].as_str().unwrap();
    assert!(id.contains("%25"));
    let query = cli(
        &fixture.0,
        &["query", "--mode", "music", "--id", id, "--json"],
    );
    assert!(query.status.success());
    let selected: serde_json::Value = serde_json::from_slice(&query.stdout).unwrap();
    assert_eq!(selected["asset"], json["assets"][0]);
    let human = cli(
        &fixture.0,
        &["index", "--mode", "music", "--kind", "sequence"],
    );
    assert!(human.status.success());
    assert!(String::from_utf8(human.stdout).unwrap().contains(id));
    let list = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
        .args(["index", "--mode", "audio", "--kind", "bank", "--archive"])
        .arg(a)
        .arg("--archive")
        .arg(b)
        .arg("--json")
        .output()
        .unwrap();
    assert!(list.status.success());
    let listed: serde_json::Value = serde_json::from_slice(&list.stdout).unwrap();
    assert_eq!(listed["assets"].as_array().unwrap().len(), 2);
    for args in [
        vec!["query", "--mode", "music", "--id", "12"],
        vec!["index", "--mode", "music", "--kind", "xa_stream"],
        vec!["query", "--mode", "audio"],
        vec!["index", "--mode", "music", "--json", "--json"],
    ] {
        let result = cli(&fixture.0, &args);
        assert_eq!(result.status.code(), Some(2), "{args:?}");
        assert!(result.stdout.is_empty());
    }
}
#[test]
fn map_requires_media_and_rejects_inventory_only_options() {
    for args in [
        vec!["map", "--mode", "music", "--archive", "missing.EMI"],
        vec!["map", "--mode", "music", "--kind", "bank"],
    ] {
        let output = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
            .args(args)
            .output()
            .unwrap();
        assert_eq!(output.status.code(), Some(2));
        assert!(output.stdout.is_empty());
    }
}
#[test]
fn cue_cli_requires_a_single_selector_music_mode_and_media() {
    for options in [
        vec!["--mode", "music", "--cue", "0"],
        vec!["--mode", "audio", "--cue", "0"],
        vec!["--mode", "music", "--id", "0", "--cue", "0"],
        vec!["--mode", "music", "--cue", "0", "--kind", "bank"],
    ] {
        let output = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
            .arg("query")
            .args(options)
            .output()
            .unwrap();
        assert_eq!(output.status.code(), Some(2));
        assert!(output.stdout.is_empty());
    }
}
#[test]
#[ignore = "requires BOF3_AUDIO_CORPUS"]
fn implicit_mapping_recognizes_renamed_music_and_rejects_ambiguous_and_edited_media() {
    let dir = Directory::new();
    let source =
        PathBuf::from(std::env::var_os("BOF3_AUDIO_CORPUS").unwrap()).join("BIN/BGM/BGM000.EMI");
    let mut bytes = fs::read(source).unwrap();
    let renamed = dir.write("renamed.EMI", &bytes);
    let output = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
        .args(["query", "--mode", "music", "--cue", "0", "--archive"])
        .arg(&renamed)
        .arg("--json")
        .output()
        .unwrap();
    assert!(output.status.success(), "{:?}", output.stderr);
    let json: serde_json::Value = serde_json::from_slice(&output.stdout).unwrap();
    assert_eq!(json["asset"]["game_song_ids"], serde_json::json!([0]));

    let duplicate = dir.write("duplicate.EMI", &bytes);
    let query = |path: &Path| {
        Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
            .args(["query", "--mode", "music", "--cue", "0", "--disc-root"])
            .arg(path)
            .arg("--json")
            .output()
            .unwrap()
    };
    let ambiguous = query(&dir.0);
    assert_eq!(ambiguous.status.code(), Some(2));
    assert!(String::from_utf8_lossy(&ambiguous.stderr).contains("ambiguous"));
    fs::remove_file(duplicate).unwrap();
    bytes.push(0);
    fs::write(renamed, bytes).unwrap();
    let edited = query(&dir.0);
    assert_eq!(edited.status.code(), Some(2));
    assert!(String::from_utf8_lossy(&edited.stderr).contains("content-based identity"));
}
#[test]
fn xa_cue_cli_requires_audio_mode_and_media() {
    for args in [
        vec!["index", "--mode", "audio", "--kind", "xa_cue"],
        vec!["index", "--mode", "music", "--kind", "xa_cue"],
    ] {
        let output = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
            .args(args)
            .output()
            .unwrap();
        assert_eq!(output.status.code(), Some(2));
        assert!(output.stdout.is_empty());
    }
}
#[test]
#[ignore = "requires BOF3_AUDIO_TRACK"]
fn original_xa_voice_query_resolves_channel_from_embedded_cue_table() {
    let root = Directory::new();
    let path = PathBuf::from(std::env::var_os("BOF3_AUDIO_TRACK").unwrap());
    let track = fs::read(path).unwrap();
    let voice = root.0.join("voice.STR");
    let recovery = bof3_audio::development::recover_xa(track).unwrap();
    let stream = recovery
        .files
        .iter()
        .find(|m| m.name == "BIN/SCE_XA/VOICE.STR")
        .unwrap();
    fs::write(&voice, &stream.bytes).unwrap();
    let output = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
        .args([
            "query",
            "--mode",
            "audio",
            "--kind",
            "xa_cue",
            "--id",
            "0x2004",
            "--archive",
        ])
        .arg(&voice)
        .arg("--json")
        .output()
        .unwrap();
    assert!(
        output.status.success(),
        "{}",
        String::from_utf8_lossy(&output.stderr)
    );
    let json: serde_json::Value = serde_json::from_slice(&output.stdout).unwrap();
    assert_eq!(json["asset"]["metadata"]["packed_id"], 0x2004);
    assert_eq!(json["asset"]["metadata"]["channel"], 4);
}
#[test]
#[ignore = "requires BOF3_AUDIO_CORPUS"]
fn verification_reports_truncation_even_when_all_compared_bytes_are_equal() {
    let corpus = PathBuf::from(std::env::var_os("BOF3_AUDIO_CORPUS").unwrap());
    let source = fs::read(corpus.join("BIN/SCE_XA/VOICE.STR")).unwrap();
    let fixture = Directory::new();
    let prior = fixture.write("VOICE.STR", &source[..3101 * 2336]);
    let output = std::process::Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
        .args(["verify", "--mode", "audio", "--archive"])
        .arg(&prior)
        .arg("--against")
        .arg(&prior)
        .arg("--json")
        .output()
        .unwrap();
    assert_eq!(output.status.code(), Some(1));
    let report: serde_json::Value = serde_json::from_slice(&output.stdout).unwrap();
    assert_eq!(report["schema"], "bof3.audio-verification/v3");
    assert_eq!(report["checks"]["whole_file"]["status"], "pass");
    assert_eq!(report["checks"]["completeness"]["status"], "fail");
    assert_eq!(report["checks"]["rendering"]["status"], "missing_evidence");
    assert_eq!(report["byte_equality"]["equal"], true);
    assert_eq!(
        report["media_completeness"]["status"],
        "known_truncated_disc_extent"
    );
    assert_eq!(report["media_completeness"]["actual_sectors"], 3101);
    assert_eq!(report["media_completeness"]["missing_audio_sectors"], 0);
}
