use bof3_textures::ranges::NontextRange;

use super::overlay::{self, HEADER, accepts, stored};
use crate::digest::sha256_hex;
use crate::models::Entry;

const BASE: usize = overlay::BASE as usize;
const US_BATTLE_MENU: &str = "f25ef137618bc024a6aec98c2c4d9a571c6f23884762fb4567406e6552b383c1";
const HANDLERS: &str = "US battle menu word tables. Indexed calls dispatch local, shared battle, boss and effect handlers. JR sites 0x801D5054, 0x801DF214 and 0x801E5D54 select bounded local switch targets. See battle-menu.md for the reader and selector of each run.";

fn span(start: usize, end: usize, evidence: &'static str) -> NontextRange {
    stored(start - BASE..end - BASE, evidence)
}

pub(super) fn nontext(entry: Entry, data: &[u8]) -> Vec<NontextRange> {
    if !accepts(entry, data)
        || (entry.check_word, data.len()) != (0x10, 118_224)
        || !matches!(
            (entry.index, entry.offset),
            (0, 0x800) | (3, 0x41000 | 0x41800 | 0x43000 | 0x44000 | 0x47000)
        )
        || sha256_hex(data) != US_BATTLE_MENU
        || !tables_match(data)
    {
        return Vec::new();
    }
    let mut ranges = vec![
        stored(0..4, HEADER),
        span(
            0x801d_0c64,
            0x801d_0c6c,
            "US battle menu seven numeric bytes copied by 0x801D7D48..0x801D7D74 and one alignment byte.",
        ),
        span(
            0x801d_0c6e,
            0x801d_0c70,
            "US battle menu zero alignment after the slash format at 0x801D0C6C. Formatter call 0x801D90F8.",
        ),
        span(
            0x801d_0c72,
            0x801d_0c74,
            "US battle menu zero alignment after the digit separator at 0x801D0C70. Formatter call 0x801D9524.",
        ),
        span(
            0x801d_0c7c,
            0x801d_0c84,
            "US battle menu eight numeric parameters copied to the stack by 0x801DC070..0x801DC090.",
        ),
        span(
            0x801d_0c98,
            0x801d_0ca0,
            "US battle menu six event indices copied by 0x801DEAF0..0x801DEB10 and two alignment bytes.",
        ),
        span(
            0x801d_0cb8,
            0x801d_0cc0,
            "US battle menu eight numeric masks copied by 0x801E533C..0x801E535C.",
        ),
        span(0x801d_1014, 0x801d_ec28, INSTRUCTIONS),
        span(
            0x801d_ec28,
            0x801d_ece0,
            "US battle menu original field-centering instructions. The complete routine scans a bounded argument string, emits 0xFF fill and copies bytes through the return-delay terminator store. No local string or identified caller.",
        ),
        span(0x801d_ece0, 0x801e_abb8, INSTRUCTIONS),
        span(
            0x801e_abcc,
            0x801e_abd8,
            "US battle menu six controller masks. 0x801D2138..0x801D2248 tests indexed halfwords in descending order.",
        ),
        span(
            0x801e_ac58,
            0x801e_ac98,
            "US battle menu two 32-byte result-mode tables. 0x801D387C and 0x801D38AC use numeric byte lookups.",
        ),
        span(
            0x801e_ad30,
            0x801e_ae50,
            "US battle menu nine groups of four drawing records. 0x801D9B00..0x801D9BA8 reads eight halfword fields of each pair.",
        ),
        span(
            0x801e_ae50,
            0x801e_aeb0,
            "US battle menu geometry, icon offsets and panel coordinates. 0x801D9A34, 0x801D9CD4 and 0x801D9E1C select halfword pairs. 0x801D2428, 0x801D7AD8 and 0x801E9A20 use the byte fields.",
        ),
        span(
            0x801e_aee8,
            0x801e_af20,
            "US battle menu coordinates after seven command labels. 0x801D84D8 and 0x801D84FC use the same eight-byte stride as the labels.",
        ),
        span(
            0x801e_af20,
            0x801e_af27,
            "US battle menu preserved seven-byte interval. Neither the preceding seven coordinate records nor the unsigned lookup at 0x801D934C selects these bytes. No local text source. Purpose unknown.",
        ),
        span(
            0x801e_af27,
            0x801e_af2c,
            "US battle menu byte position lookup at 0x801D934C. Its trailing four bytes recur at 0x801EB4C0.",
        ),
        span(
            0x801e_af2c,
            0x801e_b000,
            "US battle menu sprite and numeric parameter tables. Readers include 0x801DA214, 0x801DAD3C, 0x801DADB8, 0x801DB440, 0x801DCBF0, 0x801DCDC4, 0x801DCE94, 0x801DD864, 0x801DDD78 and 0x801DDDA0.",
        ),
        span(0x801e_b013, 0x801e_b01a, GLYPH_FILL),
        span(0x801e_b02d, 0x801e_b034, GLYPH_FILL),
        span(
            0x801e_b09c,
            0x801e_b120,
            "US battle menu ten halfword selectors and two signed coordinate-pair arrays. See 0x801DEBD0, 0x801D1990, 0x801D1A0C, 0x801E8E88 and 0x801E8EC4.",
        ),
        span(
            0x801e_b18c,
            0x801e_b1b4,
            "US battle menu paired action byte lookups at 0x801DF954, 0x801DF974, 0x801DF994 and 0x801DF9C0.",
        ),
        span(
            0x801e_b230,
            0x801e_b258,
            "US battle menu paired action byte lookups at 0x801E17E8 and 0x801E1808.",
        ),
        span(
            0x801e_b288,
            0x801e_b294,
            "US battle menu indexed action sequence and alignment. 0x801E321C materializes the table before dispatch.",
        ),
        span(
            0x801e_b394,
            0x801e_b3b0,
            "US battle menu numeric action parameters at 0x801E2E8C, 0x801E2F1C, 0x801E2F94 and 0x801E3028.",
        ),
        span(
            0x801e_b484,
            0x801e_b494,
            "US battle menu preserved byte pattern. The nonzero slots coincide with the three non-FF animation requests. No local text source or known reader of the pattern.",
        ),
        span(
            0x801e_b494,
            0x801e_b4c8,
            "US battle menu animation requests, frame lookups, positions and alignment. See 0x801E6E8C, 0x801E6F64, 0x801E70CC, 0x801E67F8, 0x801E68AC and 0x801E7C9C.",
        ),
        span(
            0x801e_b4c8,
            0x801e_b4f0,
            "US battle menu cleared work parameters and active pointers written by 0x801E7D9C..0x801E7E3C, 0x801D1DF4, 0x801DE4B0, 0x801E58B4 and 0x801E21E8.",
        ),
        span(
            0x801e_b4f0,
            0x801e_b630,
            "US battle menu cleared message, ranking and UI ring records. 0x801DE560 allocates eight 12-byte slots, 0x801DAC24 writes ranking fields and 0x801DE8C0 appends to the sixteen-entry ring.",
        ),
        span(
            0x801e_b630,
            0x801e_bef0,
            "US battle menu eight cleared 0x118-byte enemy records. 0x801E2198..0x801E2264 traverses the pool. BATTLE entry 15 at 0x800AC270 writes names from the AREA templates into runtime storage.",
        ),
        span(
            0x801e_bef0,
            0x801e_bf20,
            "US battle menu cleared status words, ring head and work pointers. See 0x800A4464, 0x801D1844 and 0x801D12B8.",
        ),
        span(
            0x801e_bf20,
            0x801e_c2e0,
            "US battle menu cleared party work copies. 0x801E7E54..0x801E7EB0 scales by 0x140 and copies the selected record.",
        ),
        span(
            0x801e_c2e0,
            0x801e_c330,
            "US battle menu cleared queued-work pointer, flags, counters and ring tail. See 0x801E58A4, 0x801D2D74 and 0x801DE920.",
        ),
        span(
            0x801e_c330,
            0x801e_d9b0,
            "US battle menu forty-eight cleared queue records. 0x801E5874..0x801E58E8 advances by 0x78 and 0x801E590C allocates in the same pool.",
        ),
        span(
            0x801e_d9b0,
            0x801e_d9d0,
            "US battle menu eight cleared four-byte rule results. 0x8009CC50 bounds the index. 0x8009CC70 and 0x8009CC90 write the byte and halfword read at 0x801D295C and 0x801D29C0.",
        ),
    ];
    ranges.extend(DISPATCH.map(|(start, end)| span(start, end, HANDLERS)));
    ranges.sort_unstable_by_key(|range| range.offset);
    ranges
}

const INSTRUCTIONS: &str = "US battle menu executable section. MIPS words, direct targets, three bounded switches and delay slots checked against the original US payload. See battle-menu.md for entry routes and limits. No execution or indirect-call safety claim.";
const GLYPH_FILL: &str = "US battle menu unused trailing bytes of a 13-byte glyph row. 0x801DE94C scales by thirteen. The five encoded bytes and NUL stay in the inline allocation.";

const DISPATCH: [(usize, usize); 12] = [
    (0x801d_0c04, 0x801d_0c64),
    (0x801d_0c84, 0x801d_0c98),
    (0x801d_0ca0, 0x801d_0cb8),
    (0x801d_0cc0, 0x801d_1014),
    (0x801e_abb8, 0x801e_abcc),
    (0x801e_abd8, 0x801e_ac58),
    (0x801e_ac98, 0x801e_ad30),
    (0x801e_b120, 0x801e_b18c),
    (0x801e_b1b4, 0x801e_b230),
    (0x801e_b258, 0x801e_b288),
    (0x801e_b294, 0x801e_b394),
    (0x801e_b3b0, 0x801e_b484),
];

fn tables_match(data: &[u8]) -> bool {
    let bytes = |start: usize, end: usize| &data[start - BASE..end - BASE];
    for (start, end) in DISPATCH {
        for (i, word) in bytes(start, end).as_chunks::<4>().0.iter().enumerate() {
            let address = u32::from_le_bytes(*word);
            let cell = start + 4 * i;
            let valid = match cell {
                0x801d_0f08 | 0x801e_b298 | 0x801e_b3e0 => address == 0,
                0x801d_0cf0 | 0x801d_0e90 | 0x801d_0edc..0x801d_0ef4 => {
                    (0x800c_1804..=0x800c_2ff4).contains(&address)
                }
                0x801e_b29c..0x801e_b394 => (0x800c_1804..=0x800c_1eb0).contains(&address),
                0x801d_0cc8
                | 0x801d_0cf4
                | 0x801d_0cf8
                | 0x801d_0d04..0x801d_0d14
                | 0x801d_0d18
                | 0x801d_0d24
                | 0x801d_0e28
                | 0x801d_0e3c
                | 0x801e_abe4..0x801e_abf4
                | 0x801e_abfc..0x801e_ac04 => (0x8009_6800..0x800b_70c4).contains(&address),
                0x801d_0d20
                | 0x801d_0d28..0x801d_0e28
                | 0x801d_0e2c..0x801d_0e3c
                | 0x801d_0e40..0x801d_0e90
                | 0x801d_0e94..0x801d_0ed4
                | 0x801d_0ed8
                | 0x801e_acfc
                | 0x801e_ad08 => (0x801e_ec04..=0x801f_0250).contains(&address),
                _ => (0x801d_1014..0x801e_abb8).contains(&address),
            };
            if !valid || !address.is_multiple_of(4) {
                return false;
            }
        }
    }
    let masks = bytes(0x801e_b484, 0x801e_b494);
    let requests = bytes(0x801e_b494, 0x801e_b4a4);
    let selectors = bytes(0x801e_b09c, 0x801e_b0b0).as_chunks::<2>().0;
    let labels = bytes(0x801e_b000, 0x801e_b09c).as_chunks::<13>().0;
    masks
        .iter()
        .zip(requests)
        .all(|(&mask, &request)| matches!((mask, request), (0, 0xff) | (15, 3..=5)))
        && bytes(0x801e_b4c8, 0x801e_d9d0)
            .iter()
            .all(|&byte| byte == 0)
        && bytes(0x801e_af28, 0x801e_af2c) == bytes(0x801e_b4c0, 0x801e_b4c4)
        && selectors.iter().copied().map(u16::from_le_bytes).eq(25..35)
        && labels
            .iter()
            .enumerate()
            .all(|(index, row)| row[12] == 0 && (!matches!(index, 1 | 3) || row[5..] == [0; 8]))
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::{env, fs, path::PathBuf};

    #[test]
    #[ignore = "requires BOF3_TEXT_CORPUS with the original US BATTLE archive"]
    fn a_switch_target_in_a_command_label_is_rejected() {
        let root = PathBuf::from(env::var_os("BOF3_TEXT_CORPUS").unwrap());
        let archive = fs::read(root.join("BIN/BATTLE/BATTLE.EMI")).unwrap();
        let (entry, data) = crate::lexagraph::entries(&archive).unwrap()[3];
        assert!(!nontext(entry, data).is_empty());
        let mut invalid = data.to_vec();
        invalid[0x2c..0x30].copy_from_slice(&0x801e_aeb0u32.to_le_bytes());
        assert!(!tables_match(&invalid));
        assert!(nontext(entry, &invalid).is_empty());
    }
}
