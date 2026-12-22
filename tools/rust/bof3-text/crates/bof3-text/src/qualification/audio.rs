use crate::{
    filters::{PayloadCheck, paired_vab_body},
    models::Entry,
};

fn cue_table(header: &[u8], data: &[u8]) -> bool {
    let (rows, remainder) = data.as_chunks::<4>();
    !rows.is_empty()
        && rows.len() <= 31
        && remainder.is_empty()
        && rows.iter().all(|&[kind, program, flags, voice]| {
            let program_offset = 0x20 + usize::from(program & 0x7f) * 16;
            kind == 0
                && voice & 0x80 == 0
                && voice & 31 < 24
                && (flags >> 4) + ((voice >> 5) & 3) < 16
                && header.get(program_offset).is_some_and(|&tones| tones != 0)
        })
}

pub(crate) fn nontext(entries: &[(Entry, &[u8])], entry: Entry) -> Option<&'static str> {
    if !matches!(entry.transfer_mode, 6..=8 | 10) || entry.ram_ptr > 6 {
        return None;
    }
    let (owner, header) = entries[..=entry.index]
        .iter()
        .rev()
        .find(|(item, _)| item.transfer_mode == 6)?;
    let group = &entries[owner.index + 1..];
    let (_, body) = group
        .iter()
        .take_while(|(item, _)| item.transfer_mode != 6)
        .find(|(item, _)| item.transfer_mode == 7 && item.ram_ptr == owner.ram_ptr)?;
    if entry.ram_ptr != owner.ram_ptr || !paired_vab_body(header, body) {
        return None;
    }
    let bytes = entries[entry.index].1;
    match entry.transfer_mode {
        6 => Some(
            "US VAB header and active sample size table, selected slot at 0x80162790, paired type-7 extent",
        ),
        7 if bytes == *body => {
            Some("US VAB body, matched sample sizes and slot, SPU transfer 0x80162898")
        }
        8 if cue_table(header, bytes) => Some(
            "US local effects records, slot copy 0x801629F0 and four-byte cue dispatch 0x8015DF18, checked VAB programs and voice fields",
        ),
        10 if PayloadCheck::SeqEventChain.holds(bytes) => {
            Some("US SEP event chains bound to slot 0, load and event extents at 0x80162A6C")
        }
        _ => None,
    }
}
