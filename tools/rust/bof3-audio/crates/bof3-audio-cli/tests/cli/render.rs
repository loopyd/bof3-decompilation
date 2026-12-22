use super::{Directory, fixture};
use bof3_audio::codecs::Wave;
use std::{fs, process::Command};

#[test]
fn invalid_controls_fail_before_media_reads_or_publication() {
    let d = Directory::new();
    for (args, reason) in [
        (vec![], "--allow-approximations"),
        (vec!["--allow-approximations", "--loops", "0"], "positive"),
        (
            vec!["--allow-approximations", "--loops", "2", "--duration", "1"],
            "mutually exclusive",
        ),
        (
            vec!["--allow-approximations", "--repeats", "2"],
            "separate input",
        ),
        (
            vec![
                "--allow-approximations",
                "--duration",
                "3",
                "--timeout",
                "1",
            ],
            "safety limit",
        ),
        (
            vec!["--allow-approximations", "--bios", "absent"],
            "uses the embedded driver",
        ),
    ] {
        let r = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
            .args([
                "render",
                "--mode",
                "music",
                "--engine",
                "pc",
                "--archive",
                "absent",
                "--sequence",
                "0",
                "--output",
            ])
            .arg(d.0.join("output"))
            .args(args)
            .output()
            .unwrap();
        assert!(!r.status.success());
        assert!(
            String::from_utf8_lossy(&r.stderr).contains(reason),
            "{}",
            String::from_utf8_lossy(&r.stderr)
        );
        assert!(!d.0.join("output").exists());
    }
}
#[test]
fn cli_publishes_verified_wave_and_preserves_existing_output() {
    let d = Directory::new();
    let archive = d.0.join("source.emi");
    fs::write(&archive, fixture::synthetic_archive(false)).unwrap();
    let output = d.0.join("rendered");
    let run = || {
        Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
            .args(["render", "--mode", "music", "--engine", "pc", "--archive"])
            .arg(&archive)
            .args([
                "--sequence",
                "1",
                "--allow-approximations",
                "--loops",
                "3",
                "--tail",
                "0.125",
                "--sample-rate",
                "16000",
                "--json",
                "--output",
            ])
            .arg(&output)
            .output()
            .unwrap()
    };
    let first = run();
    assert!(
        first.status.success(),
        "{}",
        String::from_utf8_lossy(&first.stderr)
    );
    let report: serde_json::Value = serde_json::from_slice(&first.stdout).unwrap();
    assert_eq!(report["expanded_loop_limit"], 3);
    assert_eq!(report["playback"]["started_repeats"], 1);
    let bytes = fs::read(output.join("render.wav")).unwrap();
    let wave = Wave::from_bytes(&bytes).unwrap();
    assert_eq!(wave.sample_rate, 16000);
    assert_eq!(wave.frames(), 5000);
    assert!(!run().status.success());
    assert_eq!(fs::read(output.join("render.wav")).unwrap(), bytes);
    assert_eq!(fs::read_dir(&d.0).unwrap().count(), 2);
}
#[test]
fn cli_publishes_verified_wav_and_report_and_preserves_existing_output() {
    let root = std::env::temp_dir().join(format!("bof3-pc-render-{}", std::process::id()));
    fs::create_dir(&root).unwrap();
    let midi = root.join("song.mid");
    let sf2 = root.join("bank.sf2");
    let output = root.join("rendered");
    let exported = bof3_audio::interchange::export_music(
        &[bof3_audio::catalog::SourceInput {
            name: "test.EMI",
            bytes: &fixture::synthetic_archive(false),
        }],
        &bof3_audio::interchange::MusicOptions {
            id: None,
            loops: 8,
            allow_approximations: true,
            pitch_context: None,
        },
    )
    .unwrap();
    let member = |name: &str| {
        &exported
            .files
            .iter()
            .find(|file| file.name.ends_with(name))
            .unwrap()
            .bytes
    };
    fs::write(&midi, member("sequence-001.mid")).unwrap();
    fs::write(&sf2, member("bank.sf2")).unwrap();
    let command = || {
        let mut command = Command::new(env!("CARGO_BIN_EXE_bof3-audio"));
        command
            .args(["render", "--mode", "music", "--engine", "pc", "--midi"])
            .arg(&midi)
            .arg("--soundfont")
            .arg(&sf2)
            .arg("--output")
            .arg(&output)
            .args([
                "--duration",
                "0.25",
                "--tail",
                "0.125",
                "--sample-rate",
                "16000",
                "--json",
            ]);
        command
    };
    let result = command().output().unwrap();
    assert!(
        result.status.success(),
        "{}",
        String::from_utf8_lossy(&result.stderr)
    );
    let report: serde_json::Value = serde_json::from_slice(&result.stdout).unwrap();
    assert_eq!(report["output_frames"], 6000);
    assert_eq!(report["duration_cutoff"], true);
    let wave = fs::read(output.join("render.wav")).unwrap();
    assert_eq!(Wave::from_bytes(&wave).unwrap().frames(), 6000);
    assert_eq!(
        serde_json::from_slice::<serde_json::Value>(&fs::read(output.join("render.json")).unwrap())
            .unwrap(),
        report
    );
    assert!(!command().output().unwrap().status.success());
    assert_eq!(fs::read(output.join("render.wav")).unwrap(), wave);
    fs::remove_dir_all(&output).unwrap();
    assert!(
        !command()
            .args(["--timeout", "0.1"])
            .output()
            .unwrap()
            .status
            .success()
    );
    for (flag, replacement) in [("--tail", "NaN"), ("--engine", "psx")] {
        let mut args: Vec<_> = command().get_args().map(|a| a.to_owned()).collect();
        let index = args.iter().position(|a| a == flag).unwrap();
        args[index + 1] = replacement.into();
        assert!(
            !Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
                .args(args)
                .output()
                .unwrap()
                .status
                .success()
        );
        assert!(!output.exists());
    }
    let mut bad_midi = fs::read(&midi).unwrap();
    let event = bad_midi
        .windows(3)
        .position(|bytes| bytes[0] & 0xf0 == 0x90 && bytes[1] == 61 && bytes[2] > 0)
        .unwrap();
    bad_midi[event..event + 3].copy_from_slice(&[0xb0, 99, 20]);
    fs::write(&midi, bad_midi).unwrap();
    assert!(!command().output().unwrap().status.success());
    assert_eq!(fs::read_dir(&root).unwrap().count(), 2); // No published or staging output.
    fs::remove_dir_all(root).unwrap();
}
#[test]
fn cli_rejects_incomplete_or_mixed_engine_requests_without_publication() {
    let output = std::env::temp_dir().join(format!("bof3-psx-invalid-{}", std::process::id()));
    assert!(!output.exists());
    for (extra, diagnostic) in [
        (vec!["--sequence", "0", "--loops", "0"], "must be positive"),
        (
            vec!["--sequence", "0", "--loops", "1", "--duration", "1"],
            "mutually exclusive",
        ),
        (vec!["--duration", "1"], "requires --sequence"),
        (
            vec![
                "--sequence",
                "0",
                "--duration",
                "1",
                "--sample-rate",
                "48000",
            ],
            "44100 Hz",
        ),
        (
            vec!["--sequence", "0", "--duration", "1", "--repeats", "2"],
            "PC options",
        ),
        (
            vec!["--sequence", "0", "--duration", "1", "--timeout", "0.5"],
            "safety limit",
        ),
        (vec!["--sequence", "4", "--duration", "1"], "sequence must"),
    ] {
        let result = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
            .args(["render", "--mode", "music", "--engine", "psx", "--output"])
            .arg(&output)
            .args(extra)
            .output()
            .unwrap();
        assert_eq!(result.status.code(), Some(2));
        assert!(
            String::from_utf8_lossy(&result.stderr).contains(diagnostic),
            "{}",
            String::from_utf8_lossy(&result.stderr)
        );
        assert!(!output.exists());
    }
}
#[test]
#[ignore = "requires BOF3_AUDIO_CORPUS"]
fn owned_driver_cli_publishes_exact_duration_tail_and_qualified_evidence() {
    let root = std::env::temp_dir().join(format!("bof3-psx-render-{}", std::process::id()));
    fs::create_dir(&root).unwrap();
    let output = root.join("rendered");
    let archive = std::path::PathBuf::from(std::env::var_os("BOF3_AUDIO_CORPUS").unwrap())
        .join("BIN/BGM/BGM000.EMI");
    let command = || {
        let mut c = Command::new(env!("CARGO_BIN_EXE_bof3-audio"));
        c.args(["render", "--mode", "music", "--engine", "psx", "--archive"])
            .arg(&archive)
            .args([
                "--sequence",
                "0",
                "--duration",
                "2",
                "--tail",
                "2",
                "--json",
                "--output",
            ])
            .arg(&output);
        c
    };
    let result = command().output().unwrap();
    assert!(
        result.status.success(),
        "{}",
        String::from_utf8_lossy(&result.stderr)
    );
    let report: serde_json::Value = serde_json::from_slice(&result.stdout).unwrap();
    assert_eq!(report["schema"], "bof3.psx-render/v5");
    assert_eq!(
        report["identity"]["archive_sha256"],
        "e1caf8633ce6be70524bd288b5af1c4b6042e4ca5cb3b02600affd68b8013a91"
    );
    assert_eq!(report["identity"]["layout"], 0);
    assert!(report["identity"]["requested_layout"].is_null());
    assert_eq!(report["identity"]["sequence_entry"], 1);
    assert_eq!(report["identity"]["sequence_index"], 0);
    assert_eq!(report["body_frames"], 88200);
    assert_eq!(report["release_frames"], 88200);
    assert_eq!(report["output_frames"], 176400);
    assert_eq!(report["independent_pcm_validated"], false);
    let original = fs::read(output.join("render.wav")).unwrap();
    let wave = Wave::from_bytes(&original).unwrap();
    assert_eq!(wave.frames(), 176400);
    assert_eq!(wave.sample_rate, 44100);
    assert_eq!(wave.channels, 2);
    assert!(wave.pcm[..88200 * 2].iter().any(|&s| s != 0));
    let energy = |samples: &[i16]| {
        samples
            .iter()
            .map(|&s| i64::from(s).pow(2) as u64)
            .sum::<u64>()
    };
    assert!(energy(&wave.pcm[88200 * 2..92610 * 2]) > energy(&wave.pcm[171990 * 2..]));
    let persisted: serde_json::Value =
        serde_json::from_slice(&fs::read(output.join("render.json")).unwrap()).unwrap();
    assert_eq!(report, persisted);
    assert!(!command().output().unwrap().status.success());
    assert_eq!(fs::read(output.join("render.wav")).unwrap(), original);
    fs::remove_dir_all(root).unwrap();
}
#[test]
#[ignore = "requires BOF3_AUDIO_CORPUS"]
fn default_loop_limit_times_out_without_publishing_a_truncated_song() {
    let output = std::env::temp_dir().join(format!("bof3-loop-timeout-{}", std::process::id()));
    assert!(!output.exists());
    let corpus = std::path::PathBuf::from(std::env::var_os("BOF3_AUDIO_CORPUS").unwrap());
    let result = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
        .args(["render", "--mode", "music", "--engine", "psx", "--archive"])
        .arg(corpus.join("BIN/BGM/BGM000.EMI"))
        .args([
            "--sequence",
            "0",
            "--timeout",
            "0.2",
            "--tail",
            "0.05",
            "--output",
        ])
        .arg(&output)
        .output()
        .unwrap();
    assert_eq!(result.status.code(), Some(2));
    let error = String::from_utf8_lossy(&result.stderr);
    assert!(
        error.contains("audio safety limit reached before requested loop/end boundary"),
        "{error}"
    );
    assert!(!output.exists());
}
#[test]
#[ignore = "requires BOF3_AUDIO_CORPUS"]
fn default_psx_loop_limit_matches_explicit_library_render() {
    use bof3_audio::render::{self, Body, PsxOptions, Selection};
    use emi_ex_v2::image::ArchiveImage;
    let corpus = std::path::PathBuf::from(std::env::var_os("BOF3_AUDIO_CORPUS").unwrap());
    let archive =
        ArchiveImage::from_bytes(fs::read(corpus.join("BIN/BGM/BGM000.EMI")).unwrap()).unwrap();
    let sequence = |count: u8, delta: u8| {
        // Explicit status at the note and end events; loop target has B0 running status.
        let events = [
            0, 0xc0, 1, 0, 0xb0, 99, 20, 0, 98, count, 0, 0x90, 60, 100, delta, 0x90, 60, 0, 0,
            0xb0, 99, 30, 0, 0xff, 0x2f,
        ];
        let mut sep = archive.entry(1).unwrap()[..19].to_vec();
        sep[15..19].copy_from_slice(&(events.len() as u32).to_be_bytes());
        sep.extend(events);
        sep.resize(archive.entry(1).unwrap().len(), 0);
        archive.replace_entries(&[(1, sep.as_slice())]).unwrap()
    };

    let infinite = sequence(127, 48);
    let two = render::offline(Selection::Psx {
        source: "anonymous.emi",
        archive: infinite.bytes(),
        options: PsxOptions {
            sequence: 0,
            layout: None,
            body: Body::Loops(2),
            release_frames: 4410,
            safety_frames: 44100 * 10,
        },
    })
    .unwrap();
    let root = std::env::temp_dir().join(format!("bof3-loop-default-{}", std::process::id()));
    fs::create_dir(&root).unwrap();
    let input = root.join("anonymous.emi");
    fs::write(&input, infinite.bytes()).unwrap();
    let output = root.join("render");
    let result = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
        .args(["render", "--mode", "music", "--engine", "psx", "--archive"])
        .arg(&input)
        .args(["--sequence", "0", "--tail", "0.1", "--json", "--output"])
        .arg(&output)
        .output()
        .unwrap();
    assert!(
        result.status.success(),
        "{}",
        String::from_utf8_lossy(&result.stderr)
    );
    let report: serde_json::Value = serde_json::from_slice(&result.stdout).unwrap();
    assert_eq!(
        report["requested_body"],
        serde_json::json!({"kind":"loops", "value":2})
    );
    assert_eq!(report["progress"]["infinite_traversals"], 2);
    assert_eq!(
        Wave::from_bytes(&fs::read(output.join("render.wav")).unwrap()).unwrap(),
        two.wave
    );

    fs::remove_dir_all(root).unwrap();
}
