//! Shared storage in START entry 8 and STATUS entry 0. The instruction,
//! dispatch and menu data boundaries below use entry offsets. See menus.md.

use bof3_textures::ranges::NontextRange;

use super::super::overlay::{HEADER, callbacks, pointed_rows, stored, tiles};
use super::{keyboard, padding, zeroes};
use crate::{digest::sha256_hex, models::Entry};

const HANDLERS: &str = "Aligned local status handlers and switch tables. Each pointer lands in 0x801D0F2C..0x801EB514. Dispatch sites are listed in menus.md";
const MAP: &str = "Frame maps read by 0x801AF390. Each triple supplies signed x, y and a tile number. Marker 00 00 FF and alignment checked for each list";

pub(super) fn nontext(entry: Entry, data: &[u8]) -> Option<Vec<NontextRange>> {
    if !matches!((entry.index, entry.offset), (8, 0x58000) | (0, 0x800))
        || sha256_hex(data) != "a47d32865283a01ce87b2f2f8cb19d3305525659b95a8feb4f307eddf63a8cb1"
    {
        return None;
    }
    let code = 0x32c..0x1a914;
    let mut ranges = vec![
        stored(0..4, HEADER),
        stored(
            code.clone(),
            "START/STATUS US MIPS code, from the 92-byte record initializer at 0x801D0F2C through the final return delay at 0x801EB510. Exact original and control transfers checked",
        ),
    ];
    for table in [
        0x4..0x4c,
        0x154..0x188,
        0x194..0x1ac,
        0x1c8..0x1e0,
        0x2e0..0x300,
        0x1b75c..0x1b78c,
        0x1b794..0x1b7e0,
        0x1b800..0x1b840,
        0x1b860..0x1b888,
        0x1b898..0x1b8a4,
        0x1b8b0..0x1b8d0,
        0x1b918..0x1b948,
        0x1b978..0x1b988,
        0x1b98c..0x1b998,
        0x1c0e4..0x1c104,
        0x1c11c..0x1c124,
        0x1c508..0x1c58c,
        0x1c624..0x1c6d4,
        0x1c730..0x1c82c,
        0x1c83c..0x1c868,
        0x1c98c..0x1c9d4,
        0x1c9e4..0x1c9f0,
    ] {
        ranges.push(callbacks(data, &code, table, HANDLERS)?);
    }
    controls(data, &mut ranges)?;
    party(&mut ranges);
    panels(data, &mut ranges)?;
    labels(data, &mut ranges)?;
    save(data, &mut ranges)?;
    Some(ranges)
}

fn controls(data: &[u8], ranges: &mut Vec<NontextRange>) -> Option<()> {
    for offset in (0x7c..0x144).step_by(20) {
        ranges.push(stored(offset+8..offset+20, "Formation coordinates, three signed x/y pairs after a seven-byte label and count. Formation builder 0x801DAC1C and draw reader 0x801DCF50"));
    }
    for offset in (0x228..0x2a6).step_by(21) {
        if usize::from(data[offset]) > 6 {
            return None;
        }
        ranges.push(padding(data, offset + 7..offset + 21)?);
    }
    for offset in (0x2b0..0x2c8).step_by(3) {
        ranges.push(padding(data, offset + 1..offset + 3)?);
    }
    ranges.extend([
        stored(0x144..0x148, "Three formation order indices copied at 0x801DCEBC and alignment"),
        stored(0x220..0x228, "Settings display order copied at 0x801E2DB0"),
        stored(0x2a8..0x2b0, "Control caption horizontal adjustments indexed at 0x801E2FA4"),
        stored(0x2c8..0x2e0, "BIOS card key BASLUS-00422BOF3%02d and padding. Formatted at 0x801E5ABC as a file identifier"),
        stored(0x314..0x318, "Wildcard for the card search at 0x801E73BC, NUL and two preserved nonzero alignment bytes"),
    ]);
    zeroes(
        data,
        ranges,
        &[
            0x6d..0x70,
            0x14d..0x154,
            0x190..0x194,
            0x1ba..0x1bc,
            0x1c2..0x1c4,
            0x1c6..0x1c8,
            0x1ea..0x1ec,
            0x1f7..0x1f8,
            0x203..0x204,
            0x20a..0x20c,
            0x21f..0x220,
            0x2a6..0x2a8,
        ],
    )
}

fn party(ranges: &mut Vec<NontextRange>) {
    for offset in (0x1a914..0x1ae34).step_by(164) {
        ranges.push(stored(offset+5..offset+164, "Default character data after the five-byte name. Initializer 0x801D15C0 copies eight complete 164-byte records to 0x80144968"));
    }
    ranges.extend([
        stored(0x1ae34..0x1ae44, "Two per-member values at 0x801D1664 and 0x801D16A0, stride two"),
        stored(0x1ae44..0x1b574, "Twenty 92-byte records indexed at 0x801D0F2C, including scalar fields, seven byte selectors and eight halfword slots through the trailing word loaded at 0x801D1518"),
        stored(0x1b574..0x1b614, "Twenty eight-byte records, byte loads at 0x801D1384..0x801D13E0"),
        stored(0x1b614..0x1b754, "Twenty 16-byte rows copied at 0x801D1320..0x801D1340"),
        stored(0x1b754..0x1b75c, "Member indices at 0x801E93CC and 0x801E945C"),
    ]);
}

fn panels(data: &[u8], ranges: &mut Vec<NontextRange>) -> Option<()> {
    ranges.extend([
        stored(0x1b78c..0x1b794, "Seven cue selectors and padding indexed at 0x801D1BAC"),
        stored(0x1b7e0..0x1b800, "Counted options, indexed at 0x801D3B8C, 0x801D3BE8 and 0x801D3C38"),
        stored(0x1b840..0x1b858, "Panel halfword IDs and flags read at 0x801D53EC, 0x801D576C and 0x801D5780"),
        stored(0x1b858..0x1b860, "Six byte selectors at 0x801D6F3C and 0x801D6F58 with two preserved bytes before the aligned jump table"),
        stored(0x1b888..0x1b898, "Four words used by the menu at 0x801D7350"),
        stored(0x1b8a4..0x1b8b0, "Options indexed at 0x801D8778, 0x801D87D4 and 0x801D8824"),
        stored(0x1b8d0..0x1b918, "Nine x/y and selector records at 0x801D9C50..0x801D9CF0, stride eight"),
        stored(0x1b948..0x1b978, "Six x/y and selector records at 0x801DA4CC..0x801DA570, stride eight"),
        stored(0x1b988..0x1b98c, "Inter-table word 0A 0B 00 00 outside the target arrays indexed at 0x801DB56C and 0x801DB5C8. No US renderer reference"),
        tiles(data,0x1b998..0x1bd30,23,MAP)?,
        stored(0x1bd50..0x1bd58,"Stat glyph positioning bytes indexed at 0x801DC0D4"),
        stored(0x1bd6c..0x1bd9c,"Panel coordinate pairs copied at 0x801DC4E0"),
        stored(0x1bdb4..0x1bdd4,"Signed coordinates at 0x801DCFA8 and 0x801DCFC0 and positions read at 0x801DD8C0 and 0x801DDA8C"),
        stored(0x1bedc..0x1bf0c,"Nine count-prefixed command groups and alignment. 0x801DDCBC and 0x801DDD30 select indices for the pointer table at 0x801ECA80"),
        stored(0x1bf24..0x1bf2c,"Stat glyph positioning indexed at 0x801DEA50 and 0x801DEAB0"),
        stored(0x1bf40..0x1c03c,"Four-byte sprite records, tile indices and row starts read at 0x801DF344, 0x801DF2FC and 0x801DF2F4"),
        stored(0x1c104..0x1c11c,"Selection IDs and display order used at 0x801E2214, 0x801E2260 and 0x801E226C"),
    ]);
    zeroes(
        data,
        ranges,
        &[
            0x1bd35..0x1bd38,
            0x1bd3d..0x1bd40,
            0x1bd5e..0x1bd60,
            0x1bd69..0x1bd6c,
            0x1bda0..0x1bda2,
            0x1bda6..0x1bda8,
            0x1bdac..0x1bdae,
            0x1bdb2..0x1bdb4,
            0x1bf10..0x1bf12,
            0x1bf16..0x1bf18,
            0x1bf1c..0x1bf1e,
            0x1bf22..0x1bf24,
            0x1bf30..0x1bf32,
            0x1bf36..0x1bf38,
            0x1bf3c..0x1bf40,
        ],
    )
}

fn labels(data: &[u8], ranges: &mut Vec<NontextRange>) -> Option<()> {
    for (first, table) in [
        (0x1bdd4, 0x1be80..0x1bedc),
        (0x1c03c, 0x1c064..0x1c078),
        (0x1c078, 0x1c098..0x1c0a8),
        (0x1c0a8, 0x1c0d0..0x1c0e4),
        (0x1c8c8, 0x1c934..0x1c960),
    ] {
        for row in pointed_rows(data, first, table)? {
            let end = row.start + data[row.clone()].iter().position(|&b| b == 0)? + 1;
            if end < row.end {
                ranges.push(padding(data, end..row.end)?);
            }
        }
    }
    for offset in (0x1c124..0x1c1ac).step_by(8) {
        let count = usize::from(data[offset]);
        if !(1..=6).contains(&count) {
            return None;
        }
        ranges.push(stored(offset..offset+2, "Config count and x position. 0x801E2C20 indexes eight-byte rows. Group six has two stored rows and count zero"));
        if count < 6 {
            ranges.push(padding(data, offset + 2 + count..offset + 8)?);
        }
    }
    ranges.extend([
        stored(0x1c1ac..0x1c1bc,"Six row starts and six row counts indexed at 0x801E2C4C and 0x801E2C64. Each array is padded to eight bytes"),
        tiles(data,0x1c2dc..0x1c500,3,MAP)?,
        stored(0x1c500..0x1c508,"Five-byte name buffer, terminator and alignment at 0x801ED100. Buffer address at 0x801E4684 and byte stores at 0x801E4BB8 and 0x801E4BD8"),
        stored(0x1c58c..0x1c590,"Byte state at 0x801ED18C and alignment, read at 0x801E6038 and written at 0x801E6234"),
        stored(0x1c5a8..0x1c5b4,"Three empty four-byte rows between keyboard commands and the punctuation glyph"),
        stored(0x1c5c8..0x1c5d4,"Pointers to those three empty slots, before the final glyph pointer used at 0x801E6A5C"),
    ]);
    keyboard(data, ranges, 0x1c1bc)?;
    zeroes(
        data,
        ranges,
        &[
            0x1c593..0x1c594,
            0x1c59d..0x1c5a0,
            0x1c5a5..0x1c5a8,
            0x1c5b5..0x1c5b8,
        ],
    )
}

fn save(data: &[u8], ranges: &mut Vec<NontextRange>) -> Option<()> {
    let handlers = 0x1c64c..0x1c6d4;
    let indices = 0x1c6d4..0x1c730;
    if data[indices.clone()]
        .iter()
        .any(|&slot| usize::from(slot) >= handlers.len() / 4)
    {
        return None;
    }
    ranges.extend([
        stored(0x1c5d8..0x1c5fc,"Selection and signed movement tables loaded at 0x801E7224 and 0x801E7284"),
        stored(0x1c5fc..0x1c624,"Four rows of five halfwords at 0x801E7580..0x801E75D0"),
        stored(indices,"Handler indices selected at 0x801E8CD4, scaled by four for the table at 0x801ED24C before JALR at 0x801E8CF0"),
        stored(0x1c82c..0x1c83c,"Panel coordinate pairs loaded at 0x801E9DC4 and 0x801E9DD0"),
        tiles(data,0x1c868..0x1c8c8,3,MAP)?,
        stored(0x1c960..0x1c98c,"Seven six-byte sort groups and two alignment bytes at 0x801EA240 and 0x801EA2D0"),
        tiles(data,0x1c9f0..0x1ca08,2,MAP)?,
        stored(0x1ca0d..0x1ca10,"Three alignment bytes after the NUL of GENE and before the first aligned menu state object"),
        stored(0x1ca10..0x1ca60,"Small state objects at 0x801D18C4, 0x801D2E20, 0x801D5320, 0x801D6760 and 0x801D7C74. Unreferenced inter-object bytes retained, including TBL at +1CA5C"),
        stored(0x1ca60..0x1cad8,"Panel task pointers and selector state addressed from 0x801D9C1C, 0x801DA588, 0x801DB648 and 0x801DCFE0"),
        stored(0x1cad8..0x1cbd8,"Parallel scratch rows at 0x801E0B84 and 0x801E0B98, 128 bytes apart"),
        stored(0x1cbd8..0x1cc78,"Name address and cursor state at 0x801E468C, save state and card records at 0x801E4F30, 0x801E750C and 0x801E4FE4"),
        stored(0x1cc78..0x1cc90,"Gene selection buffer. 18 byte positions initialized at 0x801EAFF8, with alignment to the next state object"),
        stored(0x1cc90..0x1cce2,"Menu selector and task state through the end of the original entry. References at 0x801D1AC4, 0x801D19C0, 0x801D19B4, 0x801D19D4, 0x801D1A40 and 0x801D1A38"),
    ]);
    zeroes(data, ranges, &[0x1c9d9..0x1c9dc, 0x1c9e1..0x1c9e4])
}
