use std::ops::Range;

use bof3_textures::ranges::NontextRange;

use super::overlay::{HEADER, accepts, callbacks, stored};
use crate::digest::sha256_hex;
use crate::models::Entry;

const BATE: &str = "77699caafb66c8606751dc5661c63f2043a289fb53142d33288024fe0dd4798a";
const SHISU: &str = "cd89c9286505210f10a180a7246efcca6a35442f8ff8171021e81fca032132e2";
const SISYOU: &str = "42accff83b45c5ef99947f70a6c968fdf2a2a4afd0abdc3fca8874db20ecc8af";
const FILL: &str = "US ETC fixed record or alignment bytes after an inline text allocation. Preserve the original bytes, including nonzero fill. See minigames.md.";
const CALLBACKS: &str = "US ETC local callback words. BATE 0x801D0DB8, SHISU 0x801D0D9C and SISYOU 0x801D25F4 dispatch the first group in each image. See minigames.md for group readers.";
const FRAMES: &str = "US ETC panel lists. GAME entry 0 at 0x801AF408..0x801AF468 reads three-byte position and tile commands through the final FF tile. Lists align to four bytes.";
const SHARED_CODE: &str = "US BATE and SHISU common menu routines. All 6,087 original MIPS words agree after local code, table and work-address relocation. Branches, non-call jumps, two bounded switches and return delays stay inside the corresponding bodies. Some helpers lack known callers.";
const ICONS: &str = "US ETC panel icon indices. Six byte lookups and two alignment bytes. See BATE 0x801D1988, 0x801D3134 and 0x801D5AB0, or SHISU 0x801D40DC and 0x801D6A58.";
const DESCRIPTORS: &str = "US ETC twelve four-byte sprite descriptors. BATE 0x801D3540, SHISU 0x801D44E8 and SISYOU 0x801D2408 select the same layout.";
const FORMATION: &str = "US BATE or SHISU three signed coordinate pairs after the counted label. BATE 0x801D3E24 and SHISU 0x801D4DCC copy ten 20-byte records. BATE 0x801D4234 and 0x801D4244 read the pairs.";

pub(super) fn nontext(entry: Entry, data: &[u8]) -> Vec<NontextRange> {
    if (entry.index, entry.offset) != (0, 0x800) || !accepts(entry, data) {
        return Vec::new();
    }
    match (entry.check_word, data.len()) {
        (0x14, 33_864) if sha256_hex(data) == BATE => bate(data),
        (0x15, 38_196) if sha256_hex(data) == SHISU => shisu(data),
        (0x1f, 13_963) if sha256_hex(data) == SISYOU => sisyou(data),
        _ => None,
    }
    .unwrap_or_default()
}

fn extent(start: usize, end: usize) -> Range<usize> {
    start - 0xc00..end - 0xc00
}

fn bytes(data: &[u8], start: usize, end: usize) -> &[u8] {
    &data[extent(start, end)]
}

fn span(start: usize, end: usize, evidence: &'static str) -> NontextRange {
    stored(extent(start, end), evidence)
}

fn bate(data: &[u8]) -> Option<Vec<NontextRange>> {
    if !bytes(data, 0x8ecc, 0x8f18).iter().all(|&x| x == 0) {
        return None;
    }
    let handlers =
        |start, end| callbacks(data, &extent(0xd9c, 0x27c4), extent(start, end), CALLBACKS);
    let mut ranges = vec![
        stored(0..4, HEADER),
        span(0xc0a, 0xc0c, FILL),
        span(0xc11, 0xc14, FILL),
        span(
            0xd9c,
            0x27c4,
            "US BATE training routines. GAME entry 0 calls 0x801D0D9C at 0x801993F8. Original instructions, conditional branches, callback bodies and control-transfer delay slots checked. See minigames.md.",
        ),
        handlers(0x86e0, 0x86f0)?,
        span(0x86f6, 0x86f8, FILL),
        span(0x86fd, 0x8700, FILL),
        handlers(0x8700, 0x8728)?,
        span(0x872d, 0x8730, FILL),
        span(0x8735, 0x8738, FILL),
        span(0x8742, 0x8744, FILL),
        span(0x8754, 0x875c, ICONS),
        span(
            0x875c,
            0x8764,
            "US BATE six byte parameters read by 0x801D1F1C and 0x801D1F38, then two alignment bytes.",
        ),
        handlers(0x8764, 0x8778)?,
        span(
            0x8778,
            0x8780,
            "US BATE six byte increments at 0x801D21E4 and two alignment bytes.",
        ),
        span(
            0x8ecc,
            0x8f18,
            "US BATE cleared stat comparisons, selectors, limits and counters. See 0x801D18AC, 0x801D1EE4, 0x801D21D4 and 0x801D2604..0x801D265C.",
        ),
    ];
    menu(data, &mut ranges, 0xc50, 0x27c4, 0x8780, 0x8f18)?;
    Some(ranges)
}

fn shisu(data: &[u8]) -> Option<Vec<NontextRange>> {
    let factors = bytes(data, 0x9688, 0x96dc).as_chunks::<4>().0;
    if !factors
        .windows(2)
        .all(|p| u32::from_le_bytes(p[0]) < u32::from_le_bytes(p[1]))
        || !bytes(data, 0x9ef0, 0x9ef8).iter().all(|&x| x == 0)
        || !bytes(data, 0xa028, 0xa134).iter().all(|&x| x == 0)
    {
        return None;
    }
    let mut ranges = vec![
        stored(0..4, HEADER),
        span(
            0xd80,
            0x376c,
            "US SHISU preparation routines. GAME entry 0 calls 0x801D0D80 at 0x80199420. Original instructions, conditional branches, callback bodies and control-transfer delay slots checked. See minigames.md.",
        ),
        span(
            0x9688,
            0x96dc,
            "US SHISU twenty-one increasing scale words. 0x801D29CC and 0x801D2B10 load indexed factors. 0x801D29AC checks the first upper bound.",
        ),
        callbacks(
            data,
            &extent(0xd80, 0x376c),
            extent(0x96dc, 0x9780),
            CALLBACKS,
        )?,
        span(0x9780, 0x9798, FRAMES),
        span(
            0x9798,
            0x979c,
            "US SHISU four ingredient IDs. Unsigned loop at 0x801D33C8..0x801D34E8 selects one for GAME entry 0 at 0x801AF800.",
        ),
        span(0x97a2, 0x97a4, FILL),
        span(
            0x9ef0,
            0x9ef8,
            "US SHISU two color triples and alignment in cleared work storage. 0x801D19E4..0x801D1A0C and 0x801D1A3C..0x801D1AD8 write and read the six channels.",
        ),
        span(
            0xa028,
            0xa134,
            "US SHISU cleared quantities, state bytes and paired work fields 0x78 bytes apart. See 0x801D0DD0..0x801D0E10, 0x801D1F18..0x801D22FC and 0x801D27FC..0x801D2950.",
        ),
    ];
    panel_lists(bytes(data, 0x9780, 0x9798), 2)?;
    menu(data, &mut ranges, 0xc34, 0x376c, 0x97a4, 0x9ef8)?;
    Some(ranges)
}

fn sisyou(data: &[u8]) -> Option<Vec<NontextRange>> {
    if !bytes(data, 0x4270, 0x4281)
        .iter()
        .all(|&x| matches!(x, 0xff | 3 | 6))
        || !bytes(data, 0x4281, 0x428b).iter().all(|&x| x == 0)
    {
        return None;
    }
    for row in bytes(data, 0x4088, 0x4154).as_chunks::<12>().0 {
        let pairs = row.as_chunks::<2>().0;
        let active = pairs.iter().position(|&pair| pair == [99, 255])?;
        if active == 0
            || !pairs[..active]
                .windows(2)
                .all(|pair| pair[0][0] < pair[1][0])
            || pairs[active..].iter().any(|&pair| pair != [99, 255])
        {
            return None;
        }
    }
    panel_lists(bytes(data, 0x3f58, 0x4038), 4)?;
    Some(vec![
        stored(0..4, HEADER),
        span(
            0xc18,
            0x3f58,
            "US SISYOU master menu instructions. GAME entry 0 calls 0x801D0C18 and 0x801D25D8. Direct calls and six handler groups account for all 46 routines including delay slots. See minigames.md.",
        ),
        span(0x3f58, 0x4038, FRAMES),
        span(0x404d, 0x4050, FILL),
        span(0x4055, 0x4058, FILL),
        span(0x4058, 0x4088, DESCRIPTORS),
        span(
            0x4088,
            0x4154,
            "US SISYOU seventeen master skill lists. 0x801D3C50..0x801D3C8C loads a threshold and an ID from six two-byte slots at stride twelve. Vacancies contain 63 FF.",
        ),
        span(
            0x4154,
            0x41bc,
            "US SISYOU six stat adjustments per master with two alignment bytes. 0x801D2E60..0x801D3054 scales by six and transfers each byte.",
        ),
        span(
            0x41bc,
            0x41e0,
            "US SISYOU seventeen dialogue base halfwords and alignment. 0x801D26FC loads the master-indexed halfword for 0x80150224. The text is external.",
        ),
        callbacks(
            data,
            &extent(0xc18, 0x3f58),
            extent(0x41e0, 0x4270),
            CALLBACKS,
        )?,
        span(
            0x4270,
            0x4284,
            "US SISYOU seventeen selectors and alignment. 0x801D3EF4 loads a byte and 0x801D3F30 stores it only if different from FF.",
        ),
        span(
            0x4284,
            0x428b,
            "US SISYOU seven cleared state bytes. 0x801D0C18..0x801D0C3C initializes five. 0x801D0DA4 and 0x801D0EB0 access the remaining pair.",
        ),
    ])
}

fn menu(
    data: &[u8],
    ranges: &mut Vec<NontextRange>,
    formations: usize,
    code: usize,
    frames: usize,
    work: usize,
) -> Option<()> {
    let first = formations + 0xd8;
    let second = formations + 0x118;
    if bytes(data, formations + 0xc8, formations + 0xcb) != [0, 1, 2]
        || !bytes(data, work, work + 0x130).iter().all(|&x| x == 0)
    {
        return None;
    }
    ranges.push(span(formations - 15, formations - 12, FILL));
    for i in 0..10 {
        let row = formations + 20 * i;
        let coords = bytes(data, row + 8, row + 20);
        if coords
            .as_chunks::<2>()
            .0
            .iter()
            .copied()
            .map(i16::from_le_bytes)
            .any(|value| !matches!(value, -12 | -8 | -4 | 0 | 4 | 8 | 12))
        {
            return None;
        }
        ranges.push(span(row + 8, row + 20, FORMATION));
    }
    let fixed = [
        span(
            formations + 0xc8,
            formations + 0xcc,
            "US BATE and SHISU three formation selectors and alignment. BATE 0x801D3F1C or SHISU 0x801D4EC4 copies the three bytes.",
        ),
        span(formations + 0xd1, first, FILL),
        callbacks(
            data,
            &extent(code + 0x3814, code + 0x3830),
            extent(first, first + 52),
            "US BATE and SHISU thirteen local switch addresses. BATE 0x801D5FA4 or SHISU 0x801D6F4C bounds the index before JR.",
        )?,
        span(second - 4, second, FILL),
        callbacks(
            data,
            &extent(code + 0x5360, code + 0x5374),
            extent(second, second + 24),
            "US BATE and SHISU six local switch addresses. BATE 0x801D7B00 or SHISU 0x801D8AA8 bounds the index before JR.",
        )?,
        span(formations + 0x13e, formations + 0x140, FILL),
        span(formations + 0x146, formations + 0x148, FILL),
        span(formations + 0x14a, formations + 0x14c, FILL),
        span(code, code + 0x5f1c, SHARED_CODE),
        span(
            work,
            work + 0x30,
            "US BATE or SHISU cleared formation coordinates and work storage. BATE 0x801D4040..0x801D4458 and SHISU 0x801D4FE8..0x801D5400 use the position words.",
        ),
        span(
            work + 0x30,
            work + 0x130,
            "US BATE or SHISU two cleared 128-byte arrays. BATE 0x801D7BE4..0x801D7C38 and SHISU 0x801D8B8C..0x801D8BE0 write entries then clear the tail.",
        ),
    ];
    ranges.extend(fixed);
    panels(data, ranges, frames)?;
    ranges.sort_unstable_by_key(|range| range.offset);
    Some(())
}

fn panels(data: &[u8], ranges: &mut Vec<NontextRange>, frames: usize) -> Option<()> {
    panel_lists(bytes(data, frames, frames + 0x398), 23)?;
    ranges.push(span(frames, frames + 0x398, FRAMES));
    let shift = frames - 0x8780;
    let field = |start, end, evidence| span(start + shift, end + shift, evidence);
    let fixed = [
        field(0x8b1d, 0x8b20, FILL),
        field(0x8b25, 0x8b28, FILL),
        field(0x8b38, 0x8b40, ICONS),
        field(0x8b46, 0x8b48, FILL),
        field(0x8b51, 0x8b54, FILL),
        field(0x8b54, 0x8b84, DESCRIPTORS),
        field(
            0x8b9c,
            0x8bbc,
            "US BATE and SHISU formation offsets and panel positions. BATE 0x801D4008, 0x801D4020, 0x801D4920 and 0x801D4AEC use indexed words and constants.",
        ),
        field(
            0x8cc4,
            0x8cf4,
            "US BATE and SHISU command groups. Nine records each hold a count and up to four pointer indices. 0x801D4D1C and 0x801D5CC4 load the count for the requested group.",
        ),
        field(0x8d0c, 0x8d14, ICONS),
        field(0x8d26, 0x8d28, FILL),
        field(
            0x8d28,
            0x8e24,
            "US BATE and SHISU background strips. BATE 0x801D6354..0x801D6434 or SHISU 0x801D72FC..0x801D73DC selects two 240-pixel columns per variant from rectangle and index tables.",
        ),
    ];
    ranges.extend(fixed);
    for (start, count) in [(0x8b84, 4), (0x8cf4, 4), (0x8d14, 3)] {
        for row in 0..count {
            let at = start + 6 * row;
            ranges.push(field(at + 4, at + 6, FILL));
        }
    }
    for row in bytes(data, 0x8cc4 + shift, 0x8cf1 + shift)
        .as_chunks::<5>()
        .0
    {
        let (&count, indices) = row.split_first()?;
        let (used, vacant) = indices.split_at_checked(usize::from(count))?;
        if used.is_empty()
            || used.iter().any(|&index| index >= 23)
            || vacant.iter().any(|&x| x != 0)
        {
            return None;
        }
    }
    for (start, table, end) in [
        (0x8bbc, 0x8c68, 0x8cc4),
        (0x8e24, 0x8e4c, 0x8e60),
        (0x8e60, 0x8e80, 0x8e90),
        (0x8e90, 0x8eb8, 0x8ecc),
    ] {
        label_table(data, ranges, start + shift, table + shift, end + shift)?;
    }
    background(bytes(data, 0x8d28 + shift, 0x8e24 + shift))
}

fn label_table(
    data: &[u8],
    ranges: &mut Vec<NontextRange>,
    first: usize,
    table: usize,
    end: usize,
) -> Option<()> {
    let mut limit = table;
    for &pointer in bytes(data, table, end).as_chunks::<4>().0.iter().rev() {
        let addr = u32::from_le_bytes(pointer).checked_sub(0x801d_0000)?;
        let start = usize::try_from(addr).ok()?;
        if !(first..limit).contains(&start) || !start.is_multiple_of(4) {
            return None;
        }
        let row = bytes(data, start, limit);
        let length = row.iter().position(|&x| x == 0)? + 1;
        if !(4..=7).contains(&length) || row[length..].iter().any(|&x| x != 0) {
            return None;
        }
        if length < row.len() {
            ranges.push(span(start + length, limit, FILL));
        }
        limit = start;
    }
    if limit != first {
        return None;
    }
    Some(())
}

fn panel_lists(mut data: &[u8], count: usize) -> Option<()> {
    for _ in 0..count {
        let n = data
            .as_chunks::<3>()
            .0
            .iter()
            .position(|command| command[2] == 0xff)?;
        let end = (3 * n + 3).next_multiple_of(4);
        let (list, rest) = data.split_at_checked(end)?;
        if n == 0
            || list[3 * n..3 * n + 3] != [0, 0, 0xff]
            || list[3 * n + 3..].iter().any(|&x| x != 0)
        {
            return None;
        }
        data = rest;
    }
    data.is_empty().then_some(())
}

fn background(data: &[u8]) -> Option<()> {
    let (rects, indices) = data.split_at(43 * 4);
    let (indices, starts) = indices.split_at(76);
    let mut cursor = 0;
    for &start in starts {
        if usize::from(start) != cursor {
            return None;
        }
        for _ in 0..2 {
            let mut height = 0;
            while height < 240 {
                let index = usize::from(*indices.get(cursor)?);
                let [_, _, 32, pixels @ (16 | 32)] = rects.as_chunks::<4>().0.get(index)? else {
                    return None;
                };
                height += usize::from(*pixels);
                cursor += 1;
            }
            if height != 240 {
                return None;
            }
        }
    }
    (cursor == indices.len()).then_some(())
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::{env, fs, path::PathBuf};

    #[test]
    #[ignore = "requires BOF3_TEXT_CORPUS with original US ETC archives"]
    fn invalid_panel_and_master_records_are_rejected() {
        let root = PathBuf::from(env::var_os("BOF3_TEXT_CORPUS").unwrap());
        let checks = [
            (
                "BATE",
                0x8dd4,
                43,
                bate as fn(&[u8]) -> Option<Vec<NontextRange>>,
            ),
            ("SHISU", 0x9ce9, 23, shisu),
            ("SISYOU", 0x408a, 1, sisyou),
        ];
        for (name, address, value, parser) in checks {
            let archive = fs::read(root.join(format!("BIN/ETC/{name}.EMI"))).unwrap();
            let (entry, data) = crate::lexagraph::entries(&archive).unwrap()[0];
            assert!(!nontext(entry, data).is_empty(), "{name}");
            let mut invalid = data.to_vec();
            invalid[address - 0xc00] = value;
            assert!(parser(&invalid).is_none(), "{name}");
            assert!(nontext(entry, &invalid).is_empty(), "{name}");
        }
    }
}
