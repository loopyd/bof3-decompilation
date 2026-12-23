use bof3_audio::{
    AudioErrorKind,
    render::{
        self, Body, Decoder, EffectsHistory, EffectsOptions, EffectsSelection, Note,
        PcArchiveOptions, PcOptions, PsxOptions, Selection, XaHistory, XaOptions,
    },
};
use std::{fs, path::PathBuf};

const RATE: u64 = 44_100;
const TOC: &[u8] = br#"{"schema":"bof3.disc-toc/v1","tracks":[{"kind":"data","pregap_lba":0,"start_lba":0,"end_lba":188324},{"kind":"audio","pregap_lba":188324,"start_lba":188474,"end_lba":204224}],"lead_out_lba":204224}"#;

fn xa(track: &[u8]) -> Selection<'_> {
    Selection::Xa {
        source: "track1.bin",
        track,
        toc: TOC,
        options: XaOptions {
            cue: 0x2000,
            history: XaHistory::Cold,
            duration_frames: Some(52_567),
            release_frames: 8864,
            safety_frames: RATE * 600,
        },
    }
}

#[test]
fn raw_data_rejects_extracted_sectors_and_missing_toc() {
    let extracted = [0; 2336];
    let error = Decoder::open(xa(&extracted)).err().unwrap();
    assert!(error.to_string().contains("2352"), "{error}");
    let raw = [0; 2352];
    let mut missing = xa(&raw);
    let Selection::Xa { ref mut toc, .. } = missing else {
        unreachable!()
    };
    *toc = &[];
    let error = Decoder::open(missing).err().unwrap();
    assert!(error.to_string().contains("TOC"), "{error}");
    let error = Decoder::open(xa(&raw)).err().unwrap();
    assert!(
        error.to_string().contains("whole first DATA track"),
        "{error}"
    );
}

fn corpus(name: &str) -> Vec<u8> {
    let root = PathBuf::from(std::env::var_os("BOF3_AUDIO_CORPUS").unwrap());
    fs::read(root.join(name)).unwrap()
}

fn compare(selection: Selection<'_>, end: u64, reference_peak: (usize, u16), positions: &[u64]) {
    let rendered = render::offline(selection.clone()).unwrap();
    assert_eq!(rendered.wave.frames() as u64, end);
    let pcm = &rendered.wave.pcm;
    let peak = pcm
        .as_chunks::<2>()
        .0
        .iter()
        .enumerate()
        .map(|(i, pair)| (i, pair[0].unsigned_abs().max(pair[1].unsigned_abs())))
        .max_by_key(|&(_, magnitude)| magnitude)
        .unwrap();
    assert_eq!(peak, reference_peak);
    let mut decoder = Decoder::open(selection).unwrap();
    let mut output = vec![-2222; 8192];
    for request in [1, 7, 8, 9, 415, 1, 440, 441, 442, 173, 4093]
        .into_iter()
        .cycle()
    {
        let start = decoder.position() as usize * 2;
        output.fill(-2222);
        let block = decoder.read(request, &mut output).unwrap();
        let length = block.frames as usize * 2;
        assert_eq!(&output[..length], &pcm[start..start + length]);
        assert!(output[length..].iter().all(|&s| s == -2222));
        assert_eq!(block.end, decoder.position() == end);
        if block.end {
            break;
        }
        assert_eq!(block.frames, request);
    }
    assert_eq!(decoder.end(), Some(end));
    for &position in positions {
        decoder.seek(position).unwrap();
        assert_eq!(decoder.position(), position);
        let block = decoder.read(487, &mut output).unwrap();
        assert_eq!(block.frames, 487.min(end - position));
        let start = position as usize * 2;
        let length = block.frames as usize * 2;
        assert_eq!(&output[..length], &pcm[start..start + length]);
        assert_eq!(block.end, position + block.frames == end);
    }
    decoder.seek(end).unwrap();
    assert!(decoder.is_finished());
    decoder.restart().unwrap();
    assert_eq!(decoder.position(), 0);
    assert_eq!(
        decoder.seek(u64::MAX).unwrap_err().kind(),
        AudioErrorKind::InvalidSeek
    );
    decoder.read(440, &mut output).unwrap();
    assert_eq!(&output[..880], &pcm[..880]);
}

#[test]
#[ignore = "requires BOF3_AUDIO_CORPUS"]
fn psx_and_pc_music_cross_timing_and_release_boundaries() {
    let archive = corpus("BIN/BGM/BGM000.EMI");
    let psx = Selection::Psx {
        source: "BGM000.EMI",
        archive: &archive,
        options: PsxOptions {
            sequence: 0,
            layout: None,
            body: Body::Duration(16_361),
            release_frames: 6218,
            safety_frames: RATE * 600,
        },
    };
    compare(
        psx,
        22_579,
        (15_414, 4755),
        &[0, 440, 882, 16_360, 16_758, 22_578, 17],
    );
    let archive = corpus("BIN/BGM/BGM004.EMI");
    let pc = Selection::PcArchive {
        source: "BGM004.EMI",
        archive: &archive,
        options: PcArchiveOptions {
            sequence: 0,
            loops: None,
            allow_approximations: true,
            pitch_context: None,
            playback: PcOptions {
                duration_frames: Some(52_523),
                release_frames: 6218,
                ..Default::default()
            },
        },
    };
    compare(
        pc,
        58_741,
        (36_833, 2552),
        &[0, 7, 8, 9, 52_522, 53_000, 58_740, 11],
    );
}

#[test]
#[ignore = "requires BOF3_AUDIO_CORPUS"]
fn cold_note_and_cue_release_at_the_same_guest_boundary() {
    let archive = corpus("BIN/BATTLE/COMN_SE.EMI");
    for selection in [
        EffectsSelection::GameCue {
            auxiliary_entry: 1,
            row: 0,
        },
        EffectsSelection::SdkNote {
            note: Note {
                voice: 7,
                program: 0,
                tone: 0,
                key: 24,
                fine: 0,
                left: 100,
                right: 100,
            },
        },
    ] {
        let event = Selection::Effects {
            source: "COMN_SE.EMI",
            archive: &archive,
            options: EffectsOptions {
                header_entry: 0,
                body_entry: 2,
                layout: None,
                selection,
                history: EffectsHistory::Cold,
                duration_frames: 11_025,
                release_frames: 8820,
                safety_frames: RATE * 600,
            },
        };
        compare(
            event,
            19_845,
            (
                3143,
                match selection {
                    EffectsSelection::GameCue { .. } => 7022,
                    EffectsSelection::SdkNote { .. } => 1276,
                },
            ),
            &[0, 5, 440, 11_024, 11_025, 12_000, 19_844, 17],
        );
    }
}

#[test]
#[ignore = "requires BOF3_AUDIO_TRACK"]
fn xa_keeps_sector_and_filter_history_across_replay() {
    let track = fs::read(std::env::var_os("BOF3_AUDIO_TRACK").unwrap()).unwrap();
    compare(
        xa(&track),
        61_431,
        (59_355, 19_962),
        &[0, 587, 588, 9407, 9408, 52_566, 52_920, 61_430, 5],
    );
}

fn looping_music(archive: &[u8], safety_frames: u64) -> Selection<'_> {
    Selection::Psx {
        source: "BGM000.EMI",
        archive,
        options: PsxOptions {
            sequence: 0,
            layout: None,
            body: Body::Loops(2),
            release_frames: 0,
            safety_frames,
        },
    }
}

#[test]
#[ignore = "requires BOF3_AUDIO_CORPUS"]
fn timeout_keeps_seek_transactional_and_faulted_reads_restartable() {
    let archive = corpus("BIN/BGM/BGM000.EMI");
    let selection = looping_music(&archive, 8192);
    let mut decoder = Decoder::open(selection.clone()).unwrap();
    let mut reference = Decoder::open(selection.clone()).unwrap();
    let mut expected = [0; 4096];
    reference.read(2048, &mut expected).unwrap();
    let mut samples = [0; 4096];
    decoder.read(1024, &mut samples[..2048]).unwrap();
    assert_eq!(decoder.end(), None);
    assert_eq!(
        decoder.seek(8192).unwrap_err().kind(),
        AudioErrorKind::Timeout
    );
    assert_eq!(decoder.position(), 1024);
    decoder.read(1024, &mut samples[2048..]).unwrap();
    assert_eq!(samples, expected);

    let mut untouched = vec![17; 16_384];
    let error = decoder.read(8192, &mut untouched).unwrap_err();
    assert_eq!(error.kind(), AudioErrorKind::Timeout);
    assert!(untouched.iter().all(|&s| s == 17));
    assert_eq!(decoder.position(), 2048);
    assert!(decoder.read(1, &mut samples).is_err());
    assert!(decoder.seek(0).is_err());
    decoder.restart().unwrap();
    decoder.read(2048, &mut samples).unwrap();
    assert_eq!(samples, expected);
    assert_eq!(
        render::offline(selection).err().unwrap().kind(),
        AudioErrorKind::Timeout
    );
}

#[test]
#[ignore = "requires BOF3_AUDIO_CORPUS"]
fn unknown_end_and_failed_guest_callback_do_not_replace_a_playing_decoder() {
    use emi_ex_v2::image::ArchiveImage;
    let original = ArchiveImage::from_bytes(corpus("BIN/BGM/BGM000.EMI")).unwrap();
    let loop_archive = |intro: u8, hold: u8| {
        let events = [
            0, 0xc0, 1, intro, 0xb0, 99, 20, 0, 98, 127, 0, 0x90, 60, 100, hold, 0x90, 60, 0, 0,
            0xb0, 99, 30, 0, 0xff, 0x2f,
        ];
        let mut sep = original.entry(1).unwrap().to_vec();
        sep[15..19].copy_from_slice(&(events.len() as u32).to_be_bytes());
        sep[19..19 + events.len()].copy_from_slice(&events);
        sep[19 + events.len()..].fill(0);
        original.replace_entries(&[(1, &sep)]).unwrap()
    };
    let archive = loop_archive(0, 48);
    let selection = looping_music(archive.bytes(), 2 * RATE);
    let mut decoder = Decoder::open(selection.clone()).unwrap();
    let expected = render::offline(selection).unwrap();
    assert_eq!(
        expected.report["progress"]["boundary"]["reason"],
        "infinite_loop_limit"
    );
    let end = 58_594;
    let mut samples = [0; 1400];
    decoder.seek(25_333).unwrap();
    assert_eq!(decoder.end(), None);
    assert_eq!(
        decoder.seek(end + 1).unwrap_err().kind(),
        AudioErrorKind::InvalidSeek
    );
    assert_eq!(decoder.position(), 25_333);
    decoder.read(700, &mut samples).unwrap();
    assert_eq!(samples, expected.wave.pcm[50_666..52_066]);
    decoder.seek(end).unwrap();
    assert_eq!(decoder.end(), Some(end));
    assert!(decoder.is_finished());
    decoder.seek(end - 1).unwrap();
    assert!(decoder.read(1, &mut samples).unwrap().end);
    assert_eq!(samples[..2], expected.wave.pcm[2 * (end as usize - 1)..]);

    let broken = loop_archive(48, 0);
    let mut decoder = Decoder::open(looping_music(broken.bytes(), 2 * RATE)).unwrap();
    decoder.read(1, &mut samples).unwrap();
    let error = decoder.seek(RATE).unwrap_err();
    assert!(
        error.to_string().contains("transition safety limit"),
        "{error}"
    );
    assert_eq!(decoder.position(), 1);
    assert_eq!(decoder.read(700, &mut samples).unwrap().frames, 700);
}
