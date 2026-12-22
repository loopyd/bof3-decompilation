use std::{
    fs,
    path::{Path, PathBuf},
};

use crate::{lexagraph, original};

use super::*;

mod consumers;

#[test]
fn check_word_only_entry_requires_the_rtest_geometry() {
    let entry = Entry {
        index: 0,
        offset: 0x800,
        size: 4,
        ram_ptr: GAME,
        transfer_mode: 0,
        check_word: 0x1c0,
    };
    let data = entry.check_word.to_le_bytes();
    let [range]: [NontextRange; 1] = nontext(entry, &data).try_into().unwrap();
    assert_eq!((range.offset, range.length), (0, 4));
    assert!(nontext(entry, &data[..3]).is_empty());
    assert!(nontext(entry, &[0; 4]).is_empty());
    for other in [
        Entry { index: 1, ..entry },
        Entry {
            transfer_mode: 1,
            ..entry
        },
        Entry {
            ram_ptr: AREA,
            ..entry
        },
        Entry { size: 5, ..entry },
    ] {
        assert!(nontext(other, &data).is_empty());
    }
}

#[test]
fn instruction_checks_reject_bad_edges_delays_and_opcodes() {
    fn valid(words: &[u32]) -> bool {
        let data = words
            .iter()
            .flat_map(|w| w.to_le_bytes())
            .collect::<Vec<_>>();
        let mut image = Image {
            data: &data,
            base: AREA,
            code: 4..data.len(),
            roles: vec![Role::Unknown; data.len()],
        };
        image.native().is_some()
    }
    let ret = 0x03e0_0008;
    let load = 0x8c82_0000;
    let branch = 0x1040_0001;
    assert!(valid(&[0x34, load, 0, branch, 0, ret, 0]));
    assert!(!valid(&[0x34, load, branch, 0, ret, 0]));
    assert!(!valid(&[0x34, branch, ret, 0]));
    assert!(!valid(&[0x34, 0x1040_0003, 0, ret, 0]));
    assert!(!valid(&[0x34, 0x0040_f809, 0, ret, 0]));
    assert!(!valid(&[0x34, u32::MAX, ret, 0]));
    assert!(!valid(&[0x34, ret]));
}

#[test]
fn event_terminator_must_be_at_a_command_boundary() {
    assert_eq!(area::event(&[0xc0, 0xff, 0xff]), Some(3));
    assert_eq!(area::event(&[0xc0, 0xff]), None);
    assert_eq!(area::event(&[0xf0, 0x10, 0xff, 0xff]), Some(4));
    assert_eq!(area::event(&[0xf0, 0x11, 0, 0xff]), None);
    assert_eq!(area::event(&[0xf2, 0xff]), None);
}

#[test]
fn failed_role_check_keeps_neighbors_unclaimed() {
    let mut image = Image {
        data: &[0; 12],
        base: AREA,
        code: 4..4,
        roles: vec![Role::Unknown; 12],
    };
    image.mark(4..8, Role::Event).unwrap();
    assert!(image.mark(7..11, Role::Motion).is_none());
    assert!(image.mark(8..13, Role::Event).is_none());
    let ranges = image.ranges();
    assert_eq!(ranges.len(), 1);
    assert_eq!((ranges[0].offset, ranges[0].length), (4, 4));
}

fn corpus() -> PathBuf {
    PathBuf::from(std::env::var_os("BOF3_TEXT_CORPUS").unwrap())
}

fn word(data: &[u8], at: usize) -> u32 {
    u32::from_le_bytes(data[at..at + 4].try_into().unwrap())
}

fn payload(root: &Path, path: &str, base: u32) -> (Entry, Vec<u8>) {
    let file = fs::read(root.join(path)).unwrap();
    let (entry, data) = lexagraph::entries(&file)
        .unwrap()
        .into_iter()
        .find(|(entry, _)| entry.ram_ptr == base)
        .unwrap();
    (entry, data.to_vec())
}

fn editable_spans(check: u32) -> &'static [(usize, usize)] {
    match check {
        0x1e => &[
            (0x58, 8),
            (0x60, 3),
            (0x70c, 3),
            (0x790, 5),
            (0x798, 4),
            (0x7bc, 3),
        ],
        0x9c => &[(8, 10)],
        0x10f => &[(4, 3), (8, 5), (0x10, 5), (0x7c74, 12)],
        0x146 => &[(0x1ea0, 13), (0x1ead, 6), (0x1eba, 5), (0x1ec7, 5)],
        0x165 => &[
            (0x1f64, 5),
            (0x1f6c, 4),
            (0x1f70, 2),
            (0x1f74, 5),
            (0x1f7c, 6),
            (0x1f88, 2),
            (0x1f8c, 12),
        ],
        _ => &[],
    }
}

#[test]
#[ignore = "requires BOF3_TEXT_CORPUS with original US overlays"]
fn altered_descriptor_directory_loop_count_and_credits_fail_closed() {
    let root = corpus();
    for (file, base, at, replacement) in [
        ("BIN/WORLD00/AREA000.EMI", AREA, 0x13f8, 0u32),
        ("BIN/WORLD00/AREA000.EMI", AREA, 0x208, 0x02ff),
        ("BIN/WORLD00/AREA016.EMI", AREA, 0xdc, 0x2a02_000c),
        ("BIN/SCENARIO/SCENA17.EMI", SCENARIO, 0x3180, 0),
        ("BIN/BMAGIC/MAGIC060.EMI", EFFECT, 0x1f84, 0x801f_0b84),
        ("BIN/ETC/GAME.EMI", GAME, 0x37964, 0x801c_fd40),
    ] {
        let (entry, mut data) = payload(&root, file, base);
        assert!(!nontext(entry, &data).is_empty(), "{file}");
        assert_ne!(word(&data, at), replacement);
        data[at..at + 4].copy_from_slice(&replacement.to_le_bytes());
        assert!(nontext(entry, &data).is_empty(), "{file} +{at:#x}");
    }
}

#[test]
#[ignore = "requires BOF3_TEXT_CORPUS with original US overlays"]
fn original_overlay_references_stay_in_their_own_sections() {
    let root = corpus();
    let exe = consumers::resident(&root);
    let (_, battle) = payload(&root, "BIN/BATTLE/BATTLE.EMI", consumers::RESIDENT);
    let mut images = 0;
    for (slot, file) in original::disc().unwrap().files.iter().enumerate() {
        if file.emi_entries.is_none()
            || !file.path.starts_with("BIN/WORLD")
                && !file.path.starts_with("BIN/BMAGIC/")
                && !file.path.starts_with("BIN/SCENARIO/")
                && !file.path.starts_with("BIN/ETC/")
                && !file.path.starts_with("BIN/BATTLE/")
        {
            continue;
        }
        let archive = fs::read(root.join(&file.path)).unwrap();
        let entries = lexagraph::entries(&archive).unwrap();
        for &(entry, data) in &entries {
            if !matches!(entry.ram_ptr, AREA | SCENARIO | EFFECT | GAME) {
                continue;
            }
            images += 1;
            let ranges = nontext(entry, data);
            assert!(!ranges.is_empty(), "{}#{}", file.path, entry.index);
            consumers::directory(&root, &exe[0x800..], &battle, slot, entry, data);
            let mut end = 0;
            for range in ranges {
                assert!(end <= range.offset);
                end = range.offset + range.length;
                assert!(end <= data.len());
                for &(at, length) in editable_spans(entry.check_word) {
                    assert!(
                        at >= end || at + length <= range.offset,
                        "{} +{at:#x}",
                        file.path
                    );
                }
            }
        }
    }
    assert_eq!(images, 379);
}
