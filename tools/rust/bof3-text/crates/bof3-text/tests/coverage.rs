use bof3_text::{catalog::Source, coverage};
use std::{fs, path::PathBuf};

const POLICY: &[u8] = include_bytes!("../../../data/payload-inventory.json");

#[test]
fn additional_files_cannot_replace_originals_or_qualify_by_name() {
    let sources = [
        Source::new("license_data.dat", b"changed").unwrap(),
        Source::new("Breath of Fire III (USA).xml", b"<iso_project/>").unwrap(),
        Source::new("BIN/BGM/BGM000/0.bin", b"").unwrap(),
    ];
    let report = coverage::report(&sources, POLICY).unwrap();
    assert!(!report.complete);
    assert_eq!(report.disc_membership.matched_files, 0);
    assert_eq!(
        report.disc_membership.unqualified_additional_files.len(),
        sources.len()
    );
    assert!(
        report
            .files
            .iter()
            .all(|item| item.derived_from.is_none() && item.ranges.is_empty())
    );
}

#[test]
#[ignore = "requires BOF3_TEXT_CORPUS with extracted EMI derivatives"]
fn a_complete_manifest_and_every_derived_payload_bind_to_a_verified_parent() {
    let root = PathBuf::from(std::env::var_os("BOF3_TEXT_CORPUS").unwrap());
    let names = [
        "BIN/BGM/BGM000.EMI",
        "BIN/BGM/BGM000/emi.json",
        "BIN/BGM/BGM000/0.bin",
        "BIN/BGM/BGM000/1.bin",
        "BIN/BGM/BGM000/2.bin",
        "license_data.dat",
        "Breath of Fire III (USA).xml",
        "track02.wav",
    ];
    let data = names.map(|name| fs::read(root.join(name)).unwrap());
    let mut sources: Vec<_> = names
        .iter()
        .zip(&data)
        .map(|(name, bytes)| Source::new(name, bytes).unwrap())
        .collect();
    let report = coverage::report(&sources, POLICY).unwrap();
    assert!(
        report
            .disc_membership
            .unqualified_additional_files
            .is_empty(),
        "{:?}",
        report.disc_membership.unqualified_additional_files
    );
    assert_eq!(
        report
            .files
            .iter()
            .filter(|item| item.derived_from.is_some())
            .count(),
        7
    );
    assert_eq!(
        report
            .files
            .iter()
            .flat_map(|item| &item.ranges)
            .map(|range| range.length)
            .sum::<usize>(),
        data[0].len()
    );

    let mut manifest: serde_json::Value = serde_json::from_slice(&data[1]).unwrap();
    manifest["entries"][0]["first4"] = serde_json::json!(0);
    let edited = serde_json::to_vec_pretty(&manifest).unwrap();
    sources[1] = Source::new(names[1], &edited).unwrap();
    sources[2] = Source::new(names[2], &data[2][1..]).unwrap();
    let altered = coverage::report(&sources, POLICY).unwrap();
    assert_eq!(
        altered.disc_membership.unqualified_additional_files,
        [names[2], names[1]]
    );
    let absent = coverage::report(&sources[1..], POLICY).unwrap();
    assert_eq!(absent.disc_membership.unqualified_additional_files.len(), 4);
}

#[test]
#[ignore = "requires BOF3_TEXT_CORPUS with original US STR and executable files"]
fn stream_interleave_and_frame_extents_partition_only_original_sectors() {
    let root = PathBuf::from(std::env::var_os("BOF3_TEXT_CORPUS").unwrap());
    let exe = fs::read(root.join("SLUS_004.22")).unwrap();
    let consumer = Source::new("SLUS_004.22", &exe).unwrap();
    for (path, audio, filler, movie) in [
        ("BIN/SCE_XA/S_XA00.STR", 11302, 29114, 0),
        ("BIN/BMAG_XA/MAGIC00.STR", 14856, 552, 0),
        ("BIN/SCE_XA/VOICE.STR", 297, 3239, 0),
        ("LOGO/CAPCOM30.STR", 144, 0, 1011),
    ] {
        let mut bytes = fs::read(root.join(path)).unwrap();
        let source = Source::new(path, &bytes).unwrap();
        let report = coverage::report(&[consumer, source], POLICY).unwrap();
        let record = report.files.iter().find(|file| file.path == path).unwrap();
        let mut next = 0;
        let (mut bodies, mut fill, mut headers, mut coded) = (0, 0, 0, 0);
        for span in &record.ranges {
            assert_eq!(span.offset, next);
            assert_eq!(span.status, "known-nontext");
            next += span.length;
            match (span.offset % 2336, span.length) {
                (8, 2304) => bodies += 1,
                (8, 2048) => fill += 1,
                (8, 32) => headers += 1,
                (40, n) if span.evidence.contains("VLC input") => coded += n,
                _ => {}
            }
        }
        assert_eq!(next, bytes.len());
        assert_eq!((bodies, fill, headers), (audio, filler, movie));
        if movie != 0 {
            assert_eq!(coded, 1_636_556);
        }
        let unbound = coverage::report(&[source], POLICY).unwrap();
        assert!(
            unbound.files[0]
                .ranges
                .iter()
                .all(|s| s.status == "unresolved")
        );
        let offset = if path.ends_with("S_XA00.STR") {
            463 * 2336 + 8
        } else {
            40
        };
        bytes[offset] ^= 1;
        let edited = Source::new(path, &bytes).unwrap();
        let failed = coverage::report(&[consumer, edited], POLICY).unwrap();
        assert_eq!(failed.disc_membership.changed_files, [path]);
        assert!(
            failed
                .files
                .iter()
                .find(|file| file.path == path)
                .unwrap()
                .ranges
                .iter()
                .all(|s| s.status == "unresolved")
        );
    }
}

#[test]
fn missing_changed_and_stale_inputs_fail_closed() {
    let original = "SLUS_004.22";
    let report = coverage::report(&[Source::new(original, b"changed").unwrap()], POLICY).unwrap();
    assert_eq!(report.disc_membership.changed_files, [original]);
    assert!(
        report
            .disc_membership
            .missing_files
            .iter()
            .any(|f| f == "SYSTEM.CNF")
    );
    assert_eq!(report.unresolved_ranges, 1);
    assert_eq!(report.verification.resolved_bytes, 0);
    assert!(!report.complete);
    assert!(report.verification.policy_current);

    let mut stale = POLICY.to_vec();
    stale.push(b' ');
    let report = coverage::report(&[], &stale).unwrap();
    assert!(!report.verification.policy_current);
    assert!(report.blockers.iter().any(|b| b.contains("policy")));
    assert!(!report.complete);
    assert!(coverage::report(&[], b"").is_err());
}
