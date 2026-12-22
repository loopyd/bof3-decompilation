use crate::digest::sha256_hex;
use crate::document::manifest;
use crate::interchange::midi::Message;
use crate::interchange::midi::Midi;
use crate::render::pc as pc_render;
use crate::tests::music::fixture as music_fixture;
use music_fixture::synthetic_archive;
use std::{
    fs,
    io::Cursor,
    path::{Path, PathBuf},
    sync::atomic::{AtomicU64, Ordering},
};
struct Directory(PathBuf);
impl Directory {
    fn new() -> Self {
        static NEXT: AtomicU64 = AtomicU64::new(0);
        let p = std::env::temp_dir().join(format!(
            "bof3-music-extract-{}-{}",
            std::process::id(),
            NEXT.fetch_add(1, Ordering::Relaxed)
        ));
        fs::create_dir(&p).unwrap();
        Self(p)
    }
}
impl Drop for Directory {
    fn drop(&mut self) {
        fs::remove_dir_all(&self.0).unwrap();
    }
}
fn options(
    root: &Path,
    archive: PathBuf,
) -> crate::tests::files::Export<crate::interchange::MusicOptions<'static>> {
    crate::tests::files::Export {
        disc_root: None,
        archives: vec![archive],
        output: root.join("export"),
        options: crate::interchange::MusicOptions {
            pitch_context: None,

            id: None,
            loops: 2,
            allow_approximations: true,
        },
    }
}

#[test]
fn approximation_consent_and_loop_limits_fail_before_reading_or_publishing() {
    let d = Directory::new();
    let mut opts = options(&d.0, d.0.join("absent.EMI"));
    opts.options.allow_approximations = false;
    assert!(
        crate::interchange::export_music(&[], &opts.options)
            .unwrap_err()
            .to_string()
            .contains("--allow-approximations")
    );
    assert!(!opts.output.exists());
    opts.options.allow_approximations = true;
    opts.options.loops = 0;
    assert!(
        crate::interchange::export_music(&[], &opts.options)
            .unwrap_err()
            .to_string()
            .contains("positive")
    );
    assert!(!opts.output.exists());
}

fn check_export(root: &Path, expected: &[u8]) -> usize {
    let index = crate::tests::files::read(&root.join("music.xml")).unwrap();
    let song_link = index.child("song").unwrap();
    let path = crate::tests::files::relative_file(root, root, song_link.attribute("path").unwrap())
        .unwrap();
    let node = crate::tests::files::read(&path).unwrap();
    let base = path.parent().unwrap();
    assert_eq!(
        manifest::preservation(
            node.child("preservation").unwrap(),
            Some("entire_source_archive")
        )
        .unwrap(),
        expected
    );
    let bank = node.child("bank").unwrap();
    assert_eq!(
        bank.attribute("id").unwrap(),
        song_link.attribute("bank").unwrap()
    );
    let sf2 = bank.child("soundfont").unwrap();
    let font_bytes = fs::read(
        crate::tests::files::relative_file(root, base, sf2.attribute("path").unwrap()).unwrap(),
    )
    .unwrap();
    assert_eq!(sha256_hex(&font_bytes), sf2.attribute("sha256").unwrap());
    rustysynth::SoundFont::new(&mut Cursor::new(&font_bytes)).unwrap();
    let binding: serde_json::Value =
        serde_json::from_str(&bank.child("binding").unwrap().text).unwrap();
    assert_eq!(
        binding["identity"]["game_bank_id"].as_u64().unwrap(),
        bank.number::<u64>("game_bank_id").unwrap()
    );
    let sequences = &node.child("sequences").unwrap().children;
    for sequence in sequences {
        let bytes = fs::read(
            crate::tests::files::relative_file(root, base, sequence.attribute("path").unwrap())
                .unwrap(),
        )
        .unwrap();
        assert_eq!(sha256_hex(&bytes), sequence.attribute("sha256").unwrap());
        let midi = Midi::from_bytes(&bytes).unwrap();
        assert_eq!((midi.format, midi.tracks.len()), (1, 2));
        rustysynth::MidiFile::new(&mut Cursor::new(&bytes)).unwrap();
        let report: serde_json::Value =
            serde_json::from_str(&sequence.child("translation").unwrap().text).unwrap();
        let timeline: serde_json::Value =
            serde_json::from_str(&sequence.child("timeline").unwrap().text).unwrap();
        for mapping in report["mappings"].as_array().unwrap() {
            let step = &timeline["steps"][mapping["step"].as_u64().unwrap() as usize];
            let event = &midi.tracks[mapping["track"].as_u64().unwrap() as usize].events
                [mapping["event"].as_u64().unwrap() as usize];
            assert_eq!(event.tick, step["tick"].as_u64().unwrap());
            assert_eq!(mapping["source_cursor"], step["source_cursor"]);
        }
        let rendered = pc_render::render(
            &bytes,
            &font_bytes,
            &pc_render::Options {
                sample_rate: 44100,
                repeats: 1,
                duration_frames: Some(pc_render::schedule(&midi, 44100).unwrap().frames.min(4410)),
                release_frames: 4410,
                safety_frames: 44100,
            },
        )
        .unwrap();
        assert!(rendered.report.output_frames > 4410);
        assert_eq!(
            rendered.wave.pcm.len(),
            rendered.report.output_frames as usize * 2
        );
    }
    sequences.len()
}

#[test]
fn separate_sequences_and_preserved_archive_survive_music_extraction() {
    let d = Directory::new();
    let source = d.0.join("song & 'é'.EMI");
    let original = synthetic_archive(false);
    fs::write(&source, &original).unwrap();
    let opts = options(&d.0, source);
    let report = crate::tests::files::export_music(&opts).unwrap();
    assert_eq!(report.songs.len(), 1);
    assert_eq!(report.songs[0].sequences.len(), 2);
    assert_eq!(check_export(&opts.output, &original), 2);
    assert_eq!(
        report.songs[0]
            .sequences
            .iter()
            .map(|s| s.sequence_id)
            .collect::<Vec<_>>(),
        [17, 91]
    );
    assert_eq!(report.songs[0].sequences[1].translation.final_tick, 24);
    assert_eq!(
        report.songs[0].sequences[0]
            .translation
            .ignored_bend_low_bytes,
        1
    );
    let folder = opts
        .output
        .join(&report.songs[0].path)
        .parent()
        .unwrap()
        .to_owned();
    let first = Midi::from_bytes(&fs::read(folder.join("sequence-000.mid")).unwrap()).unwrap();
    let font =
        rustysynth::SoundFont::new(&mut Cursor::new(fs::read(folder.join("bank.sf2")).unwrap()))
            .unwrap();
    assert_eq!(font.get_instruments().len(), 4); // Three tones plus explicit empty programs.
    let second = Midi::from_bytes(&fs::read(folder.join("sequence-001.mid")).unwrap()).unwrap();
    assert!(
        first.tracks[1]
            .events
            .iter()
            .filter_map(|e| match e.message {
                Message::Channel { status, .. } if status & 0xf0 == 0x90 => Some(status),
                _ => None,
            })
            .all(|s| s & 15 == 0)
    );
    assert!(
        second.tracks[1]
            .events
            .iter()
            .filter_map(|e| match e.message {
                Message::Channel { status, .. } if status & 0xf0 == 0x90 => Some(status),
                _ => None,
            })
            .all(|s| s & 15 == 9)
    );
    assert!(
        crate::tests::files::export_music(&opts)
            .unwrap_err()
            .to_string()
            .contains("already exists")
    );
    let bad = d.0.join("bad.EMI");
    fs::write(&bad, synthetic_archive(true)).unwrap();
    let mut opts = options(&d.0, bad);
    opts.output = d.0.join("failed");
    assert!(
        crate::tests::files::export_music(&opts)
            .unwrap_err()
            .to_string()
            .contains("controller")
    );
    assert!(!opts.output.exists());
}

#[test]
#[ignore = "requires BOF3_AUDIO_CORPUS; original supported song and rejected pitch contexts"]
fn original_song_library_exports_playable_interchange_and_rejects_unverified_ranges() {
    let d = Directory::new();
    let corpus = PathBuf::from(std::env::var_os("BOF3_AUDIO_CORPUS").unwrap());
    let source = corpus.join("BIN/BGM/BGM004.EMI");
    let opts = options(&d.0, source.clone());
    let report = serde_json::to_value(crate::tests::files::export_music(&opts).unwrap()).unwrap();
    let count = check_export(&opts.output, &fs::read(source).unwrap());
    assert_eq!(
        count,
        report["songs"][0]["sequences"].as_array().unwrap().len()
    );
    for name in ["BGM000.EMI", "BGM002.EMI"] {
        let mut opts = options(&d.0, corpus.join("BIN/BGM").join(name));
        opts.output = d.0.join(name);
        let error = crate::tests::files::export_music(&opts)
            .unwrap_err()
            .to_string();
        assert!(error.contains("outside verified pitch table"), "{error}");
        assert!(error.contains("lookup 0x8018"), "{error}");
        assert!(error.contains("isolated_owned_driver"), "{error}");
        if name == "BGM000.EMI" {
            assert!(error.contains("0x8018440C"), "{error}");
            assert!(error.contains("AdjacentData"), "{error}");
        }
        assert!(!opts.output.exists());
    }
}
