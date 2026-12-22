use std::ops::Range;

use bof3_textures::ranges::NontextRange;

use super::overlay::{HEADER, accepts, callbacks, pointed_rows, stored, tiles};
use crate::{digest::sha256_hex, models::Entry};

const ALIGNMENT: &str = "US SHOP storage between the end of a fixed string or data record and the next object. Preserve all bytes after the terminator, including nonzero alignment.";

pub(super) fn nontext(entry: Entry, data: &[u8]) -> Vec<NontextRange> {
    if !accepts(entry, data) {
        return Vec::new();
    }
    match (entry.index, entry.offset, entry.check_word, data.len()) {
        (1, 0x39000, 0x20, 0x1134)
            if sha256_hex(data)
                == "4085bb55d18007389e57c8400eeb51be7026e17a10b33af1ae8a5665d5d381af" =>
        {
            game(data)
        }
        (0, 0x800, 0x1c1, 0x964) | (1, 0x1000, 0x1c1, 0x964)
            if sha256_hex(data)
                == "fd0e8ae9fb703a6f02a6ea1d710cb2aebd2d03591b674ac6ce969637fdfaef30" =>
        {
            map_test(data)
        }
        (0, 0x800, 0x13, 0x1566c)
            if sha256_hex(data)
                == "b9b26c0d387ebbbaa211ed949806f76f5a3cc6ae891df39793ef12335c158219" =>
        {
            shop(data)
        }
        _ => None,
    }
    .unwrap_or_default()
}

fn game(data: &[u8]) -> Option<Vec<NontextRange>> {
    Some(vec![
        stored(0..4, HEADER),
        stored(
            4..0x104c,
            "US GAME entry 1 title MIPS code selected by SLUS 0x8014EC6C, slot 610. Original function and callback walks include branch delays and the restore epilogue after the loop at 0x801D0C74. No execution claim.",
        ),
        callbacks(
            data,
            &(4..0x104c),
            0x104c..0x106c,
            "US GAME title callback table. 0x801D0C2C forms 0x801D1C4C and 0x801D0C5C calls the selected target.",
        )?,
        stored(
            0x106c..0x1134,
            "US GAME title rectangles. Twenty ten-byte rows. Halfword reads at 0x801D1858, 0x801D186C, 0x801D1880, 0x801D1894 and 0x801D18A8 supply UV, dimensions and palette data.",
        ),
    ])
}

fn map_test(data: &[u8]) -> Option<Vec<NontextRange>> {
    let (coordinates, []) = data.get(4..404)?.as_chunks::<2>() else {
        return None;
    };
    let (labels, []) = data.get(404..)?.as_chunks::<10>() else {
        return None;
    };
    if coordinates.len() != 200 || labels.len() != coordinates.len() {
        return None;
    }
    let mut full = 0;
    for (area, (&[x, y], label)) in coordinates.iter().zip(labels).enumerate() {
        if x > 165 || y > 225 || (area == 186 && (x, y) != (10, 10)) {
            return None;
        }
        let used = label.iter().position(|&b| b == 0).unwrap_or(label.len());
        if used == 0 || label[used..].iter().any(|&b| b != 0) {
            return None;
        }
        full += usize::from(used == label.len());
    }
    (full == 44).then(|| vec![
        stored(0..4, HEADER),
        stored(4..404, "US MTEST or RTEST inactive map-test coordinates. Two bytes per AREA. The texture catalog checks all 200 grids, retaining AREA186 (10,10) at width 10. Slots 611 and 612 are absent from valid US loader requests."),
        stored(404..2404, "US MTEST or RTEST inactive ten-byte map-test labels. 44 full rows and 156 zero-tailed rows. Rows 111 and 112 include UPPER and LOWER, rows 167..174 include BARD. No US consumer or text encoding established. SLUS 0x80161FDC, 0x8016728C and 0x801637EC and GAME 0x801A7814 exclude slots 611 and 612 for valid selectors."),
    ])
}

fn shop(data: &[u8]) -> Option<Vec<NontextRange>> {
    let code = 0x2a0..0x14544;
    let table = |bytes, evidence| callbacks(data, &code, bytes, evidence);
    let mut ranges = vec![
        stored(0..4, HEADER),
        table(
            4..0x1c,
            "US SHOP switch at 0x801D3880, indexed load at 0x801D3878.",
        )?,
        stored(
            0x20..0x3c,
            "US SHOP memory-card filename key and alignment. 0x801D5268 and 0x801D5944 select BASLUS-00422BOF3%02d for file operations. 0x801D6FAC compares its 16-byte prefix.",
        ),
        table(
            0x3c..0x68,
            "US SHOP switch at 0x801D547C, indexed load at 0x801D5474.",
        )?,
        table(
            0x7c..0x94,
            "US SHOP switch at 0x801D5EB8, indexed load at 0x801D5EB0.",
        )?,
        stored(
            0x94..0x98,
            "US SHOP memory-card wildcard and alignment. 0x801D6F08 passes the asterisk and a limit of 16 to directory search 0x801EFCA8.",
        ),
        stored(
            0x1dc..0x1e0,
            "US SHOP formation order and alignment. 0x801D99C8..0x801D99D0 reads indices 0, 1 and 2.",
        ),
        table(
            0x1ec..0x220,
            "US SHOP switch at 0x801DBA78, indexed load at 0x801DBA70.",
        )?,
        table(
            0x22c..0x244,
            "US SHOP switch at 0x801DD5C4, indexed load at 0x801DD5BC.",
        )?,
        stored(
            0x278..0x27c,
            "US SHOP byte loaded at 0x801DF178 and its word alignment.",
        ),
        stored(
            code.clone(),
            "US SHOP original MIPS code. GAME 0x80198998 selects slot 613. Function and local table target walks cover 0x801D0EA0..0x801E5144 including the delay words. Ordinary returns assumed. No selector bound or execution claim.",
        ),
        table(
            0x14544..0x145e8,
            "US SHOP mode and phase callbacks indexed at 0x801D0EBC, 0x801D1100, 0x801D113C, 0x801D12DC, 0x801D14CC, 0x801D2808, 0x801D332C and 0x801D350C.",
        )?,
        tiles(
            data,
            0x145e8..0x146c4,
            1,
            "US SHOP duplicate tile list. Exact 220-byte copy of the list at 0x801E5738 selected by 0x801DDF38. Includes the FF sentinel and alignment. No separate caller identified.",
        )?,
        table(
            0x146c4..0x1477c,
            "US SHOP callbacks indexed at 0x801D39D8, 0x801D3AC4, 0x801D41CC, 0x801D46C0 and 0x801D61A0.",
        )?,
        stored(
            0x1477c..0x1480c,
            "US SHOP nine 16-byte position records. 0x801D6430..0x801D6490 combines group and row offsets. 0x801D64A0, 0x801D64B4 and 0x801D64C8 read the three coordinates.",
        ),
        table(0x1485c..0x1487c, "US SHOP callbacks indexed at 0x801D7360.")?,
        tiles(
            data,
            0x1487c..0x14c14,
            23,
            "US SHOP tile lists for 0x801AF390. 0x801D8670, 0x801DA3E4, 0x801DB74C, 0x801D8DF8, 0x801DBCE4 and 0x801DDF38 select lists of position and tile triples with FF sentinel and word alignment.",
        )?,
        stored(
            0x14c34..0x14c3c,
            "US SHOP parameter selectors read at 0x801D8BDC and word alignment.",
        ),
        stored(
            0x14c50..0x14c80,
            "US SHOP twelve packed words. 0x801D8FE8 supplies the table to the calculation calling 0x8017B2B4.",
        ),
        stored(
            0x14c98..0x14cb0,
            "US SHOP three signed coordinate pairs. 0x801D9AB0 and 0x801D9AC8 load multiplicands for the position transform.",
        ),
        stored(
            0x14dc0..0x14df0,
            "US SHOP action counts, command indices and alignment. 0x801DA7C4 reads the count and 0x801DA8EC resolves the selected action through the separate label pointer table.",
        ),
        stored(
            0x14e08..0x14e10,
            "US SHOP parameter selectors read at 0x801DB558 and word alignment.",
        ),
        stored(
            0x14e24..0x14f20,
            "US SHOP 43 UV and dimension records at 0x801E5A24, 76 tile indices at 0x801E5AD0 and four list starts at 0x801E5B1C. 0x801DBDFC, 0x801DBE04 and 0x801DBE4C select them.",
        ),
    ];
    if data.get(0x145e8..0x146c4)? != data.get(0x14b38..0x14c14)? {
        return None;
    }
    for start in (0x114..0x1dc).step_by(20) {
        ranges.push(stored(start + 8..start + 20, "US SHOP signed formation positions. 0x801D98CC copies ten 20-byte records. Each has three coordinate pairs after its seven-byte label and count."));
    }
    ranges.extend(menu(data, &code)?);
    ranges.extend(tails(data)?);
    Some(ranges)
}

fn menu(data: &[u8], code: &Range<usize>) -> Option<Vec<NontextRange>> {
    let table = |bytes, evidence| callbacks(data, code, bytes, evidence);
    let mut ranges = vec![
        stored(
            0x14fc8..0x14fec,
            "US SHOP three pairs of position and flag records. 0x801DF82C and 0x801DF89C form 0x801E5BC8 and test the field at +4.",
        ),
        table(
            0x14fec..0x15018,
            "US SHOP callbacks indexed at 0x801DE1A4, 0x801DE1E0 and 0x801DE86C.",
        )?,
        stored(
            0x15018..0x15048,
            "US SHOP three 16-byte position records. 0x801DEC94, 0x801DECAC and 0x801DECC8 load the three coordinates.",
        ),
        stored(
            0x15048..0x15068,
            "US SHOP eight signed step pairs read at 0x801DEAF8 and 0x801DEB1C.",
        ),
        tiles(
            data,
            0x15078..0x150e4,
            9,
            "US SHOP tile lists and word alignment. 0x801E5C9C duplicates the list at 0x801E565C. 0x801E142C, 0x801E1444, 0x801E1950, 0x801E1960, 0x801E1988, 0x801E1F78, 0x801E1FA0 and 0x801E1FD4 form arguments to 0x801AF390.",
        )?,
        stored(
            0x150e4..0x150e8,
            "US SHOP inactive word 00071112. The tile list at 0x801E5CD8 stops at FF at 0x801E5CE3. 0x801DF994 indexes the following callback table at 0x801E5CE8. No US pointer or address construction for the intervening word found.",
        ),
        table(
            0x150e8..0x1511c,
            "US SHOP callbacks indexed at 0x801DF994, 0x801DFDD4 and 0x801E0948.",
        )?,
        stored(
            0x15124..0x1512c,
            "US SHOP inactive SKILL copy and alignment. No original pointer or address construction. NOTE at 0x801E5D1C stops at its own NUL in 0x801AF224 and 0x8014F8FC. Only the copy at 0x801E5B74 has a label pointer. The next callback table starts at 0x801E5D2C.",
        ),
        table(0x1512c..0x15138, "US SHOP callbacks indexed at 0x801E1B98.")?,
        table(
            0x1513c..0x151d8,
            "US SHOP callbacks indexed at 0x801E2028, 0x801E2064, 0x801E2130, 0x801E25AC, 0x801E27E0, 0x801E282C, 0x801E29EC and 0x801E2AD4.",
        )?,
        stored(
            0x151d8..0x151dc,
            "US SHOP halfword at 0x801E5DD8 read by 0x801E2BF0 with word alignment.",
        ),
        table(
            0x151dc..0x1520c,
            "US SHOP callbacks indexed at 0x801E2C3C, 0x801E2DD8 and 0x801E2ED4.",
        )?,
        stored(
            0x1520c..0x1522c,
            "US SHOP two selector lists. 0x801E3058 and 0x801E3340 index bytes at 0x801E5E0C and 0x801E5E1C.",
        ),
        table(0x1522c..0x15238, "US SHOP callbacks indexed at 0x801E3744.")?,
        stored(
            0x15238..0x15248,
            "US SHOP selector list read at 0x801E3894.",
        ),
        table(
            0x15248..0x1527c,
            "US SHOP callbacks indexed at 0x801E3BC8, 0x801E3D1C and 0x801E3E70.",
        )?,
        tiles(
            data,
            0x1527c..0x152dc,
            3,
            "US SHOP tile lists and alignment. 0x801E3FFC, 0x801E4024 and 0x801E41D4 form arguments to 0x801AF390.",
        )?,
        stored(
            0x1530c..0x15314,
            "US SHOP command count, indices and alignment. 0x801E3F8C and 0x801E4034 use the bytes after the four label pointers.",
        ),
        table(
            0x15314..0x15348,
            "US SHOP callbacks indexed at 0x801E4248, 0x801E435C, 0x801E4430 and 0x801E4504.",
        )?,
        tiles(
            data,
            0x15348..0x15360,
            2,
            "US SHOP tile lists and alignment. 0x801E49AC and 0x801E49C4 form arguments to 0x801AF390.",
        )?,
        stored(
            0x15404..0x1540c,
            "US SHOP inactive words A4120A13 and 00000000 after the 17 local ability-list pointers. Neither is a local pointer. No US address construction or pointer to these words found. The next table starts at 0x801E600C.",
        ),
        stored(
            0x1540c..0x1543c,
            "US SHOP twelve packed words selected at 0x801E5024 for the calculation calling 0x8017B2B4.",
        ),
        stored(
            0x1543c..0x15514,
            "US SHOP initialized state, counters, pointers, save data and alignment. Stores include 0x801D128C, 0x801D189C, 0x801D6D18, 0x801D6D60, 0x801D55C4 and 0x801D59F0. The slot byte at 0x801E6108 selects a digit at 0x801D71CC.",
        ),
        stored(
            0x15514..0x15544,
            "US SHOP position work and alignment. 0x801D9AE8, 0x801D9B44, 0x801D9D10 and 0x801D9D5C write transformed coordinates.",
        ),
        stored(
            0x15544..0x15644,
            "US SHOP paired 128-byte work buffers. Indexed writes at 0x801DD68C and 0x801DD6A0. 0x801DD754 and 0x801DD760 form their addresses.",
        ),
        stored(
            0x15644..0x1566c,
            "US SHOP final state and alignment. Reads and stores include 0x801DE2B0, 0x801DE2E0, 0x801DE344, 0x801DE22C, 0x801DE37C, 0x801E0168, 0x801DFBE0, 0x801DF9D4 and 0x801DFBD0.",
        ),
    ];
    if data.get(0x1509c..0x150a8)? != data.get(0x14a5c..0x14a68)?
        || data.get(0x15124..0x1512c)? != data.get(0x14f74..0x14f7c)?
        || data.get(0x1540c..0x1543c)? != data.get(0x14c50..0x14c80)?
    {
        return None;
    }
    for row in pointed_rows(data, 0x1536c, 0x153c0..0x15404)? {
        let bytes = data.get(row.clone())?;
        let end = bytes.iter().position(|&b| b == 0xff)?;
        let padding = bytes.get(end + 1..)?;
        if padding.len() > 3 || padding.iter().any(|&b| b != 0) {
            return None;
        }
    }
    ranges.push(stored(0x1536c..0x15404, "US SHOP 17 ability lists and their pointers. 0x801E4CE8 reads a pointer, 0x801E4CF0 and 0x801E4D18 walk byte IDs up to FF. 0x801E4D4C compares IDs against party records."));
    Some(ranges)
}

fn tails(data: &[u8]) -> Option<Vec<NontextRange>> {
    let mut ranges = [
        0x1f..0x20,
        0xd9..0xdc,
        0xe1..0xe4,
        0x105..0x108,
        0x1e5..0x1ec,
        0x228..0x22c,
        0x252..0x254,
        0x25a..0x25c,
        0x25e..0x260,
        0x263..0x264,
        0x28d..0x290,
        0x295..0x298,
        0x29d..0x2a0,
        0x14c19..0x14c1c,
        0x14c21..0x14c24,
        0x14c42..0x14c44,
        0x14c4d..0x14c50,
        0x14cb2..0x14cb4,
        0x14cb6..0x14cb8,
        0x14e20..0x14e24,
        0x1506d..0x15070,
        0x15075..0x15078,
        0x15121..0x15124,
        0x15365..0x15368,
        0x1536a..0x1536c,
    ]
    .into_iter()
    .map(|bytes| stored(bytes, ALIGNMENT))
    .collect::<Vec<_>>();
    for fields in [0x14c80..0x14c98, 0x14df0..0x14e08, 0x14e10..0x14e1c] {
        for start in fields.step_by(6) {
            ranges.push(stored(start + 4..start + 6, ALIGNMENT));
        }
    }
    for (start, table) in [
        (0x1480c, 0x14834..0x1485c),
        (0x14cb8, 0x14d64..0x14dc0),
        (0x14f20, 0x14f48..0x14f5c),
        (0x14f5c, 0x14f7c..0x14f8c),
        (0x14f8c, 0x14fb4..0x14fc8),
        (0x152dc, 0x152fc..0x1530c),
    ] {
        for row in pointed_rows(data, start, table)? {
            let nul = data.get(row.clone())?.iter().position(|&b| b == 0)?;
            if nul == 0 || (start == 0x1480c && (row.len() != 4 || nul != 2)) {
                return None;
            }
            let end = row.start + nul + 1;
            if end < row.end {
                ranges.push(stored(end..row.end, ALIGNMENT));
            }
        }
    }
    Some(ranges)
}

#[cfg(test)]
mod tests {
    use std::{env, fs, path::PathBuf};

    use super::super::overlay::BASE;
    use super::*;

    fn archive(name: &str) -> Vec<u8> {
        let root = PathBuf::from(env::var_os("BOF3_TEXT_CORPUS").unwrap());
        fs::read(root.join(format!("BIN/ETC/{name}.EMI"))).unwrap()
    }

    #[test]
    #[ignore = "requires BOF3_TEXT_CORPUS with both original US map-test archives"]
    fn map_tables_check_all_coordinates_labels_and_unused_columns() {
        for (file, index) in [("MTEST", 0), ("RTEST", 1)] {
            let bytes = archive(file);
            let (entry, data) = crate::lexagraph::entries(&bytes).unwrap()[index];
            let ranges = nontext(entry, data);
            assert_eq!(ranges.len(), 3);
            assert_eq!((ranges[1].offset, ranges[1].length), (4, 400));
            assert_eq!((ranges[2].offset, ranges[2].length), (404, 2000));
            assert!(map_test(&data[..2394]).is_none());
            assert!(map_test(&data[..2403]).is_none());
            let mut invalid = data.to_vec();
            for i in 0..200 {
                let start = 404 + 10 * i;
                for pos in [4 + 2 * i, 5 + 2 * i, start, start + 9] {
                    invalid[pos] = if pos == start { 0 } else { 0xff };
                    if pos == start + 9 && data[pos] != 0 {
                        invalid[pos] = 0;
                    }
                    assert!(map_test(&invalid).is_none(), "{file} area {i}, byte {pos}");
                    invalid[pos] = data[pos];
                }
            }
            invalid[404] ^= 1;
            assert!(nontext(entry, &invalid).is_empty());
        }
    }

    #[test]
    #[ignore = "requires BOF3_TEXT_CORPUS with the original US SHOP archive"]
    fn title_substitutions_use_seven_two_byte_digits_and_one_final_nul() {
        let bytes = archive("SHOP");
        let (entry, data) = crate::lexagraph::entries(&bytes).unwrap()[0];
        let ranges = nontext(entry, data);
        assert!(!ranges.is_empty());
        let protected = |i| {
            ranges
                .iter()
                .any(|r| (r.offset..r.offset + r.length).contains(&i))
        };
        assert!((0x98..0xd9).all(|i| !protected(i)));
        assert!((0xd9..0xdc).all(protected));
        let mut title = data[0x98..0xd9].to_vec();
        assert_eq!(title.windows(2).filter(|s| *s == b"%s").count(), 7);
        let pointers = data[0x14834..0x1485c].as_chunks::<4>().0;
        for (i, &word) in pointers.iter().enumerate() {
            let offset = usize::try_from(u32::from_le_bytes(word) - BASE).unwrap();
            assert_eq!(offset, 0x1480c + 4 * i);
            assert_eq!(
                &data[offset..offset + 3],
                &[0x82, 0x4f + u8::try_from(i).unwrap(), 0]
            );
            assert!((offset..offset + 3).all(|k| !protected(k)));
            assert!(protected(offset + 3));
        }
        for (i, pos) in [34, 40, 42, 46, 48, 60, 62].into_iter().enumerate() {
            assert_eq!(&title[pos..pos + 2], b"%s");
            let offset = usize::try_from(u32::from_le_bytes(pointers[i + 1]) - BASE).unwrap();
            title[pos..pos + 2].copy_from_slice(&data[offset..offset + 2]);
        }
        assert_eq!(title.iter().position(|&b| b == 0), Some(64));
        assert_eq!(&title[60..], &[0x82, 0x55, 0x82, 0x56, 0]);
        assert_eq!(&data[0xd9..0xdc], b"ept");
    }

    #[test]
    #[ignore = "requires BOF3_TEXT_CORPUS with original US GAME and SHOP archives"]
    fn original_slots_reject_bad_handlers_missing_terminators_and_changed_residue() {
        for (name, index, pointer) in [("GAME", 1, 0x104c), ("SHOP", 0, 4)] {
            let bytes = archive(name);
            let (entry, data) = crate::lexagraph::entries(&bytes).unwrap()[index];
            assert!(!nontext(entry, data).is_empty());
            assert!(nontext(entry, &data[..data.len() - 1]).is_empty());
            assert!(
                nontext(
                    Entry {
                        transfer_mode: 1,
                        ..entry
                    },
                    data
                )
                .is_empty()
            );
            let mut invalid = data.to_vec();
            invalid[pointer..pointer + 4].copy_from_slice(&BASE.to_le_bytes());
            assert!(nontext(entry, &invalid).is_empty());
            if name == "GAME" {
                assert!(game(&invalid).is_none());
                continue;
            }
            assert!(shop(&invalid).is_none());
            for pos in [
                0x145e8, 0x1480e, 0x14cbb, 0x15124, 0x15370, 0x153c0, 0x1540c,
            ] {
                invalid.copy_from_slice(data);
                invalid[pos] ^= 1;
                assert!(shop(&invalid).is_none(), "offset {pos:#x}");
            }
        }
    }
}
