use bof3_textures::ranges::NontextRange;

use crate::models::Entry;
use crate::monsters::{self, CAPACITY, COUNT, PREFIX, STRIDE};

mod animation;
mod auxiliary;
mod surface;

pub(super) fn nontext(entry: Entry, data: &[u8], entries: &[(Entry, &[u8])]) -> Vec<NontextRange> {
    if entry.transfer_mode != 0
        || usize::try_from(entry.size) != Ok(data.len())
        || data.first_chunk::<4>().copied().map(u32::from_le_bytes) != Some(entry.check_word)
    {
        return Vec::new();
    }
    match (entry.ram_ptr, entry.index) {
        (0x8003_2000, 9 | 10 | 12 | 16) => attributes(data, entries).unwrap_or_default(),
        (0x800d_3800, 4 | 10) => animation::ranges(data).unwrap_or_default(),
        (0x800e_3800, 3 | 9) => sprite_definitions(data),
        (0x800e_4000, 10 | 11 | 13 | 17) if monsters::supports(entry, data) => encounters(data),
        (0x800f_5000, 5) => auxiliary::fishing(entry, data, entries),
        (0x8010_4000, 8 | 12 | 13 | 15) => surface::ranges(data).unwrap_or_default(),
        (0x801c_e400, 0) if entry.offset == 0x800 => player_code(entry.check_word, data),
        (0x8011_7000, 13) => auxiliary::objects(entry, data, entries).unwrap_or_default(),
        _ => Vec::new(),
    }
}

fn player_code(id: u32, data: &[u8]) -> Vec<NontextRange> {
    let (end, digest) = match (id, data.len()) {
        (0x27, 9_428) => (
            9_304,
            "98b83aa1d6951af3844ea34058e34fbcc18acb5d5e8f69eb4aa289107564bfa8",
        ),
        (0x31, 9_224) => (
            9_100,
            "3eee6be151e6a3ffff13ca98efad8521719a29bcd7ffd465f37f2ec5188389e3",
        ),
        _ => return Vec::new(),
    };
    if crate::digest::sha256_hex(data) != digest {
        return Vec::new();
    }
    vec![super::overlay::stored(
        4..end,
        "US paired character overlay instructions",
    )]
}

fn attributes(data: &[u8], entries: &[(Entry, &[u8])]) -> Option<Vec<NontextRange>> {
    let mut maps = entries
        .iter()
        .filter(|(entry, _)| entry.transfer_mode == 0 && entry.ram_ptr == 0x8010_4000);
    let (_, map) = maps.next()?;
    let [width, height] = *map.first_chunk::<2>()?;
    let cells = usize::from(width) * usize::from(height);
    let used = cells.div_ceil(2);
    if maps.next().is_some()
        || data.len() != 5_000
        || cells == 0
        || used > data.len()
        || (!cells.is_multiple_of(2) && data[used - 1] & 15 != 0)
        || data[used..].iter().any(|&byte| byte != 0)
    {
        return None;
    }
    let mut ranges = vec![NontextRange {
        offset: 0,
        length: used,
        evidence: "US AREA packed attribute grid. GAME#0 0x801C6FD4 uses the same archive's surface dimensions for row-major high/low nibble reads at 0x801C7038 and 0x801C7050.",
    }];
    if used < data.len() {
        ranges.push(NontextRange {
            offset: used,
            length: data.len() - used,
            evidence: "US AREA zero fill after the last addressable cell in the fixed 10,000-nibble allocation. GAME#0 0x801C6FD4 bounds both coordinates.",
        });
    }
    Some(ranges)
}

fn sprite_definitions(data: &[u8]) -> Vec<NontextRange> {
    let Some(([count, 0, 0, 0], records)) = data.split_first_chunk::<4>() else {
        return Vec::new();
    };
    if *count == 0 || records.len() != usize::from(*count) * 8 {
        return Vec::new();
    }
    let mut ranges = Vec::with_capacity(usize::from(*count) + 1);
    ranges.push(NontextRange {
        offset: 1,
        length: 3,
        evidence: "US AREA sprite count alignment to the 0x800E3804 record base. SLUS 0x8014DD44 reads a byte count and 0x8014DD6C scales the index by eight.",
    });
    for (index, record) in records.as_chunks::<8>().0.iter().enumerate() {
        if record[3] != 0 {
            return Vec::new();
        }
        ranges.push(NontextRange {
            offset: 4 + index * 8 + 3,
            length: 1,
            evidence: "US AREA sprite definition halfword +2. SLUS 0x8014DDCC fetches both bytes and 0x8014DDD4 stores only the low byte. The unused high byte is zero.",
        });
    }
    ranges
}

fn encounters(data: &[u8]) -> Vec<NontextRange> {
    let (rows, records) = data.split_at(PREFIX);
    let templates = records.as_chunks::<STRIDE>().0;
    let active = templates.iter().take_while(|record| record[0] != 0).count();
    if templates[active..].iter().flatten().any(|&byte| byte != 0) {
        return Vec::new();
    }
    for row in rows.as_chunks::<9>().0 {
        if row[8] > 16
            || row[..8]
                .iter()
                .any(|&id| id != 0xff && usize::from(id) >= active)
        {
            return Vec::new();
        }
    }
    let mut ranges = Vec::with_capacity(COUNT + 1);
    ranges.push(NontextRange {
        offset: 0,
        length: PREFIX,
        evidence: "US AREA encounter rows. GAME#0 0x801C6A7C accumulates byte +8 at nine-byte intervals. 0x801C6184 and 0x801C6AEC select eight template indices or vacant slots.",
    });
    for (index, record) in templates.iter().enumerate() {
        let drops = record[0x2c..0x34].as_chunks::<4>().0;
        let rules = record[0x34..0x74].as_chunks::<16>().0;
        if record[11..14] != [0; 3]
            || drops
                .iter()
                .any(|drop| drop[1] >= 4 || drop[2] >= 8 || drop[3] != 0)
            || rules
                .iter()
                .any(|rule| !matches!(rule[0], 0..=39 | 99) || rule[1] >= 8 || rule[5] != 0)
            || record[0x78..0x81].iter().any(|&value| value >= 8)
        {
            return Vec::new();
        }
        ranges.push(NontextRange {
            offset: PREFIX + index * STRIDE + CAPACITY,
            length: STRIDE - CAPACITY,
            evidence: if index < active {
                "US AREA encounter template after the name. BATTLE#15 0x800AC218 and 0x800AC704 use stride 0x88. Numeric fields include two item records and four rules read by 0x8009BC10, 0x8009C04C and 0x8009C994."
            } else {
                "US AREA vacant encounter template after the name. BATTLE#15 0x800AC704 searches eight slots. The unused suffix of the template array is cleared and no formation selects these slots."
            },
        });
    }
    ranges
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::{env, fs, path::PathBuf};

    #[test]
    #[ignore = "requires BOF3_TEXT_CORPUS with original US AREA archives"]
    fn malformed_field_records_and_out_of_grid_bytes_remain_unclassified() {
        let root = PathBuf::from(env::var_os("BOF3_TEXT_CORPUS").unwrap());
        let bytes = fs::read(root.join("BIN/WORLD00/AREA000.EMI")).unwrap();
        let entries = crate::lexagraph::entries(&bytes).unwrap();
        for (slot, offset, value) in [
            (3, 7, 1),
            (4, 0x7a, 0xff),
            (9, 4_000, 1),
            (10, 8, 17),
            (12, 5, 0xff),
        ] {
            let (entry, data) = entries[slot];
            assert!(!nontext(entry, data, &entries).is_empty(), "entry {slot}");
            let mut corrupted = data.to_vec();
            corrupted[offset] = value;
            assert!(
                nontext(entry, &corrupted, &entries).is_empty(),
                "entry {slot}"
            );
        }
    }

    #[test]
    #[ignore = "requires BOF3_TEXT_CORPUS with original US AREA archives"]
    fn external_mesh_with_an_uncovered_quad_is_rejected() {
        let root = PathBuf::from(env::var_os("BOF3_TEXT_CORPUS").unwrap());
        let mut bytes = fs::read(root.join("BIN/WORLD01/AREA067.EMI")).unwrap();
        let entries = crate::lexagraph::entries(&bytes).unwrap();
        let (entry, data) = entries[13];
        assert!(!nontext(entry, data, &entries).is_empty());
        let count = entries[14].0.offset + 0x2640;
        bytes[count] -= 1;
        let entries = crate::lexagraph::entries(&bytes).unwrap();
        assert!(nontext(entry, entries[13].1, &entries).is_empty());
    }
}
