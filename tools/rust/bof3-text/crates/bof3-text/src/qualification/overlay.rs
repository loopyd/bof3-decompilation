use std::ops::Range;

use bof3_textures::ranges::NontextRange;

use crate::models::Entry;

pub(super) const BASE: u32 = 0x801d_0c00;
pub(super) const HEADER: &str = "US raw overlay identifier. SLUS 0x801623DC compares the first word against the descriptor before 0x80162C14 copies the payload.";

pub(super) fn accepts(entry: Entry, data: &[u8]) -> bool {
    entry.transfer_mode == 0
        && entry.ram_ptr == BASE
        && usize::try_from(entry.size) == Ok(data.len())
        && data.first_chunk::<4>().copied().map(u32::from_le_bytes) == Some(entry.check_word)
}

pub(super) fn stored(bytes: Range<usize>, evidence: &'static str) -> NontextRange {
    NontextRange {
        offset: bytes.start,
        length: bytes.len(),
        evidence,
    }
}

pub(super) fn callbacks(
    data: &[u8],
    instructions: &Range<usize>,
    table: Range<usize>,
    evidence: &'static str,
) -> Option<NontextRange> {
    if table.is_empty() || !table.start.is_multiple_of(4) || instructions.end > data.len() {
        return None;
    }
    let (words, []) = data.get(table.clone())?.as_chunks::<4>() else {
        return None;
    };
    for &word in words {
        let target = usize::try_from(u32::from_le_bytes(word).checked_sub(BASE)?).ok()?;
        if !target.is_multiple_of(4) || !instructions.contains(&target) {
            return None;
        }
    }
    Some(stored(table, evidence))
}

pub(super) fn tiles(
    data: &[u8],
    bytes: Range<usize>,
    count: usize,
    evidence: &'static str,
) -> Option<NontextRange> {
    let mut lists = data.get(bytes.clone())?;
    for _ in 0..count {
        let (rows, _) = lists.as_chunks::<3>();
        let marker = rows.iter().position(|row| row[2] == 0xff)?;
        if marker == 0 || rows[marker] != [0, 0, 0xff] {
            return None;
        }
        let end = (marker + 1) * 3;
        let next = end.checked_next_multiple_of(4)?;
        if lists.get(end..next)?.iter().any(|&b| b != 0) {
            return None;
        }
        lists = lists.get(next..)?;
    }
    (count > 0 && lists.is_empty()).then(|| stored(bytes, evidence))
}

pub(super) fn pointed_rows(
    data: &[u8],
    start: usize,
    table: Range<usize>,
) -> Option<Vec<Range<usize>>> {
    let (words, []) = data.get(table.clone())?.as_chunks::<4>() else {
        return None;
    };
    let mut end = table.start;
    let mut rows = Vec::with_capacity(words.len());
    for &word in words.iter().rev() {
        let offset = usize::try_from(u32::from_le_bytes(word).checked_sub(BASE)?).ok()?;
        if !offset.is_multiple_of(4) || !(start..end).contains(&offset) {
            return None;
        }
        rows.push(offset..end);
        end = offset;
    }
    rows.reverse();
    (end == start && !rows.is_empty()).then_some(rows)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn pointed_rows_reject_partial_unaligned_and_overlapping_objects() {
        let mut data = [0; 16];
        data[8..12].copy_from_slice(&BASE.to_le_bytes());
        data[12..].copy_from_slice(&(BASE + 4).to_le_bytes());
        assert_eq!(pointed_rows(&data, 0, 8..16), Some(vec![0..4, 4..8]));
        assert!(pointed_rows(&data[..15], 0, 8..16).is_none());
        assert!(pointed_rows(&data, 0, 8..15).is_none());
        assert!(pointed_rows(&data, 0, 8..8).is_none());
        for target in [BASE - 4, BASE, BASE + 1, BASE + 8] {
            data[12..].copy_from_slice(&target.to_le_bytes());
            assert!(pointed_rows(&data, 0, 8..16).is_none());
        }
    }

    #[test]
    fn tile_lists_stop_after_the_last_marker_and_its_alignment() {
        let mut data = [1, 2, 3, 0, 0, 0xff, 0, 0, 0x12, 0x11, 7, 0];
        let range = tiles(&data, 0..8, 1, "tiles").unwrap();
        assert_eq!((range.offset, range.length), (0, 8));
        assert!(tiles(&data, 0..12, 1, "tiles").is_none());
        assert!(tiles(&data, 0..7, 1, "tiles").is_none());
        assert!(tiles(&data, 0..8, 2, "tiles").is_none());
        for i in [3, 4, 5, 6, 7] {
            data[i] ^= 1;
            assert!(tiles(&data, 0..8, 1, "tiles").is_none());
            data[i] ^= 1;
        }
    }

    #[test]
    fn callbacks_require_complete_aligned_local_targets() {
        let mut data = [0; 20];
        let check = |data: &[u8], table| callbacks(data, &(4..12), table, "local handlers");
        data[12..16].copy_from_slice(&(BASE + 4).to_le_bytes());
        data[16..20].copy_from_slice(&(BASE + 8).to_le_bytes());
        let range = check(&data, 12..20).expect("two local code pointers");
        assert_eq!((range.offset, range.length), (12, 8));
        assert!(check(&data[..19], 12..20).is_none());
        assert!(check(&data, 12..19).is_none());
        assert!(check(&data, 12..12).is_none());
        for target in [BASE - 4, BASE, BASE + 5, BASE + 12] {
            data[16..20].copy_from_slice(&target.to_le_bytes());
            assert!(check(&data, 12..20).is_none());
        }
    }
}
