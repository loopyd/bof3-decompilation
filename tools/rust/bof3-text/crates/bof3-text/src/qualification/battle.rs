use std::ops::Range;

use bof3_textures::ranges::NontextRange;

use crate::{digest::sha256_hex, models::Entry};

const HEADER: &str = "US battle overlay identifier. SLUS 0x801623DC compares the first word to the descriptor before 0x80162C14 copies the raw payload.";
const DISPATCH: &str = "US battle local jump and callback tables. Original indexed consumers include 0x8009BC4C, 0x8009C08C, 0x8009C9D0, 0x8009CF98, 0x800B09E0, 0x800B13A0 and 0x800B3B2C. Includes intervening word alignment.";
const ALIGNMENT: &str = "US battle inline allocation tail. The original NUL ends the label or format before the next aligned row, pointer or instruction. These bytes remain protected.";
const CURSOR: &str = "US battle panel cursor records. The address arguments at 0x800B0BE4, 0x800B0C50, 0x800B1B9C, 0x800B1BC0, 0x800B2948 and 0x800B4360 lead to the numeric record reader at 0x801AF390.";

pub(super) fn nontext(entry: Entry, data: &[u8]) -> Vec<NontextRange> {
    if entry.transfer_mode != 0
        || usize::try_from(entry.size) != Ok(data.len())
        || data.first_chunk::<4>().copied().map(u32::from_le_bytes) != Some(entry.check_word)
    {
        return Vec::new();
    }
    match (entry.ram_ptr, entry.index, entry.offset) {
        (0x8009_6800, 12, 0x47800)
        | (0x8009_6800, 15, 0x88000 | 0x88800 | 0x8a000 | 0x8b000 | 0x8e000)
            if entry.check_word == 17
                && data.len() == 133_316
                && sha256_hex(data)
                    == "77d963c56e3ba6b1619323e3007c25d70300e855ac9f4b088ddce2604f92e140" =>
        {
            shared()
        }
        (0x800c_1800, 13, 0x68800)
        | (0x800c_1800, 16, 0xa9000 | 0xa9800 | 0xab000 | 0xac000 | 0xaf000) => {
            boss(entry.check_word, data).unwrap_or_default()
        }
        _ => Vec::new(),
    }
}

fn stored(bytes: Range<usize>, evidence: &'static str) -> NontextRange {
    NontextRange {
        offset: bytes.start,
        length: bytes.len(),
        evidence,
    }
}

fn shared() -> Vec<NontextRange> {
    let mut ranges = vec![
        stored(0..4, HEADER),
        stored(4..0x204, DISPATCH),
        stored(0x208..0x228, DISPATCH),
        stored(0x22b..0x22c, ALIGNMENT),
        stored(0x232..0x234, ALIGNMENT),
        stored(0x234..0x24c, DISPATCH),
        stored(0x258..0x25c, ALIGNMENT),
        stored(0x25c..0x274, DISPATCH),
        stored(
            0x274..0x1dbb8,
            "US shared battle MIPS instructions at 0x80096A74..0x800B43B8. The first dispatcher selects 0x800B43B8[0x801462E3]. Original function starts, branch and call targets and indexed code pointers cover all words including delay slots. Ordinary call returns assumed. No path or selector safety claim.",
        ),
        stored(
            0x1dbb8..0x1dcb0,
            "US battle state pointers indexed at 0x80096A90, 0x80096B04, 0x80096F1C, 0x80097758 and the following slot dispatchers.",
        ),
        stored(
            0x1dcb0..0x1dcc8,
            "US battle panel state and signed coordinate rows read at 0x8009A814, 0x8009ACE0, 0x8009B4F8 and 0x8009B518.",
        ),
        stored(
            0x1dcc8..0x1dcf0,
            "US battle slot callback pointers at 0x8009B290, 0x8009B468 and 0x8009B980.",
        ),
        stored(
            0x1dcf0..0x1e124,
            "US battle slot offsets and action selectors. 0x8009BB24 reads the first byte row. 0x8009D3C4 and 0x8009D3F4 select a direct byte or one of four indexed byte rows. 0x8009D414 reads the resulting callback.",
        ),
        stored(
            0x1e124..0x1e19c,
            "US battle numeric damage bands and signed modifiers. Original byte and indexed halfword reads at 0x800A0CB8, 0x800A29B8, 0x800A2B20, 0x800A2DB4, 0x800A2F30, 0x800A30DC, 0x800A31A4 and 0x800A4394.",
        ),
        stored(
            0x1e19c..0x1e47c,
            "US transformation bank pointers at 0x800B499C and their halfword slot rows. Form, side and party hint select a raw supplier. Common battle 0x801E7ADC and 0x801E7AF4 read the two form-25 words.",
        ),
        stored(
            0x1e47c..0x1e4ac,
            "US battle byte costs and text identifiers. 0x800B10B8 reads a cost. 0x800B121C loads an individual ID for the lookup at 0x801502D0.",
        ),
        stored(
            0x1e4ac..0x1e54c,
            "US battle state pointer runs indexed by 0x800A46A4, 0x800A46E0, 0x800A491C, 0x800A4C24, 0x800A52E0, 0x800A59C8 and 0x800A600C.",
        ),
        stored(
            0x1e54c..0x1e8b0,
            "US gene combinations, class indices, modifiers and ability rows. Original consumers at 0x800A6CB4, 0x800A6D00, 0x800A6F4C, 0x800A72C4, 0x800A7688, 0x800A78D0 and 0x800A7CE4. 0x800A7FA4..0x800A800C copies up to eight IDs per row to work +0x70.",
        ),
        stored(
            0x1e8b0..0x1e908,
            "US battle action callbacks and byte lookup tables read at 0x800A8564, 0x800A8C84, 0x800A8DA4, 0x800AA6FC, 0x800AA744 and 0x800AB864.",
        ),
        stored(
            0x1e908..0x1e9e8,
            "US battle mode callback table. 0x800ABBF4 loads 0x801462EA and 0x800ABC08..0x800ABC14 selects the no-op or a BOSS entry point by four-byte index.",
        ),
        stored(
            0x1e9e8..0x1ea1c,
            "US encounter coordinate pairs and packed target modes. 0x800ACBD8 and 0x800ACBE4 read the halfwords. Common battle 0x801E2630..0x801E2644 extracts two bits per choice.",
        ),
        stored(
            0x1ea1c..0x1fd10,
            "US battle request lists and nullable pointers. Common battle 0x801DDF50..0x801DDFE8 indexes 0x800B6178, compares the upper halfword, stops at FFFFFFFF and passes the lower half plus 0x1000 to 0x801636A0.",
        ),
        stored(
            0x1fd10..0x203f0,
            "US battle action IDs, slot and callback pairs and four grouped byte lists. 0x800AE144 reads an ID, 0x800AE20C..0x800AE230 reads its slot, 0x800ADFF4 fetches the callback and 0x800AE28C or 0x800AE2EC selects a grouped list.",
        ),
        stored(
            0x203f0..0x2051c,
            "US battle numeric flags, work handlers, participant and coordinate tables. 0x800AEEFC and 0x800AE370 index flags and handlers. 0x800AEAF0, 0x800AF904, 0x800AFFE4, 0x800B00A4 and 0x800B0134..0x800B0174 consume the rows preceding the aligned AP label.",
        ),
        stored(0x2051f..0x20520, ALIGNMENT),
        stored(0x20520..0x20530, CURSOR),
        stored(0x20535..0x20536, ALIGNMENT),
        stored(0x2053b..0x2053c, ALIGNMENT),
        stored(0x20541..0x20544, ALIGNMENT),
        stored(0x20544..0x2055c, CURSOR),
        stored(0x20566..0x20568, ALIGNMENT),
        stored(
            0x20568..0x20584,
            "US battle panel palette and texture selectors. 0x800B1E1C, 0x800B1E54 and 0x800B1E98 read the row at 0x800B6D68. The first value scales by 16 for 0x8017A6F0.",
        ),
        stored(0x20584..0x20608, CURSOR),
        stored(
            0x20608..0x20660,
            "US battle panel callback rows indexed at 0x800B20AC, 0x800B2128, 0x800B227C, 0x800B2350 and 0x800B249C.",
        ),
        stored(
            0x206f0..0x20700,
            "US battle option selector bytes indexed by 0x800B3710 and 0x800B37F8.",
        ),
        stored(
            0x20745..0x20750,
            "US option row tail after Eqip NUL. 0x800B4348..0x800B4358 passes the word-aligned source at 0x800B6F40 to 0x8014F800. The last word retains three protected bytes after the NUL, followed by eight zeros before panel state.",
        ),
        stored(
            0x20750..0x208c4,
            "US battle panel and list work areas initialized to zero. Original reads and stores include 0x8009A7DC, 0x8009AB84, 0x800A699C, 0x800A6BE4, 0x800A4820, 0x800B1008, 0x800B1798 and the paired lists at 0x800B3BFC and 0x800B3C10.",
        ),
    ];
    for table in [0x20660, 0x2069c, 0x20700] {
        let lengths = if table == 0x2069c {
            [5, 7, 7, 6, 7]
        } else {
            [5, 7, 6, 7, 6]
        };
        for (row, length) in lengths.into_iter().enumerate() {
            let offset = table + row * 8;
            ranges.push(stored(offset + length..offset + 8, ALIGNMENT));
        }
    }
    for offset in (0x206d8..0x206f0).step_by(6) {
        ranges.push(stored(offset + 4..offset + 6, ALIGNMENT));
    }
    ranges.sort_unstable_by_key(|range| range.offset);
    ranges
}

fn dispatcher_table(code: &[u8]) -> Option<usize> {
    let (words, []) = code.as_chunks::<4>() else {
        return None;
    };
    let word = |i| words.get(i).copied().map(u32::from_le_bytes);
    if word(0)? != 0x3c02_1f80
        || word(1)? != 0x8c42_0044
        || word(4)? != 0x9042_0001
        || word(6)? != 0x0002_1080
        || word(7)? != 0x3c01_800c
        || word(8)? != 0x0022_0821
        || word(9)? >> 16 != 0x8c22
        || word(11)? != 0x0040_f809
        || word(15)? != 0x03e0_0008
        || word(16)? != 0
    {
        return None;
    }
    usize::try_from((word(9)? & 0xffff).checked_sub(0x1800)?).ok()
}

fn boss(identifier: u32, data: &[u8]) -> Option<Vec<NontextRange>> {
    let (code, handlers) = match (identifier, data.len()) {
        (0x11e, 0xa7c) => (0x20..0x97c, 0x9bc..0xa7c),
        (0x11f, 0x890) => (0x4..0x79c, 0x7bc..0x890),
        (0x120, 0xfa0) => (0x60..0xf20, 0xf40..0xfa0),
        (0x121, 0x618) => (0x20..0x578, 0x5a0..0x618),
        (0x122, 0xf80) => (0x4..0xe40, 0xe60..0xf80),
        (0x123, 0x6d8) => (0x4..0x614, 0x674..0x6d8),
        (0x124, 0xee4) => (0x1c..0xdd8, 0xe20..0xee0),
        (0x125, 0x3bc) => (0x4..0x328, 0x344..0x3bc),
        (0x126, 0x1ec) => (0x4..0x19c, 0x1b0..0x1ec),
        (0x127, 0x300) => (0x4..0x270, 0x2ac..0x300),
        (0x128, 0x15d4) => (0x4c..0x1438, 0x14ac..0x15c4),
        (0x129, 0x568) => (0x1c..0x4b0, 0x4d8..0x568),
        (0x12a, 0x380) => (0x4..0x318, 0x32c..0x380),
        (0x12b, 0x2ac) => (0x4..0x240, 0x270..0x2ac),
        (0x12c, 0x3d0) => (0x4..0x344, 0x358..0x3d0),
        (0x12d, 0x1abc) => (0x50..0x1974, 0x199c..0x1aa8),
        (0x12e, 0x9c8) => (0x4..0x940, 0x954..0x9c8),
        (0x12f, 0x1f8) => (0x4..0x1a8, 0x1bc..0x1f8),
        (0x130, 0x354) => (0x4..0x2b4, 0x2dc..0x354),
        (0x131, 0x320) => (0x4..0x2b8, 0x2cc..0x320),
        (0x132, 0x494) => (0x4..0x42c, 0x440..0x494),
        (0x133, 0xfd8) => (0x4..0xf44, 0xf5c..0xfd8),
        (0x134, 0xf7c) => (0x1c..0xeb8, 0xecc..0xf78),
        (0x135, 0x5e0) => (0x1c..0x504, 0x52c..0x5e0),
        (0x136, 0x8c0) => (0x10..0x820, 0x834..0x8c0),
        (0x137, 0x1e0) => (0x4..0x190, 0x1a4..0x1e0),
        (0x138, 0x49c) => (0x4..0x410, 0x424..0x49c),
        (0x139, 0x3a8) => (0x4..0x31c, 0x330..0x3a8),
        (0x13a, 0x1e0) => (0x4..0x190, 0x1a4..0x1e0),
        (0x13b, 0x3a8) => (0x4..0x31c, 0x330..0x3a8),
        (0x13c, 0x388) => (0x10..0x334, 0x34c..0x388),
        (0x13d, 0x608) => (0x14..0x5b0, 0x5c4..0x608),
        (0x13e, 0x7a8) => (0x10..0x73c, 0x750..0x7a8),
        (0x13f, 0x8cc) => (0x38..0x878, 0x890..0x8cc),
        (0x140, 0x1e14) => (0x64..0x1cd4, 0x1d6c..0x1e14),
        _ => return None,
    };
    let instructions = data.get(code.clone())?;
    let (row_operand, opcode) = match identifier {
        0x122 => (0x208, 0x9027_1800),
        0x123 => (0x4c, 0x2442_1800),
        0x128 => (0xa8, 0x2442_1800),
        0x12a => (0x58, 0x2442_1800),
        0x12b => (0x88, 0x2442_1800),
        0x140 => (0x1b90, 0x8424_1800),
        _ => (0x54, 0x2442_1800),
    };
    if dispatcher_table(instructions)? != handlers.start
        || instructions.get(row_operand..row_operand + 4)?
            != (opcode + u32::try_from(code.end).ok()?).to_le_bytes()
        || data.get(code.end - 8..code.end - 4)? != 0x03e0_0008_u32.to_le_bytes()
    {
        return None;
    }
    let local = |word: u32| {
        word.is_multiple_of(4)
            && word
                .checked_sub(0x800c_1800)
                .and_then(|offset| usize::try_from(offset).ok())
                .is_some_and(|offset| code.contains(&offset))
    };
    let mut ranges = vec![stored(0..4, HEADER)];
    let leading = match identifier {
        0x12d => 4..0x4c,
        0x140 => {
            ranges.push(stored(4..0x4c, "US BOSS055 12-byte numeric templates accessed at 0x800C27FC, 0x800C295C, 0x800C2ABC, 0x800C2BAC, 0x800C2D38 and 0x800C2ED8."));
            ranges.push(stored(
                0x58..0x64,
                "US BOSS055 numeric template passed at 0x800C3068 and 0x800C3148.",
            ));
            0x4c..0x58
        }
        _ => 4..code.start,
    };
    if !leading.is_empty() {
        for (index, &word) in data
            .get(leading.clone())?
            .as_chunks::<4>()
            .0
            .iter()
            .enumerate()
        {
            let value = u32::from_le_bytes(word);
            if identifier == 0x120 && matches!(index, 7 | 15) {
                if value != 0 {
                    return None;
                }
            } else if !local(value) {
                return None;
            }
        }
        ranges.push(stored(leading, "US BOSS local case labels and work dispatcher pointers preceding the code. Each target is a word in this overlay's instruction region. BOSS004 aligns three seven-word runs with a zero word between runs."));
    }
    for &word in data.get(handlers.clone())?.as_chunks::<4>().0 {
        let target = u32::from_le_bytes(word);
        if !local(target)
            && !matches!(
                target,
                0x801e_35d8
                    | 0x801e_3638
                    | 0x801e_3980
                    | 0x801e_3a00
                    | 0x801e_3b68
                    | 0x801e_3bac
                    | 0x801e_3bd0
                    | 0x801e_4490
                    | 0x801e_4928
                    | 0x801e_4ae8
                    | 0x801e_4d8c
                    | 0x801e_4f64
                    | 0x801e_51dc
                    | 0x801e_5288
                    | 0x801e_52e8
            )
        {
            return None;
        }
    }
    let rows = code.end..handlers.start;
    let tail = handlers.end..data.len();
    ranges.push(stored(code, "US BOSS MIPS code. BATTLE 0x800ABC08 selects the overlay entry through 0x800B5108. Per-payload branch, call and state-table walks include the return delay slots. Storage only, no dynamic invocation claim."));
    ranges.push(stored(rows, if identifier == 0x140 {
        "US BOSS055 coordinate halfwords at 0x800C34D4 read at 0x800C33F4 and 0x800C3434. State rows, packed records and pointers at 0x800C34F0, 0x800C34FC and 0x800C352C used at 0x800C18BC, 0x800C18E0 and 0x800C1930."
    } else {
        "US BOSS numeric state rows after the final return delay slot. The overlay's local state initializers publish the row addresses and work step parameters before the first indexed handler word."
    }));
    ranges.push(stored(handlers, "US BOSS word-indexed state handlers. The initial dispatcher reads work byte +1 through 0x1F800044 and fetches the pointer at instruction offset +0x24. Targets resolve into this overlay or common battle code loaded at 0x801D0C00."));
    match identifier {
        0x12d => {
            ranges.push(stored(0x1ab3..0x1ab4, ALIGNMENT));
            ranges.push(stored(0x1ab4..0x1abc, "US BOSS025 and BOSS027 zero-initialized counters. 0x800C21E8 and 0x800C21F4 store bytes at 0x800C32B4 and 0x800C32B8, read at 0x800C263C and 0x800C2644."));
        }
        0x124 => ranges.push(stored(tail, "US BOSS013 state byte at 0x800C26E0 with word alignment. Read at 0x800C1EC0 and written at 0x800C1ED4.")),
        0x128 => ranges.push(stored(tail, "US BOSS018, BOSS019 and BOSS020 packed parameters at 0x800C2DC4, 0x800C2DC5 and 0x800C2DC8. Readers at 0x800C29F8, 0x800C29E0 and 0x800C29C8.")),
        0x134 => ranges.push(stored(tail, "US BOSS034 state byte at 0x800C2778 with word alignment. Written at 0x800C1EE0 and read at 0x800C1F94.")),
        _ => {}
    }
    ranges.sort_unstable_by_key(|range| range.offset);
    Some(ranges)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn dispatcher_requires_the_work_byte_and_local_pointer_base() {
        let mut bytes: Vec<_> = [
            0x3c02_1f80_u32,
            0x8c42_0044,
            0x27bd_ffe8,
            0xafbf_0010,
            0x9042_0001,
            0,
            0x0002_1080,
            0x3c01_800c,
            0x0022_0821,
            0x8c22_319c,
            0,
            0x0040_f809,
            0,
            0x8fbf_0010,
            0x27bd_0018,
            0x03e0_0008,
            0,
        ]
        .into_iter()
        .flat_map(u32::to_le_bytes)
        .collect();
        assert_eq!(dispatcher_table(&bytes), Some(0x199c));
        assert_eq!(dispatcher_table(&bytes[..64]), None);
        bytes[16] = 2;
        assert_eq!(dispatcher_table(&bytes), None);
        bytes[16] = 1;
        bytes[37] = 0x17;
        assert_eq!(dispatcher_table(&bytes), None);
    }

    #[test]
    fn shared_roles_leave_labels_formats_and_their_pointers_to_inline() {
        let mut roles = vec![false; 133_316];
        for range in shared() {
            let covered = &mut roles[range.offset..range.offset + range.length];
            assert!(!covered.is_empty() && !covered.iter().any(|&value| value));
            covered.fill(true);
        }
        for field in [
            0x204..0x208,
            0x228..0x22b,
            0x22c..0x232,
            0x24c..0x258,
            0x2051c..0x2051f,
            0x20688..0x2069c,
            0x206c4..0x206d8,
            0x20728..0x20745,
        ] {
            assert!(roles[field].iter().all(|&covered| !covered));
        }
        for row in (0x206d8..0x206f0).step_by(6) {
            assert_eq!(
                &roles[row..row + 6],
                &[false, false, false, false, true, true]
            );
        }
        assert!(roles[0x20745..].iter().all(|&covered| covered));
    }
}
