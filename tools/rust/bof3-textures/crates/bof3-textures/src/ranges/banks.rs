use std::collections::BTreeSet;

use super::{Entry, NontextRange, sprite::bpl_sprite_roots, uncovered_nontext_ranges};
use crate::{
    codecs::bank_image,
    readers::combat::{battle_resident, cell::Cell, resident, sprite_bank},
    readers::exploration::party,
};

pub(super) const COMPRESSED: &str = "US sprite bank. SLUS 0x80164028..0x801644CC token origins, including overlapping references. Every decoded alias lies in a checked root, image, palette, animation, selector or format fill field (SLUS 0x8014DC08, 0x8014E6D0, 0x80166C48, 0x8014C6F8). Stored literals only.";

const RAW: &str = "US raw sprite bank. SLUS 0x80162C14 transfers the declared span. Root directories, images, palettes, animation records, selector triples and checked format fill follow 0x8014DC08, 0x8014E6D0, 0x80166C48 and 0x8014C6F8. Storage only, independent of selection.";

const EFFECT: &str = "US resident effect bank. SLUS 0x80162C14 loads the declared span. Relative group and program tables, duration pairs, cell offsets, five-byte parts and checked alignment follow 0x8014D878, 0x8014D928, 0x8014DBB4 and 0x8014C6F8. A draw requires selection of the installed base.";

const BATTLE: &str = "US battle resident animation bank at 0x800F0800. Strike, status and menu group tables at +12, +1792 and +2736. Original selectors 0x801E6834, 0x801E8FA8 and 0x800B02B8. SLUS 0x8014D878 and 0x8014C6F8 resolve programs and counted parts. Checked alignment and the unused second pairs of static confirmations 18 and 19 are storage only.";

pub(super) fn battle_clear(entry: Entry, data: &[u8], bank: Entry) -> Option<NontextRange> {
    if entry.transfer_mode != 0
        || entry.index != 3
        || entry.ram_ptr != 0x8003_b800
        || entry.check_word != 0
        || entry.size != 0x4000
        || data.len() != 0x4000
        || bank.index != 7
        || bank.transfer_mode != 1
        || bank.ram_ptr != entry.ram_ptr
        || bank.check_word < entry.size
        || bank.offset < entry.offset.checked_add(data.len())?
        || data.iter().any(|&byte| byte != 0)
    {
        return None;
    }
    Some(NontextRange {
        offset: 0,
        length: data.len(),
        evidence: "US battle bank clear. With flag 0x20 clear, SLUS 0x80162B08 selects entry 3. SLUS 0x801625E4 and 0x80162C14 copy eight zero sectors to 0x8003B800..0x8003F800 before advancement at 0x80162474. After entries 4..6, type-1 entry 7 replaces this span from the same base on successful decode.",
    })
}

fn image_storage(source: &[u8], image: &bank_image::Info) -> Option<()> {
    let end = image.offset.checked_add(image.consumed_bytes)?;
    let tail = source.get(end..image.end)?;
    let size = usize::from(image.width_words) * usize::from(image.height) * 2;
    match image.mode {
        0 => tail.is_empty().then_some(()),
        1 if size.is_multiple_of(6) => {
            let [low, high, 0, 0] = *tail else {
                return None;
            };
            let padding = u16::from_le_bytes([low, high]);
            (padding == (padding & 31) * 0x421).then_some(())
        }
        1 => tail.is_empty().then_some(()),
        2 => {
            let start = image.offset.checked_add(bank_image::HEADER_BYTES)?;
            let prefix = source.get(start..start.checked_add(4)?)?;
            (prefix == u32::try_from(size).ok()?.to_le_bytes()
                && image.end == end.checked_next_multiple_of(4)?
                && matches!(tail, [] | [255] | [255, 0] | [255, 0, 0]))
            .then_some(())
        }
        _ => None,
    }
}

fn cell_storage(source: &[u8], cells: &[Cell], program_ends: &BTreeSet<usize>) -> Option<()> {
    for cell in cells {
        let end = cell.offset.checked_add(1 + 5 * cell.parts.len())?;
        if end == cell.end {
            continue;
        }
        if !program_ends.contains(&cell.end)
            || (cell.end != end.checked_next_multiple_of(2)?
                && cell.end != end.checked_next_multiple_of(4)?)
            || !source.get(end..cell.end)?.iter().all(|&byte| byte == 0)
        {
            return None;
        }
    }
    Some(())
}

fn root_storage(source: &[u8], root: &sprite_bank::Root) -> Option<()> {
    for image in &root.images {
        image_storage(source, image)?;
    }
    let mut cursor = root.palette_table + root.palettes.len() * 4;
    for palette in &root.palettes {
        if palette.offset != cursor {
            return None;
        }
        cursor += 64;
    }
    if cursor != root.program_table {
        return None;
    }
    let ends = root.programs.iter().map(|program| program.end).collect();
    cell_storage(source, &root.cells, &ends)?;
    let end = sprite_bank::selection_end(source, root).ok()?;
    let (selectors, remainder) = source.get(root.selection_offset..end)?.as_chunks::<3>();
    if selectors.is_empty()
        || !remainder.is_empty()
        || selectors.iter().any(|&[image, program, mirror]| {
            usize::from(image) >= root.images.len()
                || usize::from(program) >= root.programs.len()
                || mirror > 2
        })
    {
        return None;
    }
    if end < root.end {
        let (&marker, padding) = source.get(end..root.end)?.split_first()?;
        if marker != 255 || padding.iter().any(|&byte| byte != 0) {
            return None;
        }
    }
    Some(())
}

pub(super) fn sprite_storage(source: &[u8], roots: usize) -> Option<Vec<(usize, usize)>> {
    let mut sections = Vec::new();
    if roots == 3 {
        sections.push((0, bpl_sprite_roots(source)?[0]));
    }
    let bank = sprite_bank::decode(source).ok()?;
    if bank.roots.len() != roots {
        return None;
    }
    for root in &bank.roots {
        root_storage(source, root)?;
        sections.extend([
            (root.offset, root.image_table),
            (root.image_table, root.palette_table),
            (root.palette_table, root.program_table),
            (root.program_table, root.selection_offset),
            (root.selection_offset, root.end),
        ]);
    }
    Some(sections)
}

fn resident_storage(source: &[u8], groups: usize) -> Option<()> {
    let bank = resident::decode(source).ok()?;
    if bank.groups.len() != groups {
        return None;
    }
    let mut ends = BTreeSet::new();
    for group in &bank.groups {
        for program in &group.programs {
            match program {
                resident::Program::Decoded(sequence) => ends.insert(sequence.end),
                resident::Program::MenuSymbol { end, .. } if groups == 3 => ends.insert(*end),
                _ => return None,
            };
        }
    }
    cell_storage(source, &bank.cells, &ends)
}

fn controller_ranges(entry: Entry, data: &[u8]) -> Option<Vec<NontextRange>> {
    let hint = u8::try_from(entry.check_word.checked_sub(33)?).ok()?;
    let controller = party::controller(data, hint).ok()?;
    let first_table = controller.dispatchers[1]
        .checked_add(68)?
        .checked_sub(entry.ram_ptr)?;
    let tables = usize::try_from(first_table).ok()?;
    let mut ranges = vec![NontextRange {
        offset: 0,
        length: 4,
        evidence: "US PLP controller identifier 33 + hint. SLUS 0x8016728C selects family 3, slot 637 + hint. The first word is checked at 0x801623DC before raw transfer.",
    }];
    if !matches!(hint, 6 | 16) {
        ranges.push(NontextRange {
            offset: 4,
            length: tables.checked_sub(4)?,
            evidence: "US PLP original MIPS bodies at 0x801CE404. GAME entry 0 calls through 0x801CD1D8 and 0x801CD164 at 0x801B2C80, 0x801BD510 and 0x801B36B8. Both role dispatchers, handler tables, local branches and calls cover the instruction words including delay slots.",
        });
    }
    ranges.push(NontextRange {
        offset: tables,
        length: data.len().checked_sub(tables)?,
        evidence: "US PLP controller state pointers and two three-role tables. Each GAME-selected dispatcher indexes its role table by work +0x2C. Its state dispatcher indexes the matching pointer list by work +2.",
    });
    Some(ranges)
}

pub(super) fn raw_ranges(
    entry: Entry,
    data: &[u8],
    previous: &[NontextRange],
) -> Option<Vec<NontextRange>> {
    if entry.transfer_mode != 0
        || usize::try_from(entry.size).ok()? != data.len()
        || data.get(..4)? != entry.check_word.to_le_bytes()
    {
        return None;
    }
    let (sections, evidence) = match (entry.index, entry.ram_ptr, entry.check_word) {
        (0, 0x801c_e400, 33..=51) if entry.offset == 0x800 => {
            return controller_ranges(entry, data);
        }
        (0, 0x8003_b800, 12) => (sprite_storage(data, 3)?, RAW),
        (3, 0x8003_b80c | 0x8005_680c | 0x8005_f80c | 0x8007_180c | 0x8007_a80c, 16) => {
            (sprite_storage(data, 1)?, RAW)
        }
        (0, 0x8003_b800, 4) | (1 | 4 | 6 | 8, 0x800c_3800, 4) => {
            resident_storage(data, 1)?;
            (vec![(0, data.len())], EFFECT)
        }
        (2 | 5, 0x800f_0800, 12) if super::sha256_hex(data) == battle_resident::BANK => {
            resident_storage(data, 3)?;
            (
                vec![(0, 12), (12, 1792), (1792, 2736), (2736, 3692)],
                BATTLE,
            )
        }
        _ => return None,
    };
    uncovered_nontext_ranges(
        data.len(),
        sections
            .into_iter()
            .map(|(offset, end)| NontextRange {
                offset,
                length: end - offset,
                evidence,
            })
            .collect(),
        previous,
    )
}
