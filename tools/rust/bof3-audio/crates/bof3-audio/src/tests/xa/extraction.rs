use crate::{
    archive::disc::DiscImage, tests::files::export_xa as extract, xa::Arithmetic,
    xa::extraction::Kind,
};
use std::{
    fs,
    path::{Path, PathBuf},
    sync::atomic::{AtomicU64, Ordering},
};

struct Directory(PathBuf);
impl Directory {
    fn new() -> Self {
        static NEXT: AtomicU64 = AtomicU64::new(0);
        let p = std::env::temp_dir().join(format!(
            "bof3-xa-extract-{}-{}",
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

#[path = "../support/xa.rs"]
mod fixture;
use fixture::sector;
fn options(
    directory: &Directory,
    archive: PathBuf,
) -> crate::tests::files::Export<crate::interchange::XaOptions> {
    crate::tests::files::Export {
        disc_root: None,
        archives: vec![archive],
        output: directory.0.join("export"),
        options: crate::interchange::XaOptions {
            id: None,
            kind: Kind::Stream,
            arithmetic: Arithmetic::CombinedRounded,
            history: crate::xa::selection::InitialHistory::Zero,
        },
    }
}

#[test]
#[ignore = "requires independent Rust XML/WAV and FFmpeg consumers"]
fn multiplexed_streams_preserve_unknown_sectors_tails_and_file_channel_identities() {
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
    let mut options = options(&directory, input);
    options.options.id = Some("0".into());
    assert!(
        extract(&options)
            .unwrap_err()
            .to_string()
            .contains("ambiguous")
    );
    options.options.id = None;
    let report = extract(&options).unwrap();
    assert_eq!(
        (
            report.sources,
            report.assets,
            report.sectors,
            report.pcm_frames
        ),
        (1, 3, 4, 14112)
    );
    super::consumer::validate(&options.output, None, None);
    assert!(
        extract(&options)
            .unwrap_err()
            .to_string()
            .contains("already exists")
    );
}

#[test]
fn invalid_sectors_and_inapplicable_options_cannot_publish_output() {
    let directory = Directory::new();
    let input = directory.0.join("bad.STR");
    let mut data = sector(1, 0, 0, 0x11);
    data[8 + 17 * 128..24 + 17 * 128].fill(0xfc);
    fs::write(&input, data).unwrap();
    let options = options(&directory, input);
    assert!(
        extract(&options)
            .unwrap_err()
            .to_string()
            .contains("unsupported parameter")
    );
    assert!(!options.output.exists());
    assert_eq!(fs::read_dir(&directory.0).unwrap().count(), 1);
}

#[test]
#[ignore = "requires BOF3_AUDIO_TRACK, BOF3_AUDIO_EXE, BOF3_AUDIO_CORPUS and Rust/FFmpeg consumers"]
fn complete_original_streams_and_all_cues_export_with_independent_pcm_and_table_checks() {
    let directory = Directory::new();
    let media = directory.0.join("media");
    fs::create_dir(&media).unwrap();

    let exe = PathBuf::from(std::env::var_os("BOF3_AUDIO_EXE").unwrap());
    let disc = DiscImage::fixture(&PathBuf::from(
        std::env::var_os("BOF3_AUDIO_TRACK").unwrap(),
    ))
    .unwrap();
    for source in [
        "BIN/BMAG_XA/MAGIC00.STR",
        "BIN/SCE_XA/S_XA00.STR",
        "BIN/SCE_XA/VOICE.STR",
        "LOGO/CAPCOM30.STR",
    ] {
        fs::write(
            media.join(Path::new(source).file_name().unwrap()),
            disc.read_xa(source).unwrap().bytes(),
        )
        .unwrap();
    }
    let mut options = crate::tests::files::Export {
        disc_root: Some(media.clone()),
        archives: vec![],
        output: directory.0.join("streams"),
        options: crate::interchange::XaOptions {
            id: None,
            kind: Kind::Stream,
            arithmetic: Arithmetic::CombinedRounded,
            history: crate::xa::selection::InitialHistory::Zero,
        },
    };
    let report = extract(&options).unwrap();
    assert_eq!(
        (
            report.sources,
            report.assets,
            report.sectors,
            report.pcm_frames
        ),
        (4, 31, 26599, 84174048)
    );
    super::consumer::validate(&options.output, Some(&media), Some(&exe));
    options.options.kind = Kind::Cue;
    options.output = directory.0.join("cues");
    let report = extract(&options).unwrap();
    assert_eq!(
        (
            report.sources,
            report.assets,
            report.sectors,
            report.pcm_frames
        ),
        (3, 896, 26115, 83196288)
    );
    super::consumer::validate(&options.output, Some(&media), Some(&exe));
    options.disc_root = None;
    options.archives = vec![super::truncated_source(
        &directory.0,
        "BIN/SCE_XA/VOICE.STR",
        3101,
    )];
    options.options.kind = Kind::Stream;
    options.output = directory.0.join("truncated");
    assert!(
        extract(&options)
            .unwrap_err()
            .to_string()
            .contains("known truncated")
    );
    assert!(!options.output.exists());
}
