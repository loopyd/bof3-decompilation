use crate::tests::files::export_banks as banks;
use std::{
    fs,
    path::PathBuf,
    sync::atomic::{AtomicU64, Ordering},
};

struct Directory(PathBuf);

impl Directory {
    fn new() -> Self {
        static NEXT: AtomicU64 = AtomicU64::new(0);
        let path = std::env::temp_dir().join(format!(
            "bof3-extraction-{}-{}",
            std::process::id(),
            NEXT.fetch_add(1, Ordering::Relaxed)
        ));
        fs::create_dir(&path).unwrap();
        Self(path)
    }
}

impl Drop for Directory {
    fn drop(&mut self) {
        fs::remove_dir_all(&self.0).unwrap();
    }
}

#[path = "../support/bank.rs"]
mod fixture;
use fixture::archive;
fn options(
    directory: &Directory,
    archive: PathBuf,
) -> crate::tests::files::Export<crate::interchange::BankOptions> {
    crate::tests::files::Export {
        disc_root: None,
        archives: vec![archive],
        output: directory.0.join("export"),
        options: crate::interchange::BankOptions {
            id: None,
            role: None,
            reference_rate: 44100,
        },
    }
}

#[test]
fn bank_folder_preserves_archive_layers_loops_and_xml_path_characters() {
    let directory = Directory::new();
    let input = directory.0.join("a&<\"'\t\n.EMI");
    fs::write(&input, archive(false)).unwrap();
    let mut options = options(&directory, input);
    options.options.reference_rate = 22050;
    let report = banks(&options).unwrap();
    assert_eq!(
        (
            report.banks,
            report.samples,
            report.pcm_frames,
            report.approximate_loops
        ),
        (1, 1, 28, 0)
    );
    super::consumer::validate(&options.output, None);
    let original_manifest = fs::read(options.output.join("audio.xml")).unwrap();
    assert!(
        banks(&options)
            .unwrap_err()
            .to_string()
            .contains("already exists")
    );
    assert_eq!(
        fs::read(options.output.join("audio.xml")).unwrap(),
        original_manifest
    );
}

#[test]
fn invalid_samples_xml_and_ambiguous_ids_do_not_publish_or_leave_staging() {
    let directory = Directory::new();
    let first = directory.0.join("first.EMI");
    let second = directory.0.join("second.EMI");
    fs::write(&first, archive(false)).unwrap();
    fs::write(&second, archive(true)).unwrap();
    let mut options = options(&directory, first.clone());
    options.archives.push(second.clone());
    options.options.id = Some("0".into());
    assert!(
        banks(&options)
            .unwrap_err()
            .to_string()
            .contains("ambiguous ID")
    );
    options.options.id = None;
    let error = banks(&options).unwrap_err().to_string();
    assert!(
        error.contains("sample 1") && error.contains("predictor"),
        "{error}"
    );
    assert!(!options.output.exists());
    assert_eq!(fs::read_dir(&directory.0).unwrap().count(), 2);
    let invalid_xml = directory.0.join("invalid\u{1}.EMI");
    fs::rename(&first, &invalid_xml).unwrap();
    options.archives = vec![invalid_xml];
    assert!(banks(&options).unwrap_err().to_string().contains("XML 1.0"));
    assert!(!options.output.exists());
    assert_eq!(fs::read_dir(&directory.0).unwrap().count(), 2);
}

#[test]
fn invalid_surface_rate_and_existing_output_fail_before_media_access() {
    let directory = Directory::new();
    let mut options = crate::tests::files::Export {
        disc_root: None,
        archives: vec![],
        output: directory.0.clone(),
        options: crate::interchange::BankOptions {
            id: None,
            role: None,
            reference_rate: 48000,
        },
    };
    assert!(
        crate::interchange::export_banks(&[], &options.options)
            .unwrap_err()
            .to_string()
            .contains("reference rate")
    );
    options.options.reference_rate = 44100;
    assert!(
        banks(&options)
            .unwrap_err()
            .to_string()
            .contains("already exists")
    );
}

#[test]
#[ignore = "requires BOF3_AUDIO_CORPUS and Rust XML/RIFF consumer"]
fn all_original_banks_export_exact_archive_snapshots_and_independent_pcm_reference() {
    let directory = Directory::new();
    let root = PathBuf::from(std::env::var_os("BOF3_AUDIO_CORPUS").unwrap());
    let options = crate::tests::files::Export {
        disc_root: Some(root.clone()),
        archives: vec![],
        output: directory.0.join("corpus"),
        options: crate::interchange::BankOptions {
            id: None,
            role: None,
            reference_rate: 44100,
        },
    };
    let report = banks(&options).unwrap();
    assert_eq!(
        (
            report.banks,
            report.samples,
            report.pcm_frames,
            report.approximate_loops
        ),
        (1020, 8385, 138296704, 790)
    );
    super::consumer::validate(&options.output, Some(&root));
}
