use super::*;
use crate::digest::sha256_hex;

pub(super) const RESIDENT: u32 = 0x8009_6800;
const SECONDARY: u32 = 0x801d_0c00;

pub(super) fn resident(root: &Path) -> Vec<u8> {
    let file = fs::read(root.join("SLUS_004.22")).unwrap();
    assert_eq!(sha256_hex(&file), original::US_EXECUTABLE_SHA256);
    assert_eq!(word(&file, 0x18), RESIDENT);
    assert_eq!(word(&file, 0x1c), 0x160800);
    file
}

fn check(data: &[u8], base: u32, sites: &[(u32, u32)]) {
    for &(address, expected) in sites {
        assert_eq!(
            word(data, (address - base) as usize),
            expected,
            "{address:#x}"
        );
    }
}

pub(super) fn directory(
    root: &Path,
    exe: &[u8],
    battle: &[u8],
    slot: usize,
    entry: Entry,
    data: &[u8],
) {
    let Some(layout) = layout::lookup(entry) else {
        assert_eq!(entry.ram_ptr, GAME);
        return;
    };
    match layout.owner {
        Owner::Area(at) => {
            let index = entry.check_word - 0x34;
            assert_eq!(slot, 683 + index as usize);
            check(
                exe,
                RESIDENT,
                &[(0x8017_f974 + index * 4, AREA + at as u32)],
            );
        }
        Owner::Battle { entries, .. } => {
            let pairs = (0x800b_65f8 - RESIDENT) as usize;
            let callbacks: Vec<_> = (pairs..pairs + 151 * 8)
                .step_by(8)
                .filter(|&pos| word(battle, pos) == slot as u32)
                .map(|pos| (word(battle, pos + 4) - EFFECT) as usize)
                .collect();
            if callbacks.is_empty() {
                let twin = match original::disc().unwrap().files[slot].path.as_str() {
                    "BIN/BMAGIC/MAGIC076.EMI" => "BIN/BMAGIC/MAGIC077.EMI",
                    "BIN/BMAGIC/MAGIC112.EMI" => "BIN/BMAGIC/MAGIC080.EMI",
                    _ => panic!("missing BATTLE entry for slot {slot}"),
                };
                assert!(data == payload(root, twin, EFFECT).1);
            } else {
                assert!(
                    callbacks.iter().all(|at| entries.contains(at)),
                    "slot {slot}"
                );
            }
        }
        Owner::Auxiliary | Owner::Scenario(_) => {}
    }
}

#[test]
#[ignore = "requires BOF3_TEXT_CORPUS with original US overlays"]
fn loader_and_indirect_call_sites_match_the_us_images() {
    let root = corpus();
    let file = resident(&root);
    check(
        &file[0x800..],
        RESIDENT,
        &[
            (0x8016_2160, 0x0004_2080),
            (0x8016_23d8, 0x8c63_645c),
            (0x8016_23dc, 0x8c42_0000),
            (0x8016_23e0, 0),
            (0x8016_23e4, 0x1462_0008),
            (0x8016_23e8, 0x2402_0001),
            (0x8016_2bc8, 0x0003_1900),
            (0x8016_2bd0, 0x8c62_0000),
            (0x8016_2bdc, 0x8c62_0004),
            (0x8016_2be8, 0x8c62_0008),
            (0x8016_2bf4, 0x9462_000c),
            (0x8016_2c4c, 0x0c05_d69e),
            (0x8016_2c50, 0xae22_0000),
            (0x8016_2c6c, 0x2462_0003),
            (0x8016_2c70, 0x0002_8082),
            (0x8016_2c74, 0x0c05_d69e),
            (0x8016_2c78, 0x0200_2821),
        ],
    );
    let (entry, game) = payload(&root, "BIN/ETC/GAME.EMI", GAME);
    assert_eq!(entry.index, 0);
    check(
        &game,
        GAME,
        &[
            (0x8019_cc1c, 0x0c05_6b23),
            (0x8019_cc20, 0x0044_2021),
            (0x8019_fc68, 0x8c44_0038),
            (0x8019_fc7c, 0x0c05_e40e),
            (0x8019_fc80, 0),
            (0x801a_1408, 0x8c23_f974),
            (0x801a_1420, 0x0c06_a34e),
            (0x801a_1424, 0x0220_2021),
            (0x801a_17fc, 0x8c23_f974),
            (0x801a_1804, 0x8c63_0004),
            (0x801a_1814, 0x0c06_8fcf),
            (0x801a_1818, 0),
            (0x801a_9310, 0x0040_f809),
            (0x801a_9314, 0),
            (0x801a_aa9c, 0x0040_f809),
            (0x801a_aaa0, 0),
            (0x801c_1e10, 0x8c22_d4c0),
            (0x801c_1e24, 0x0040_f809),
            (0x801c_1e28, 0),
            (0x801c_1e5c, 0x8c22_d510),
            (0x801c_1e70, 0x0040_f809),
            (0x801c_1e74, 0),
        ],
    );
    let (entry, battle) = payload(&root, "BIN/BATTLE/BATTLE.EMI", RESIDENT);
    assert_eq!(entry.index, 15);
    check(
        &battle,
        RESIDENT,
        &[
            (0x800a_dfd4, 0x3c02_1f80),
            (0x800a_dfd8, 0x8c42_0044),
            (0x800a_dfe0, 0x9042_0005),
            (0x800a_dfe4, 0),
            (0x800a_dfe8, 0x0002_10c0),
            (0x800a_dff4, 0x8c22_65fc),
            (0x800a_dff8, 0),
            (0x800a_dffc, 0x0040_f809),
            (0x800a_e000, 0),
            (0x800a_e220, 0x9424_65f8),
            (0x800a_e224, 0x3402_ffff),
            (0x800a_e228, 0x1082_0009),
            (0x800a_e22c, 0),
            (0x800a_e230, 0x0c05_87f7),
            (0x800a_e234, 0),
        ],
    );
    let at = (0x800b_6510 - RESIDENT) as usize;
    let selectors = &battle[at..at + 232];
    assert_eq!(selectors.iter().max(), Some(&150));
    assert_eq!(
        (0..151)
            .filter(|i| !selectors.contains(i))
            .collect::<Vec<_>>(),
        [2, 7, 119]
    );
    let (entry, result) = payload(&root, "BIN/BATTLE/BATTLE.EMI", SECONDARY);
    assert_eq!(entry.index, 3);
    check(
        &result,
        SECONDARY,
        &[
            (0x801d_6ca0, 0x8c22_acf4),
            (0x801d_6ca8, 0x0040_f809),
            (0x801d_6cac, 0),
            (0x801e_acfc, EFFECT + 0x58),
            (0x801e_ad08, EFFECT + 4),
        ],
    );
}

#[test]
#[ignore = "requires BOF3_TEXT_CORPUS with original US overlays"]
fn paired_and_community_callbacks_resolve_in_their_own_overlays() {
    let root = corpus();
    let (_, game) = payload(&root, "BIN/ETC/GAME.EMI", GAME);
    let plp = original::disc()
        .unwrap()
        .files
        .iter()
        .filter(|f| f.path.starts_with("BIN/PLCHAR/PLP"));
    let mut count = 0;
    for (index, file) in plp.enumerate() {
        let (entry, image) = payload(&root, &file.path, 0x801c_e400);
        assert_eq!(entry.index, 0);
        for directory in [0x37964, 0x379d8] {
            let callback = word(&game, directory + index * 4);
            check(
                &image,
                entry.ram_ptr,
                &[(callback - 8, 0x03e0_0008), (callback, 0x3c02_1f80)],
            );
        }
        count += 1;
    }
    assert_eq!(count, 19);
    let (_, commu) = payload(&root, "BIN/ETC/COMMU00.EMI", EFFECT);
    for (suffix, positions) in [
        ("01", &[0x39f8][..]),
        ("02", &[0x3a8c, 0x3a90, 0x3a94, 0x3a98]),
        ("02B", &[0x3a8c, 0x3a90, 0x3a94, 0x3a98]),
        ("03", &[0x3aa4]),
        ("04", &[0x3ac0]),
        ("05", &[0x3af4]),
    ] {
        let path = format!("BIN/ETC/COMMU{suffix}.EMI");
        let (_, image) = payload(&root, &path, SECONDARY);
        for &at in positions {
            check(&image, SECONDARY, &[(word(&commu, at), 0x3c02_801f)]);
        }
    }
}
