use crate::render::psx::Body;
use crate::render::psx::Options;
use std::fs;

#[test]
fn timing_and_selection_limits_fail_before_runtime_execution() {
    let valid = Options {
        sequence: 0,
        layout: None,
        body: Body::Duration(44100),
        release_frames: 88200,
        safety_frames: 44100 * 600,
    };
    valid.validate().unwrap();
    for invalid in [
        Options {
            sequence: 4,
            ..valid.clone()
        },
        Options {
            layout: Some(3),
            ..valid.clone()
        },
        Options {
            body: Body::Duration(0),
            ..valid.clone()
        },
        Options {
            body: Body::Duration(u64::MAX),
            ..valid.clone()
        },
        Options {
            safety_frames: 44100,
            ..valid.clone()
        },
        Options {
            safety_frames: 44100 * 601,
            ..valid.clone()
        },
    ] {
        assert!(invalid.validate().is_err());
    }
}

#[test]
#[ignore = "requires BOF3_AUDIO_EXE and BOF3_AUDIO_CORPUS"]
fn ambiguous_entries_and_manifest_body_conflicts_fail_before_bios_boot() {
    use crate::machine::{
        image::executable::Executable,
        image::firmware::{Image, ROM_BYTES},
    };
    use emi_ex_v2::image::ArchiveImage;
    let exe =
        Executable::from_bytes(fs::read(std::env::var_os("BOF3_AUDIO_EXE").unwrap()).unwrap())
            .unwrap();
    let path = std::path::PathBuf::from(std::env::var_os("BOF3_AUDIO_CORPUS").unwrap())
        .join("BIN/BGM/BGM000.EMI");
    let bytes = fs::read(path).unwrap();
    let archive = ArchiveImage::from_bytes(bytes.clone()).unwrap();
    let error = |archive: &ArchiveImage, sequence| {
        crate::machine::reference::prepare_music(
            &exe,
            Image::from_bytes(vec![0; ROM_BYTES]).unwrap(),
            archive,
            None,
            sequence,
        )
        .err()
        .unwrap()
        .to_string()
    };
    assert!(error(&archive, 4).contains("has no sequence index"));
    let mut duplicate = bytes;
    duplicate[0x3c..0x3e].copy_from_slice(&6u16.to_le_bytes());
    assert!(
        error(&ArchiveImage::from_bytes(duplicate).unwrap(), 0).contains("found entries [0, 2]")
    );
    let body = archive.entry(2).unwrap();
    let shortened = archive
        .replace_entries(&[(2, &body[..body.len() - 16])])
        .unwrap();
    assert!(error(&shortened, 0).contains("VH describes"));
}

#[test]
#[ignore = "requires BOF3_AUDIO_BIOS, BOF3_AUDIO_EXE and BOF3_AUDIO_CORPUS"]
fn automatic_layout_fits_large_archives_without_cue_or_filename_rules() {
    use crate::machine::{image::executable::Executable, image::firmware::Image};
    use emi_ex_v2::image::ArchiveImage;
    let exe =
        Executable::from_bytes(fs::read(std::env::var_os("BOF3_AUDIO_EXE").unwrap()).unwrap())
            .unwrap();
    let firmware = fs::read(std::env::var_os("BOF3_AUDIO_BIOS").unwrap()).unwrap();
    let corpus = std::path::PathBuf::from(std::env::var_os("BOF3_AUDIO_CORPUS").unwrap());
    // Preparation accepts archive bytes, never a path, song name or cue ID.
    for name in ["BGMEND.EMI", "BGMOPN.EMI"] {
        let archive =
            ArchiveImage::from_bytes(fs::read(corpus.join("BIN/BGM").join(name)).unwrap()).unwrap();
        let prepare = |layout| {
            crate::machine::reference::prepare_music(
                &exe,
                Image::from_bytes(firmware.clone()).unwrap(),
                &archive,
                layout,
                0,
            )
        };
        let automatic = prepare(None).unwrap();
        assert_eq!(automatic.identity.layout, 2);
        assert_eq!(automatic.identity.requested_layout, None);
        let explicit = prepare(Some(2)).unwrap();
        assert_eq!(explicit.identity.layout, 2);
        assert_eq!(explicit.identity.requested_layout, Some(2));
        assert_eq!(
            automatic.identity.slot.spu_base,
            explicit.identity.slot.spu_base
        );
        assert_eq!(automatic.identity.dma_bytes, explicit.identity.dma_bytes);
        for layout in [0, 1] {
            let error = prepare(Some(layout)).err().unwrap().to_string();
            assert!(
                error.contains(&format!("layout {layout} slot 0 capacity")),
                "{error}"
            );
        }
    }
}

#[test]
#[ignore = "requires BOF3_AUDIO_CORPUS"]
fn owned_driver_loop_limits_preserve_finite_counts_end_markers_and_pcm_prefix() {
    use crate::machine::audio::progress::Stop;
    use crate::machine::driver::Image;
    use crate::render::psx as psx_render;
    use emi_ex_v2::image::ArchiveImage;
    let image = Image::embedded().unwrap();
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
    let options = Options {
        sequence: 0,
        layout: None,
        body: Body::Loops(1),
        release_frames: 4410,
        safety_frames: 44100 * 10,
    };
    let render =
        |archive: &ArchiveImage, options: &Options| psx_render::render(&image, archive, options);
    let infinite = sequence(127, 48);
    let one = render(&infinite, &options).unwrap();
    let two = render(
        &infinite,
        &Options {
            body: Body::Loops(2),
            ..options.clone()
        },
    )
    .unwrap();
    assert_eq!(one.report.progress.total_infinite_traversals, 1);
    assert_eq!(two.report.progress.total_infinite_traversals, 2);
    assert_eq!(two.report.progress.loop_starts, 1);
    assert_eq!(two.report.progress.end_markers, 0);
    assert_eq!(
        two.report.progress.boundary.as_ref().unwrap().reason,
        Stop::InfiniteLoopLimit
    );
    assert!(two.report.body_frames > one.report.body_frames);
    let boundary = one.report.body_frames as usize * 2;
    assert_eq!(&one.wave.pcm[..boundary], &two.wave.pcm[..boundary]);
    assert!(one.wave.pcm[..boundary].iter().any(|&s| s != 0));
    assert_eq!(
        two.wave.frames() as u64,
        two.report.body_frames + options.release_frames
    );
    assert!(two.report.stop_call_started_at_frame >= two.report.body_frames);
    let opened = two
        .report
        .initialization_calls
        .iter()
        .find(|call| call.entry == image.entry("audio_sequence_open").unwrap())
        .unwrap();
    assert_eq!(opened.arguments[2], 1);
    let finite = sequence(2, 48);
    let finite_one = render(&finite, &options).unwrap();
    let finite_three = render(
        &finite,
        &Options {
            body: Body::Loops(3),
            ..options.clone()
        },
    )
    .unwrap();
    assert_eq!(finite_one.wave, finite_three.wave);
    assert_eq!(finite_one.report.progress.total_infinite_traversals, 0);
    assert_eq!(finite_one.report.progress.end_markers, 1);
    assert_eq!(
        finite_one.report.progress.boundary.as_ref().unwrap().reason,
        Stop::EndMarker
    );
    // A callback that cannot return must fail, even after its observer sees the loop limit.
    let error = render(&sequence(127, 0), &options)
        .err()
        .unwrap()
        .to_string();
    assert!(error.contains("transition safety limit"), "{error}");
}
