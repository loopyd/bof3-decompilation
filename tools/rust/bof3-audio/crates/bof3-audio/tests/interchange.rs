use bof3_audio::{
    AudioErrorKind,
    catalog::{Catalog, Kind, Mode, Selector, SourceInput},
    codecs::{Wave, adpcm, xa},
    interchange::{
        Arithmetic, BankOptions, InitialHistory, Member, MusicOptions, PackReport, RepackOptions,
        XaKind, XaOptions, export_banks, export_music, export_xa, repack,
    },
    verification::{Status, verify},
};
use std::{fs, path::PathBuf};

fn buffers(files: &[Member]) -> Vec<SourceInput<'_>> {
    files.iter().map(Member::input).collect()
}

fn sector(channel: u8) -> Vec<u8> {
    let mut sector = vec![0; xa::XA_SECTOR_BYTES];
    sector[..8].copy_from_slice(&[1, channel, 0x64, 0, 1, channel, 0x64, 0]);
    for group in sector[8..2312].as_chunks_mut::<128>().0 {
        group[..16].fill(12);
        group[16..].fill(0x13);
    }
    sector
}

#[test]
fn codec_history_and_logical_sectors_are_checked_before_advancing() {
    let pcm = [500; adpcm::BLOCK_FRAMES * 2];
    let encoded = adpcm::encode(&pcm, &adpcm::Options::default()).unwrap();
    let decoded = adpcm::decode_sample(&encoded.bytes).unwrap();
    assert_eq!(decoded.pcm.len(), pcm.len());
    let mut history = adpcm::History::default();
    let blocks = encoded.bytes.as_chunks::<{ adpcm::BLOCK_BYTES }>().0;
    for (block, expected) in blocks
        .iter()
        .zip(decoded.pcm.as_chunks::<{ adpcm::BLOCK_FRAMES }>().0)
    {
        assert_eq!(history.decode_block(block).unwrap(), *expected);
    }
    assert_eq!(decoded.final_history, history);
    assert!(adpcm::decode_sample(&encoded.bytes[1..]).is_err());
    assert_eq!(
        adpcm::encode(
            &pcm,
            &adpcm::Options {
                capacity_bytes: Some(16),
                ..Default::default()
            }
        )
        .unwrap_err()
        .kind(),
        AudioErrorKind::Capacity
    );
    let wave = Wave::new(1, 44_100, decoded.pcm).unwrap();
    let bytes = wave.to_bytes().unwrap();
    assert_eq!(Wave::from_bytes(&bytes).unwrap().to_bytes().unwrap(), bytes);
    assert!(Wave::from_bytes(&bytes[1..]).is_err());

    let stream = xa::Stream {
        file: 1,
        channel: 5,
        coding: 0,
    };
    for policy in [Arithmetic::CombinedRounded, Arithmetic::SplitFloor] {
        let mut decoder = xa::Decoder::new(stream, policy, xa::Histories::default()).unwrap();
        let template = sector(5);
        let pcm = decoder.decode_sector(&template).unwrap();
        let after = decoder.histories();
        assert_ne!(after, xa::Histories::default());
        assert!(decoder.decode_sector(&sector(3)).is_err());
        assert_eq!(decoder.histories(), after);
        let mut encoder = xa::Encoder::new(stream, policy, xa::Histories::default()).unwrap();
        assert_eq!(
            encoder.encode_sector(&template, &pcm).unwrap().bytes,
            template
        );
        assert_eq!(encoder.histories(), after);
    }
}

#[test]
fn xa_inputs_and_members_are_confined_and_transactional() {
    let bytes = [sector(1), sector(2)].concat();
    let input = SourceInput {
        name: "logical.STR",
        bytes: &bytes,
    };
    let options = XaOptions {
        id: Some("1".into()),
        kind: XaKind::Stream,
        arithmetic: Arithmetic::SplitFloor,
        history: InitialHistory::Continuous,
    };
    let mut exported = export_xa(&[input], &options).unwrap();
    let rebuilt = repack(&buffers(&exported.files), &RepackOptions::default()).unwrap();
    assert_eq!(
        rebuilt
            .files
            .iter()
            .find(|f| f.name.ends_with(".STR"))
            .unwrap()
            .bytes,
        bytes
    );
    let mut inputs = buffers(&exported.files);
    inputs.push(inputs[0]);
    assert_eq!(
        repack(&inputs, &RepackOptions::default())
            .unwrap_err()
            .kind(),
        AudioErrorKind::Conflict
    );
    inputs.pop();
    inputs.pop();
    assert_eq!(
        repack(&inputs, &RepackOptions::default())
            .unwrap_err()
            .kind(),
        AudioErrorKind::NotFound
    );
    let wav = exported
        .files
        .iter_mut()
        .find(|m| m.name.ends_with(".wav"))
        .unwrap();
    let mut wave = Wave::from_bytes(&wav.bytes).unwrap();
    wave.pcm.fill(400);
    wav.bytes = wave.to_bytes().unwrap();
    let rebuilt = repack(&buffers(&exported.files), &RepackOptions::default()).unwrap();
    let data = &rebuilt
        .files
        .iter()
        .find(|f| f.name.ends_with(".STR"))
        .unwrap()
        .bytes;
    assert_ne!(&data[..2336], &bytes[..2336]);
    assert_eq!(&data[2336..], &bytes[2336..]);
    assert_eq!(&data[..8], &bytes[..8]);
    let verification = verify(
        SourceInput {
            name: "after.STR",
            bytes: data,
        },
        Some(&bytes),
    )
    .unwrap();
    assert_eq!(verification.checks.whole_file.status, Status::Fail);
    assert_eq!(
        verification.byte_equality.unwrap().first_difference,
        bytes.iter().zip(data).position(|(a, b)| a != b)
    );
    assert_eq!(
        verification.checks.rendering.status,
        Status::MissingEvidence
    );
}

fn original(name: &str) -> Vec<u8> {
    let root = PathBuf::from(std::env::var_os("BOF3_AUDIO_CORPUS").expect("set BOF3_AUDIO_CORPUS"));
    fs::read(root.join(name)).unwrap()
}

#[test]
#[ignore = "requires BOF3_AUDIO_CORPUS"]
fn whole_files_and_independent_sequence_round_trip_in_memory() {
    let bank = original("BIN/BGM/BGM000.EMI");
    let music = original("BIN/BGM/BGM004.EMI");
    let xa = original("BIN/SCE_XA/VOICE.STR");
    let a = SourceInput {
        name: "first.EMI",
        bytes: &bank,
    };
    let b = SourceInput {
        name: "second.EMI",
        bytes: &music,
    };
    let c = SourceInput {
        name: "third.STR",
        bytes: &xa,
    };
    let catalog = Catalog::from_sources(&[a, b, c]).unwrap();
    let ambiguous = catalog
        .resolve(Selector::Asset {
            mode: Mode::Audio,
            kind: Some(Kind::Sample),
            id: "1",
        })
        .unwrap_err();
    assert_eq!(ambiguous.kind(), AudioErrorKind::Ambiguous);
    for label in ["first.EMI", "second.EMI"] {
        assert!(ambiguous.to_string().contains(label));
    }
    let sequence = catalog
        .resolve(Selector::Asset {
            mode: Mode::Music,
            kind: Some(Kind::Sequence),
            id: "second.EMI#entry=1/sequence=2",
        })
        .unwrap();
    let songs = export_music(
        &[b],
        &MusicOptions {
            id: Some(sequence.id.clone()),
            loops: 2,
            allow_approximations: true,
            pitch_context: None,
        },
    )
    .unwrap();
    assert_eq!(
        songs
            .files
            .iter()
            .filter(|member| member.name.ends_with(".mid"))
            .count(),
        1
    );
    assert_eq!(songs.report.songs[0].sequences[0].sequence_index, 2);
    let banks = export_banks(
        &[a],
        &BankOptions {
            id: None,
            role: None,
            reference_rate: 44100,
        },
    )
    .unwrap();
    let cues = export_xa(
        &[c],
        &XaOptions {
            id: Some("8192".into()),
            kind: XaKind::Cue,
            arithmetic: Arithmetic::SplitFloor,
            history: InitialHistory::Continuous,
        },
    )
    .unwrap();
    for (source, export, music) in [
        (a, banks.files, false),
        (b, songs.files, true),
        (c, cues.files, false),
    ] {
        let packed = repack(
            &buffers(&export),
            &RepackOptions {
                music,
                ..Default::default()
            },
        )
        .unwrap();
        let rebuilt = packed
            .files
            .iter()
            .find(|file| file.name != "pack.json")
            .unwrap();
        assert_eq!(rebuilt.bytes.as_slice(), source.bytes);
        assert_eq!(
            verify(rebuilt.input(), Some(source.bytes))
                .unwrap()
                .checks
                .whole_file
                .status,
            Status::Pass
        );
        assert_eq!(matches!(packed.report, PackReport::Music(_)), music);
    }
    let truncated = SourceInput {
        name: "unrelated-name.STR",
        bytes: &xa[..3101 * 2336],
    };
    let report = verify(truncated, Some(truncated.bytes)).unwrap();
    assert_eq!(report.checks.categories().len(), 7);
    assert_eq!(report.checks.completeness.status, Status::Fail);
    assert_eq!(report.checks.whole_file.status, Status::Pass);
    assert_eq!(report.checks.rendering.status, Status::MissingEvidence);
}

#[test]
#[ignore = "requires BOF3_AUDIO_CORPUS"]
fn edited_archive_keeps_physical_slots_but_cannot_claim_an_original_mapping() {
    let name = "BIN/BGM/BGM004.EMI";
    let mut bytes = original(name);
    let catalog = Catalog::from_sources(&[SourceInput {
        name,
        bytes: &bytes,
    }])
    .unwrap();
    let mapping = catalog.mapping().unwrap();
    let slot = mapping.associations[0].load_slot;
    assert!(mapping.associations[0].game_bank_id.is_some());
    assert!(
        catalog
            .assets
            .iter()
            .any(|asset| !asset.game_song_ids.is_empty())
    );

    let last = bytes.last_mut().unwrap();
    assert_eq!(*last, b'_');
    *last = 0;
    let input = SourceInput {
        name,
        bytes: &bytes,
    };
    let edited = Catalog::from_sources(&[input]).unwrap();
    let association = &edited.mapping().unwrap().associations[0];
    assert_eq!(association.load_slot, slot);
    assert_eq!(association.game_bank_id, None);
    assert!(
        edited
            .assets
            .iter()
            .all(|asset| asset.game_bank_id.is_none()
                && asset.game_song_ids.is_empty()
                && asset.roles.is_empty())
    );

    let banks = export_banks(
        &[input],
        &BankOptions {
            id: None,
            role: None,
            reference_rate: 44_100,
        },
    )
    .unwrap();
    let songs = export_music(
        &[input],
        &MusicOptions {
            id: None,
            loops: 1,
            allow_approximations: true,
            pitch_context: None,
        },
    )
    .unwrap();
    for (files, music) in [(banks.files, false), (songs.files, true)] {
        let packed = repack(
            &buffers(&files),
            &RepackOptions {
                music,
                ..Default::default()
            },
        )
        .unwrap();
        assert!(packed.files.iter().any(|file| file.bytes == bytes));
    }
}
