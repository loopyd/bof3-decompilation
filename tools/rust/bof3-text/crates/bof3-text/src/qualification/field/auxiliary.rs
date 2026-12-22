use bof3_textures::ranges::NontextRange;

use crate::digest::sha256_hex;
use crate::models::Entry;

const CHECK_WORD: NontextRange = NontextRange {
    offset: 0,
    length: 4,
    evidence: "US AREA auxiliary load check word. SLUS 0x80162BE8 reads the matching descriptor field. The first four bytes precede the code, format or quad array.",
};

pub(super) fn objects(
    entry: Entry,
    data: &[u8],
    entries: &[(Entry, &[u8])],
) -> Option<Vec<NontextRange>> {
    let (directory, count) = match (entry.check_word, entry.offset, data.len()) {
        (0xfc, 0xce000, 5964) => (0x2740, 4),
        (0xfd, 0xc7800, 1764) => (0x3ed0, 3),
        (0xfe, 0xc3000, 1444) => (0x3e20, 2),
        (0xff, 0xd4000, 4644) => (0x3728, 3),
        (0x100, 0xc6000, 3244) => (0x3b70, 2),
        (0x101, 0xd1800, 4044) => (0x3e68, 6),
        (0x102, 0xc8800, 5884) => (0x3050, 3),
        (0x103, 0xc4800, 2804) => (0x2cd0, 1),
        (0x104, 0xc9000, 4576) => return band_effect(data),
        _ => return None,
    };
    let (script, source) = entries.get(14)?;
    if (script.index, script.transfer_mode, script.ram_ptr) != (14, 0, 0x801f_2c00) {
        return None;
    }
    let address = u32::from_le_bytes(*source.get(directory + 8..)?.first_chunk()?);
    let table = usize::try_from(address.checked_sub(script.ram_ptr)?).ok()?;
    let descriptors = source.get(..directory)?.get(table..)?.get(..count * 8)?;
    let (quads, []) = data.get(4..)?.as_chunks::<40>() else {
        return None;
    };
    let mut covered = 0;
    for mesh in descriptors.as_chunks::<8>().0 {
        let length = usize::from(mesh[0]);
        let pointer = u32::from_le_bytes(*mesh.last_chunk()?);
        let offset = usize::try_from(pointer.checked_sub(0x8011_7004)?).ok()?;
        if !(1..=127).contains(&length) || !offset.is_multiple_of(40) || offset / 40 > covered {
            return None;
        }
        covered = covered.max(offset / 40 + length);
    }
    if covered != quads.len() || quads.iter().any(|q| u16::from_le_bytes([q[0], q[1]]) >= 16) {
        return None;
    }
    Some(vec![
        CHECK_WORD,
        NontextRange {
            offset: 4,
            length: quads.len() * 40,
            evidence: "US AREA external object quads. GAME#0 0x801A6948 and 0x801A6D24 read directory +8. SLUS 0x8015ACD0 binds the mesh pointer. The union of the signed count spans covers exactly these palette, vertex, normal and UV records read at 0x8015AF10..0x8015B238.",
        },
    ])
}

fn band_effect(data: &[u8]) -> Option<Vec<NontextRange>> {
    if sha256_hex(data) != "412b91adfec968abe50f08dd5b0b0e6eef8984fd988c4a3baa57d48aafdbc06e" {
        return None;
    }
    Some(vec![
        CHECK_WORD,
        NontextRange {
            offset: 4,
            length: 0x1188,
            evidence: "US AREA049 band effect instructions, 0x80117004..0x8011818C. GAME#0 cells 0x801C7E20, 0x801C7E28, 0x801C822C and 0x801C8254, direct calls and the five local handler groups account for the complete bodies including delay slots.",
        },
        NontextRange {
            offset: 0x118c,
            length: 52,
            evidence: "US AREA049 thirteen local handler words. Calls at 0x80117030, 0x801174B8, 0x8011763C, 0x80117A5C and 0x80117C20 index groups of 2, 2, 4, 2 and 3 handlers.",
        },
        NontextRange {
            offset: 0x11c0,
            length: 32,
            evidence: "US AREA049 two coordinate pairs, flag bytes with word alignment, two four-byte rectangles and a work pointer. Indexed reads at 0x80117C78, 0x80117D00, 0x80117D24 and 0x80117EC0..0x80117F10. 0x801172F4 publishes the work pointer.",
        },
    ])
}

pub(super) fn fishing(entry: Entry, data: &[u8], entries: &[(Entry, &[u8])]) -> Vec<NontextRange> {
    let Some((caller, code)) = entries.get(4) else {
        return Vec::new();
    };
    if (entry.offset, entry.check_word, data.len()) != (0x3e800, 0x17, 0x2250)
        || (caller.index, caller.transfer_mode, caller.ram_ptr) != (4, 0, 0x801d_0c00)
        || sha256_hex(code) != "d869b1540648c3fb98fe64cb9ec62a95b4f8082a111cfd15331a102b0d7a7dd2"
        || sha256_hex(data) != "9e8a6a98911ad64ea8c22d59ee39ae551f82da004d4e1b73fca8d1ab67ea9145"
    {
        return Vec::new();
    }
    vec![
        CHECK_WORD,
        NontextRange {
            offset: 9,
            length: 3,
            evidence: "US fishing companion alignment between the terminated format at 0x800F5004 and the first instruction reached by entry 4 at 0x801E0C28. Preserve the three original nonzero bytes.",
        },
        NontextRange {
            offset: 12,
            length: 0x21e4,
            evidence: "US fishing companion instructions, 0x800F500C..0x800F71F0. Entry 4 calls 0x800F500C and 0x800F7094. Direct calls and four local dispatch groups cover all bodies and delay slots.",
        },
        NontextRange {
            offset: 0x21f0,
            length: 44,
            evidence: "US fishing companion handler words. Dispatchers at 0x800F500C, 0x800F5048, 0x800F5138 and 0x800F5BA4 index groups of 3, 2, 4 and 2 handlers.",
        },
        NontextRange {
            offset: 0x221c,
            length: 16,
            evidence: "US fishing companion preserved storage. From entry 4's selector reset, unsigned handler lookups end at 0x800F721C. Masked icon indices start at 0x800F722C. Text calls select external banks, GAME names or the format at 0x800F5004. See field.md for state transitions and assumptions.",
        },
        NontextRange {
            offset: 0x222c,
            length: 16,
            evidence: "US fishing companion item icons. SLUS 0x80165EBC masks the item class to four bits. 0x800F70D8 uses this index and passes the resulting byte to GAME#0 0x801AEA80.",
        },
        NontextRange {
            offset: 0x223c,
            length: 20,
            evidence: "US fishing companion work storage. Four word-aligned state bytes at 0x800F723C, 0x800F7240, 0x800F7244 and 0x800F7248 precede the four selectors cleared by entry 4 at 0x801DDC74..0x801DDC8C.",
        },
    ]
}
