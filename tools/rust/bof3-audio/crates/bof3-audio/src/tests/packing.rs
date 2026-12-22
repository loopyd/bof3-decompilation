use crate::catalog::model::Catalog;
use crate::interchange::wave::Wave;
use std::{
    fs,
    path::{Path, PathBuf},
    sync::atomic::{AtomicU64, Ordering},
};

struct Directory(PathBuf);
impl Directory {
    fn new() -> Self {
        static NEXT: AtomicU64 = AtomicU64::new(0);
        let path = std::env::temp_dir().join(format!(
            "bof3-pack-{}-{}",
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

fn options(input: &Path, output: &Path) -> crate::tests::files::Pack {
    crate::tests::files::Pack {
        input: input.into(),
        output: output.into(),
    }
}

fn bank_path(root: &Path) -> PathBuf {
    let node = crate::tests::files::read(&root.join("audio.xml")).unwrap();
    crate::tests::files::relative_file(root, root, node.children[0].attribute("path").unwrap())
        .unwrap()
}

#[test]
fn refuses_ambiguous_roots_empty_roots_escape_paths_and_existing_outputs() {
    let directory = Directory::new();
    let input = directory.0.join("input");
    fs::create_dir(&input).unwrap();
    let output = directory.0.join("result");
    let opts = options(&input, &output);
    fs::write(
        input.join("audio.xml"),
        "<audio schema=\"bof3.audio-extraction/v2\" mode=\"audio\" kind=\"bank\"/>",
    )
    .unwrap();
    assert!(
        crate::tests::files::pack_banks(&opts)
            .unwrap_err()
            .to_string()
            .contains("no banks")
    );
    fs::write(input.join("bank.xml"), "<bank/>").unwrap();
    assert!(
        crate::tests::files::pack_banks(&opts)
            .unwrap_err()
            .to_string()
            .contains("ambiguous")
    );
    fs::remove_file(input.join("bank.xml")).unwrap();
    fs::write(directory.0.join("outside.xml"), "<bank/>").unwrap();
    fs::write(input.join("audio.xml"), "<audio schema=\"bof3.audio-extraction/v2\" mode=\"audio\" kind=\"bank\"><bank id=\"x\" path=\"../outside.xml\" source_sha256=\"x\"/></audio>").unwrap();
    assert!(
        crate::tests::files::pack_banks(&opts)
            .unwrap_err()
            .to_string()
            .contains("escape")
    );
    assert!(!output.exists());
    fs::write(&output, "existing").unwrap();
    assert!(
        crate::tests::files::pack_banks(&opts)
            .unwrap_err()
            .to_string()
            .contains("already exists")
    );
    assert_eq!(fs::read(output).unwrap(), b"existing");
}

#[test]
#[ignore = "requires BOF3_AUDIO_CORPUS; full folder packing and failure publication"]
fn original_bank_folders_pack_standalone_and_as_root_with_verified_edits() {
    let directory = Directory::new();
    let corpus = PathBuf::from(std::env::var_os("BOF3_AUDIO_CORPUS").unwrap());
    let input = directory.0.join("input");
    fs::create_dir(&input).unwrap();
    // Delete the copied inputs after extraction to prove XML preservation is sufficient.
    let mut originals = std::collections::BTreeMap::new();
    for name in ["BGM000.EMI", "BGM002.EMI"] {
        let path = input.join(name);
        let bytes = fs::read(corpus.join("BIN/BGM").join(name)).unwrap();
        fs::write(&path, &bytes).unwrap();
        originals.insert(
            path.canonicalize().unwrap().to_str().unwrap().to_owned(),
            bytes,
        );
    }
    let export = directory.0.join("export");
    let mut opts = options(&export, &directory.0.join("unchanged"));
    crate::tests::files::export_banks(&crate::tests::files::Export {
        disc_root: Some(input.clone()),
        archives: vec![],
        output: export.clone(),
        options: crate::interchange::BankOptions {
            id: None,
            role: None,
            reference_rate: 44100,
        },
    })
    .unwrap();
    // Disc-root identities are relative.
    let originals = originals
        .into_iter()
        .map(|(p, b)| {
            (
                Path::new(&p)
                    .file_name()
                    .unwrap()
                    .to_str()
                    .unwrap()
                    .to_owned(),
                b,
            )
        })
        .collect::<std::collections::BTreeMap<_, _>>();
    fs::remove_dir_all(input).unwrap();
    let report = crate::tests::files::pack_banks(&opts).unwrap();
    assert_eq!(report.archives.len(), 2);
    for archive in &report.archives {
        assert!(archive.byte_equal);
        assert_eq!(
            fs::read(opts.output.join(&archive.path)).unwrap(),
            originals[&archive.source]
        );
    }
    let path = bank_path(&export);
    let manifest_text = fs::read_to_string(&path).unwrap();
    let node = crate::tests::files::read(&path).unwrap();
    let sample = &node.child("samples").unwrap().children[0];
    let wav_path = crate::tests::files::relative_file(
        &export,
        path.parent().unwrap(),
        sample.attribute("path").unwrap(),
    )
    .unwrap();
    let original_wav = fs::read(&wav_path).unwrap();
    let mut wave = Wave::from_bytes(&original_wav).unwrap();
    for value in wave.pcm.iter_mut().step_by(17) {
        *value = value.saturating_add(511);
    }
    fs::write(&wav_path, wave.to_bytes().unwrap()).unwrap();
    opts.output = directory.0.join("edited");
    let edited = crate::tests::files::pack_banks(&opts).unwrap();
    assert_eq!(
        edited
            .banks
            .iter()
            .flat_map(|b| &b.samples)
            .filter(|s| s.changed)
            .count(),
        1
    );
    assert_eq!(edited.archives.iter().filter(|a| !a.byte_equal).count(), 1);
    let archive = edited.archives.iter().find(|a| !a.byte_equal).unwrap();
    let original =
        emi_ex_v2::image::ArchiveImage::from_bytes(originals[&archive.source].clone()).unwrap();
    let rebuilt = emi_ex_v2::image::ArchiveImage::from_bytes(
        fs::read(opts.output.join(&archive.path)).unwrap(),
    )
    .unwrap();
    assert_eq!(original.bytes().len(), rebuilt.bytes().len());
    for (entry, _) in original.entries().iter().enumerate() {
        if entry != node.number::<usize>("body_entry").unwrap() {
            assert_eq!(
                original.entry(entry).unwrap(),
                rebuilt.entry(entry).unwrap()
            );
        }
    }
    opts.input = path.parent().unwrap().into();
    opts.output = directory.0.join("standalone");
    let standalone = crate::tests::files::pack_banks(&opts).unwrap();
    assert_eq!(standalone.archives.len(), 1);
    assert_eq!(standalone.archives[0].output_sha256, archive.output_sha256);
    // Invalid XML edits and WAV capacity failures never publish output.
    opts.output = directory.0.join("failure");
    fs::write(
        &path,
        manifest_text.replacen("content_type=\"unresolved\"", "content_type=\"vocals\"", 1),
    )
    .unwrap();
    assert!(
        crate::tests::files::pack_banks(&opts)
            .unwrap_err()
            .to_string()
            .contains("content_type")
    );
    assert!(!opts.output.exists());
    fs::write(&path, &manifest_text).unwrap();
    wave.sampler.as_mut().unwrap().loops.clear();
    wave.pcm.resize(
        sample.number::<usize>("encoded_bytes").unwrap() / 16 * 28 + 28,
        0,
    );
    fs::write(&wav_path, wave.to_bytes().unwrap()).unwrap();
    assert!(
        crate::tests::files::pack_banks(&opts)
            .unwrap_err()
            .to_string()
            .contains("capacity")
    );
    assert!(!opts.output.exists());
    fs::write(wav_path, original_wav).unwrap();
    let report = crate::tests::files::pack_banks(&opts).unwrap();
    assert!(report.archives.iter().all(|a| a.byte_equal));
}

#[test]
#[ignore = "requires BOF3_AUDIO_CORPUS; extracts and packs every original EMI with a bank"]
fn entire_bank_corpus_round_trips_whole_emi_files() {
    let directory = Directory::new();
    let corpus = PathBuf::from(std::env::var_os("BOF3_AUDIO_CORPUS").unwrap());
    let catalog = Catalog::read(Some(&corpus), &[]).unwrap();
    let mut counts = (0, 0, 0);
    for source in catalog
        .sources
        .iter()
        .filter(|s| s.entries.iter().any(|e| e.file_type == 6))
    {
        let export = directory.0.join("export");
        let output = directory.0.join("packed");
        let opts = options(&export, &output);
        let extraction = crate::tests::files::export_banks(&crate::tests::files::Export {
            disc_root: None,
            archives: vec![corpus.join(&source.source)],
            output: export.clone(),
            options: crate::interchange::BankOptions {
                id: None,
                role: None,
                reference_rate: 44100,
            },
        })
        .unwrap();
        let report = crate::tests::files::pack_banks(&opts)
            .unwrap_or_else(|e| panic!("{}: {e}", source.source));
        assert_eq!(report.archives.len(), 1);
        assert!(report.archives[0].byte_equal);
        assert_eq!(
            fs::read(output.join(&report.archives[0].path)).unwrap(),
            fs::read(corpus.join(&source.source)).unwrap()
        );
        counts.0 += 1;
        counts.1 += extraction.banks;
        counts.2 += extraction.samples;
        fs::remove_dir_all(export).unwrap();
        fs::remove_dir_all(output).unwrap();
    }
    assert_eq!((counts.1, counts.2), (1020, 8385));
    println!(
        "whole-file bank corpus: {} EMI archives, {} banks, {} samples",
        counts.0, counts.1, counts.2
    );
}

#[test]
#[ignore = "requires BOF3_AUDIO_CORPUS; shared-source edits and preservation conflicts"]
fn multiple_banks_merge_edits_but_reject_conflicting_preservation() {
    use crate::digest::sha256_hex;
    use emi_ex_v2::image::ArchiveImage;
    let directory = Directory::new();
    let corpus = PathBuf::from(std::env::var_os("BOF3_AUDIO_CORPUS").unwrap());
    let original =
        ArchiveImage::from_bytes(fs::read(corpus.join("BIN/BGM/BGM000.EMI")).unwrap()).unwrap();
    let entries = [
        (6u16, original.entry(0).unwrap()),
        (7, original.entry(2).unwrap()),
        (6, original.entry(0).unwrap()),
        (7, original.entry(2).unwrap()),
        (0x55, b"opaque unrelated data".as_slice()),
    ];
    let mut emi = vec![0; 2048];
    emi[..4].copy_from_slice(&(entries.len() as u32).to_le_bytes());
    emi[8..16].copy_from_slice(b"MATH_TBL");
    for (index, (kind, bytes)) in entries.into_iter().enumerate() {
        let at = 16 + index * 16;
        emi[at..at + 4].copy_from_slice(&(bytes.len() as u32).to_le_bytes());
        emi[at + 4..at + 8].copy_from_slice(&(if index < 2 { 0u32 } else { 1u32 }).to_le_bytes());
        emi[at + 8..at + 12].copy_from_slice(b"OLD!"); // stale cached first word remains byte-exact if unchanged
        emi[at + 12..at + 14].copy_from_slice(&kind.to_le_bytes());
        emi[at + 14..at + 16].copy_from_slice(b"XY");
        emi.extend(bytes);
        emi.resize(emi.len().div_ceil(2048) * 2048, 0xa5);
    }
    emi.extend(b"unrelated trailer");
    let source = directory.0.join("shared.EMI");
    fs::write(&source, &emi).unwrap();
    let export = directory.0.join("export");
    let mut opts = options(&export, &directory.0.join("unchanged"));
    crate::tests::files::export_banks(&crate::tests::files::Export {
        disc_root: None,
        archives: vec![source],
        output: export.clone(),
        options: crate::interchange::BankOptions {
            id: None,
            role: None,
            reference_rate: 44100,
        },
    })
    .unwrap();
    let root_path = export.join("audio.xml");
    let root_text = fs::read_to_string(&root_path).unwrap();
    let root = crate::tests::files::read(&root_path).unwrap();
    assert_eq!(root.children.len(), 2);
    let report = crate::tests::files::pack_banks(&opts).unwrap();
    assert_eq!(
        fs::read(opts.output.join(&report.archives[0].path)).unwrap(),
        emi
    );
    for link in &root.children {
        let path =
            crate::tests::files::relative_file(&export, &export, link.attribute("path").unwrap())
                .unwrap();
        let node = crate::tests::files::read(&path).unwrap();
        let sample = &node.child("samples").unwrap().children[0];
        let wav = crate::tests::files::relative_file(
            &export,
            path.parent().unwrap(),
            sample.attribute("path").unwrap(),
        )
        .unwrap();
        let mut wave = Wave::from_bytes(&fs::read(&wav).unwrap()).unwrap();
        for value in wave.pcm.iter_mut().step_by(7) {
            *value = value.saturating_add(2048);
        }
        fs::write(wav, wave.to_bytes().unwrap()).unwrap();
    }
    opts.output = directory.0.join("edited");
    let report = crate::tests::files::pack_banks(&opts).unwrap();
    assert_eq!(report.archives.len(), 1);
    assert_eq!(report.archives[0].changed_entries, [1, 3]);
    let rebuilt =
        ArchiveImage::from_bytes(fs::read(opts.output.join(&report.archives[0].path)).unwrap())
            .unwrap();
    let original = ArchiveImage::from_bytes(emi.clone()).unwrap();
    for index in [0, 2, 4] {
        assert_eq!(
            rebuilt.entry(index).unwrap(),
            original.entry(index).unwrap()
        );
    }
    // Every changed byte is in a selected payload or its cached TOC first word.
    for (offset, (a, b)) in emi.iter().zip(rebuilt.bytes()).enumerate() {
        if a != b {
            assert!(
                [1, 3].into_iter().any(|index| {
                    let e = &original.entries()[index];
                    (e.offset as usize..e.offset as usize + e.size as usize).contains(&offset)
                        || (24 + index * 16..28 + index * 16).contains(&offset)
                }),
                "unexpected changed byte {offset}"
            );
        }
    }
    let link = &root.children[1];
    let path =
        crate::tests::files::relative_file(&export, &export, link.attribute("path").unwrap())
            .unwrap();
    let mut text = fs::read_to_string(&path).unwrap();
    let old_hash = sha256_hex(&emi);
    *emi.last_mut().unwrap() ^= 1;
    let new_hash = sha256_hex(&emi);
    text = text.replace(&old_hash, &new_hash);
    let end = text.find("</preservation>").unwrap();
    text.replace_range(end - 2..end, &format!("{:02x}", emi.last().unwrap()));
    fs::write(path, text).unwrap();
    let changed_root = root_text
        .lines()
        .map(|line| {
            if line.contains(link.attribute("path").unwrap()) {
                line.replace(&old_hash, &new_hash)
            } else {
                line.to_owned()
            }
        })
        .collect::<Vec<_>>()
        .join("\n");
    fs::write(root_path, changed_root).unwrap();
    opts.output = directory.0.join("conflict");
    assert!(
        crate::tests::files::pack_banks(&opts)
            .unwrap_err()
            .to_string()
            .contains("conflicting preserved archives")
    );
    assert!(!opts.output.exists());
}
