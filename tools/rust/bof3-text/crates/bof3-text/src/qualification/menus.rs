//! US menu overlays in the status and community archives.
//! Offsets are relative to the stored type-zero entry at 0x801D0C00.

mod status;

use std::ops::Range;

use bof3_textures::ranges::NontextRange;

use super::overlay::{HEADER, accepts, callbacks, stored};
use crate::models::Entry;

const CALLBACKS: &str = "Local community handlers. Each aligned target lies in the selected overlay's instruction section. See menus.md for the dispatch sites.";
const GRADIENT: &str = "Three packed colour words consumed by the gradient bar at COMMU01 0x801D2DD4 or COMMU02 0x801D8550";
const ALIGNMENT: &str =
    "Zero fill after the adjacent US menu allocation, outside the next instruction or table";
const TILES: &str = "Six-byte frame tiles. COMMU01 0x801D4030 or COMMU02 0x801D9AC8 reads indexed UV, size and page data";

pub(super) fn nontext(entry: Entry, data: &[u8]) -> Vec<NontextRange> {
    if !accepts(entry, data) {
        return Vec::new();
    }
    match (entry.check_word, entry.index, data.len()) {
        (18, 0 | 8, 0x1cce2) => status::nontext(entry, data),
        (25, 7, 0x4234) => list(data),
        (26, 7 | 8, 0xa4e0) => cards(data),
        (27, 6, 0xd4c) => sound(data),
        (28, 6, 0xb78) => front(data),
        (29, 7, 0xdf8) => fairies(data),
        _ => None,
    }
    .unwrap_or_default()
}

fn padding(data: &[u8], gap: Range<usize>) -> Option<NontextRange> {
    if gap.is_empty() || data.get(gap.clone())?.iter().any(|&value| value != 0) {
        return None;
    }
    Some(stored(gap, ALIGNMENT))
}

fn zeroes(data: &[u8], ranges: &mut Vec<NontextRange>, gaps: &[Range<usize>]) -> Option<()> {
    for gap in gaps {
        ranges.push(padding(data, gap.clone())?);
    }
    Some(())
}

fn list(data: &[u8]) -> Option<Vec<NontextRange>> {
    let code = 0x2c..0x3fb8;
    let mut ranges = vec![
        stored(0..4, HEADER),
        stored(4..0x10, GRADIENT),
        stored(
            0x18..0x2c,
            "List cue halfwords and alignment copied at 0x801D49D4 by the text ID publisher",
        ),
        callbacks(data, &code, 0x3fcc..0x4004, CALLBACKS)?,
        stored(
            code,
            "COMMU00 pointer 0x801F25F8 enters 0x801D0C2C. List, request and rendering routines through the return from saveRequestSelect",
        ),
        stored(0x3fb8..0x3fcc, "List cue halfwords indexed at 0x801D1970"),
        stored(
            0x4004..0x4030,
            "Cursor deltas and selection masks at 0x801D17E4, 0x801D1898, 0x801D1C30 and 0x801D2AEC",
        ),
        stored(
            0x4038..0x4044,
            "Row mapping used at 0x801D3438 and 0x801D344C",
        ),
        stored(
            0x4044..0x40d4,
            "Signed row marker coordinates loaded at 0x801D37AC through 0x801D391C",
        ),
        stored(
            0x40d4..0x40e0,
            "Icon texture coordinates indexed at 0x801D3FEC",
        ),
        stored(0x40e0..0x4134, TILES),
        stored(
            0x41d4..0x41f4,
            "Kind-grid row order, positions and cue IDs read at 0x801D4524, 0x801D4624, 0x801D4764 and 0x801D4AE4",
        ),
        stored(
            0x41f4..0x4234,
            "Zero-initialized request, count and cursor state read and written by COMMU01 from 0x801D0C70",
        ),
    ];
    if data[0x17] != 0 || data[0x41f4..].iter().any(|&b| b != 0) {
        return None;
    }
    ranges.push(stored(0x17..0x18, ALIGNMENT));
    Some(ranges)
}

fn cards(data: &[u8]) -> Option<Vec<NontextRange>> {
    let code = 0x50..0x9ea8;
    let mut ranges = vec![
        stored(0..4, HEADER),
        stored(0x30..0x3c, GRADIENT),
        stored(
            code.clone(),
            "COMMU00 pointers 0x801F268C..0x801F269C enter the card, board, selection and name handlers. Checked through commitActiveCardAction and its return delay",
        ),
        stored(
            0xa034..0xa054,
            "Card row score and price halfwords read at 0x801D2138",
        ),
        stored(
            0xa060..0xa0a8,
            "Card sprite UV and sizes in four-byte records at 0x801D2F28 through 0x801D2F70",
        ),
        stored(
            0xa100..0xa160,
            "Two groups of card board control halfwords at 0x801D4080 and 0x801D43E4",
        ),
        stored(
            0xa190..0xa1ec,
            "Selection weights, masks and lookup bytes read at 0x801D5240, 0x801D539C and 0x801D5438",
        ),
        stored(0xa288..0xa2dc, TILES),
        stored(
            0xa2dc..0xa300,
            "Nine icon position words indexed at 0x801D8FB4",
        ),
        stored(
            0xa300..0xa410,
            "Two triple-byte frame maps at 0x801D91D8 and 0x801D9A98, with end markers and word alignment",
        ),
        stored(
            0xa44c..0xa454,
            "Two unused pointers to empty command slots after the five labels at 0x801D9868 and before the arrow at 0x801D98CC",
        ),
        stored(
            0xa47c..0xa4e0,
            "Zeroed card state including five-byte name buffer 0x801DB080, record selector 0x801DB0B4 and grid cursor words",
        ),
    ];
    for table in [
        0x9fcc..0xa034,
        0xa0b8..0xa100,
        0xa168..0xa190,
        0xa1ec..0xa288,
    ] {
        ranges.push(callbacks(data, &code, table, CALLBACKS)?);
    }
    if data[0xa44c..0xa454] != [0x2c, 0xb0, 0x1d, 0x80, 0x30, 0xb0, 0x1d, 0x80]
        || data[0xa47c..].iter().any(|&byte| byte != 0)
    {
        return None;
    }
    if data[0x9ea8..0x9eac] != 2_u32.to_le_bytes() {
        return None;
    }
    ranges.push(stored(
        0x9ea8..0x9eac,
        "Active keyboard page at 0x801DAAA8 for COMMU02 and COMMU02B",
    ));
    keyboard(data, &mut ranges, 0x9eac)?;
    zeroes(
        data,
        &mut ranges,
        &[
            0x0d..0x10,
            0x15..0x18,
            0x1d..0x20,
            0x23..0x24,
            0x2b..0x2c,
            0x2e..0x30,
            0x4f..0x50,
            0xa05b..0xa05c,
            0xa05f..0xa060,
            0xa0ad..0xa0b0,
            0xa0b3..0xa0b4,
            0xa0b5..0xa0b8,
            0xa166..0xa168,
            0xa413..0xa414,
            0xa41d..0xa420,
            0xa425..0xa428,
            0xa42c..0xa434,
            0xa436..0xa438,
            0xa47b..0xa47c,
        ],
    )?;
    Some(ranges)
}

fn sound(data: &[u8]) -> Option<Vec<NontextRange>> {
    let code = 0x44..0xcc8;
    let mut ranges = vec![
        stored(0..4, HEADER),
        callbacks(data, &code, 0xcc8..0xcf4, CALLBACKS)?,
        stored(
            code,
            "COMMU00 pointer 0x801F26A4 enters 0x801D0C44. Meter, local ASCII renderer and final byte increment at 0x801D18AC through the JR delay at 0x801D18C4",
        ),
        stored(
            0xd18..0xd40,
            "Audio selection byte table read by 0x801D0F6C, 0x801D1028 and 0x801D1318",
        ),
        stored(
            0xd40..0xd4c,
            "Selection and input state at 0x801D0D28, 0x801D0D40 and 0x801D0D4C",
        ),
    ];
    zeroes(
        data,
        &mut ranges,
        &[
            0x09..0x0c,
            0x1b..0x1c,
            0x2b..0x2c,
            0x31..0x34,
            0x3b..0x3c,
            0x42..0x44,
            0xcfa..0xcfc,
            0xcfe..0xd00,
        ],
    )?;
    Some(ranges)
}

fn front(data: &[u8]) -> Option<Vec<NontextRange>> {
    let code = 4..0xb50;
    Some(vec![
        stored(0..4, HEADER),
        callbacks(data, &code, 0xb50..0xb74, CALLBACKS)?,
        stored(
            code,
            "COMMU00 pointer 0x801F26C0 enters 0x801D0C04. Two local dispatchers, sliding panels and UI initialization. Text is selected from separate resources",
        ),
        stored(
            0xb74..0xb78,
            "Menu state at 0x801D0D2C, 0x801D0D50 and 0x801D0D6C",
        ),
    ])
}

fn fairies(data: &[u8]) -> Option<Vec<NontextRange>> {
    let code = 0x10..0xd50;
    let mut ranges = vec![
        stored(0..4, HEADER),
        callbacks(data, &code, 0xd50..0xd5c, CALLBACKS)?,
        stored(
            code,
            "COMMU00 pointer 0x801F26F4 enters 0x801D0C10. Queue, row, icon and tile routines through the last draw return",
        ),
        stored(
            0xd7c..0xd9c,
            "Eight notification IDs and flags, indexed at 0x801D15D4 and 0x801D1618",
        ),
        stored(
            0xd9c..0xddc,
            "Panel UV pairs indexed at 0x801D17D0 and 0x801D18EC",
        ),
        stored(
            0xddc..0xdf0,
            "Panel tile positions at 0x801D183C and 0x801D1880",
        ),
        stored(
            0xdf0..0xdf8,
            "Row counts and cursor initialized at 0x801D0C88 through 0x801D0D34",
        ),
    ];
    zeroes(data, &mut ranges, &[0xa..0xc, 0xd6a..0xd6c, 0xd7a..0xd7c])?;
    Some(ranges)
}

fn keyboard(data: &[u8], ranges: &mut Vec<NontextRange>, base: usize) -> Option<()> {
    let active = base + 2 * 96;
    let page = data.get(active..active + 96)?;
    ranges.push(stored(base..active, "Two inactive 96-byte keyboard maps. The original US selection uses page two at 0x801D94D0 or 0x801E4670"));
    let mut labels = 0;
    for (i, &cell) in page.iter().enumerate() {
        if cell <= 4 {
            ranges.push(stored(active + i..active + i + 1, "Empty or paired command cell in the active eight by twelve keyboard. See the input and draw readers in menus.md"));
        } else {
            labels += 1;
        }
    }
    (labels == 68).then_some(())
}
