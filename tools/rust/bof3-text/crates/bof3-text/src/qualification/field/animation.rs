use bof3_textures::ranges::NontextRange;

pub(super) fn ranges(data: &[u8]) -> Option<Vec<NontextRange>> {
    let directory = usize::try_from(u32::from_le_bytes(*data.first_chunk()?)).ok()?;
    if data.len() > 0x1_0000 || !data.len().is_multiple_of(4) || directory == 0 {
        return None;
    }
    let (groups, []) = data.get(..directory)?.as_chunks::<4>() else {
        return None;
    };
    let mut end = data.len();
    for &word in groups.iter().rev() {
        let start = usize::try_from(u32::from_le_bytes(word)).ok()?;
        if !start.is_multiple_of(4) {
            return None;
        }
        group(data.get(start..end)?)?;
        end = start;
    }
    Some(vec![NontextRange {
        offset: 0,
        length: data.len(),
        evidence: "US AREA resident animation allocation. SLUS 0x8014D878 indexes group and program directories. Each program has counted step pairs, cell offsets and contiguous part lists with verified alignment. 0x8014DBFC resolves cells and 0x8014C6E8 and 0x8014CD8C walk five-byte parts. Physical layout includes unselected cells.",
    }])
}

fn group(data: &[u8]) -> Option<()> {
    let directory = usize::from(u16::from_le_bytes(*data.first_chunk()?));
    if !(2..=512).contains(&directory) {
        return None;
    }
    let (programs, []) = data.get(..directory)?.as_chunks::<2>() else {
        return None;
    };
    let mut starts = programs
        .iter()
        .map(|&offset| usize::from(u16::from_le_bytes(offset)))
        .collect::<Vec<_>>();
    starts.sort_unstable();
    starts.dedup();
    if starts.first() != Some(&directory) {
        return None;
    }
    let mut end = data.len();
    for start in starts.into_iter().rev() {
        let used = program_length(data.get(start..end)?)?;
        let alignment = if end == data.len() { 4 } else { 2 };
        if !start.is_multiple_of(2)
            || (start + used).next_multiple_of(alignment) != end
            || data.get(start + used..end)?.iter().any(|&byte| byte != 0)
        {
            return None;
        }
        end = start;
    }
    Some(())
}

fn program_length(data: &[u8]) -> Option<usize> {
    let [cells, steps] = *data.first_chunk()?;
    if cells == 0 || steps == 0 {
        return None;
    }
    let table_start = 2 + 2 * usize::from(steps);
    let table = data.get(table_start..)?;
    let mut cursor = 2 * usize::from(cells);
    for &offset in table.get(..cursor)?.as_chunks::<2>().0 {
        if usize::from(u16::from_le_bytes(offset)) != cursor {
            return None;
        }
        let parts = usize::from(*table.get(cursor)?);
        if parts == 0 {
            return None;
        }
        cursor += 1 + parts * 5;
    }
    (cursor <= table.len()).then_some(table_start + cursor)
}
