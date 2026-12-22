//! Resident field overlay and its separately loaded callback targets.

use super::{AREA, Entry, GAME, Image, NontextRange, Role, SCENARIO, area, layout};
use crate::game::{NAME_TABLES, PAYLOAD_SIZE};

pub(super) const CODE: std::ops::Range<usize> = 0x81c..0x322c0;

pub(super) fn overlay_call(at: usize, address: u32) -> bool {
    let target = match GAME + at as u32 {
        0x8019_77ec | 0x8019_8470 => 0x801f_03d0,
        0x8019_8504 => 0x801d_e1c0,
        0x8019_8578 => 0x801e_0bd0,
        0x8019_8614 | 0x8019_8694 => 0x801e_0c40,
        0x8019_9378 => 0x801d_1740,
        0x8019_93d8 => 0x801d_0ea0,
        0x8019_93f8 => 0x801d_0d9c,
        0x8019_9420 => 0x801d_0d80,
        0x8019_96e4 => 0x801d_7ad0,
        0x8019_97d4 => 0x801d_5634,
        0x8019_98c4 => 0x801d_50e8,
        0x8019_a348 => 0x801f_53d4,
        0x8019_a358 => 0x801f_5918,
        0x8019_f86c => 0x801f_2dcc,
        0x8019_f884 => 0x801f_41d8,
        0x8019_f89c => 0x801f_4cd0,
        0x8019_f8b4 => 0x801f_3628,
        0x8019_f8cc => 0x801f_3868,
        0x801a_7d64 => 0x801d_0c18,
        0x801a_7d88 => 0x801d_25d8,
        0x801a_8788 => 0x801f_2c64,
        0x801a_879c => 0x801f_4a18,
        0x801a_87b0 => 0x801f_2ce4,
        0x801a_87c4 => 0x801f_2cc0,
        0x801a_87d8 => 0x801f_2e80,
        0x801a_87ec => 0x801f_3f68,
        0x801a_87fc => 0x801f_2c04,
        0x801a_8810 => 0x801f_2c98,
        0x801a_8824 => 0x801f_3a6c,
        0x801a_8838 => 0x801f_3210,
        0x801a_884c => 0x801f_3cd4,
        0x801a_8860 => 0x801f_3944,
        0x801a_8874 => 0x801f_2db4,
        0x801a_8888 => 0x801f_5208,
        0x801a_889c => 0x801f_42f4,
        0x801a_88b0 => 0x801f_3d78,
        0x801a_88c4 => 0x801f_43dc,
        0x801a_88d8 => 0x801f_2c9c,
        0x801a_88ec => 0x801f_2f58,
        0x801a_8900 => 0x801f_53a4,
        0x801a_8914 => 0x801f_3cf0,
        0x801a_8928 => 0x801f_4cc4,
        0x801a_893c => 0x801f_4fa4,
        0x801a_8950 => 0x801f_3f2c,
        0x801a_8964 | 0x801a_8978 | 0x801a_898c | 0x801a_89a0 | 0x801a_89b4 | 0x801a_89c8
        | 0x801a_89dc | 0x801a_89f0 | 0x801a_8a04 | 0x801a_8a18 => 0x801f_33e4,
        0x801a_8a2c => 0x801f_3658,
        0x801a_8a40 => 0x801f_3118,
        0x801a_8a54 => 0x801f_315c,
        0x801a_8a68 => 0x801f_41f4,
        0x801a_8c24 => 0x801f_3400,
        0x801a_8c34 => 0x801f_4c28,
        0x801a_8c44 => 0x801f_4140,
        0x801a_8c54 => 0x801f_4108,
        0x801a_8c64 => 0x801f_48b4,
        0x801a_8c74 => 0x801f_3a28,
        0x801a_8c84 => 0x801f_3ebc,
        0x801a_8c94 => 0x801f_4df8,
        0x801b_3c14 => 0x801f_45bc,
        0x801b_3c24 => 0x801f_4b00,
        _ => return false,
    };
    target == address
}

impl Image<'_> {
    fn records(&mut self) -> Option<()> {
        for &(_, offset, count, stride) in NAME_TABLES {
            let first = offset.checked_sub(0x800)?;
            for row in (first..first + count * stride).step_by(stride) {
                self.mark(row + 12..row + stride, Role::NameMetadata)?;
            }
        }
        let stock = self.data.get(0x34a8c..0x34f0a)?;
        let (shops, []) = stock.as_chunks::<23>() else {
            return None;
        };
        if shops.len() != 50 {
            return None;
        }
        for shop in shops {
            let count = usize::from(shop[0]);
            for &[category, id] in shop.get(1..1 + count * 2)?.as_chunks::<2>().0 {
                let table = match category {
                    0 => 0,
                    1..=3 => usize::from(category) + 1,
                    _ => return None,
                };
                if usize::from(id) >= NAME_TABLES[table].2 {
                    return None;
                }
            }
        }
        self.mark(0x34a8c..0x34f0a, Role::Inventory)?;
        self.aligned(0x34f0a, 0x34f0a, 0x34f0c, Role::Alignment)?;
        if self.word(0x801a_de50 - GAME as usize)? != 0x9422_b8dc {
            return None;
        }
        let levels = self.data.get(0x360dc..0x37684)?;
        for (character, table) in levels.as_chunks::<792>().0.iter().enumerate() {
            let mut previous = 0;
            for (index, row) in table.as_chunks::<8>().0.iter().enumerate() {
                let amount = u16::from_le_bytes([row[0], row[1]]);
                if character == 6 && index == 98 {
                    if *row != [0; 8] {
                        return None;
                    }
                } else if (index == 0) != (amount == 0) || amount < previous || row[7] != 0 {
                    return None;
                }
                previous = amount;
            }
        }
        self.mark(0x360dc..0x37684, Role::Growth)
    }

    fn scenario_directories(&mut self) -> Option<()> {
        for (index, layout) in layout::SCENARIOS.iter().enumerate() {
            let layout::Owner::Scenario(tables) = layout.owner else {
                return None;
            };
            for (column, base) in [0x32c54, 0x37cc0, 0x37d10].into_iter().enumerate() {
                let address = tables.get(column).map_or(0, |&at| SCENARIO + at as u32);
                let at = base + index * 4;
                if self.word(at)? != address {
                    return None;
                }
                self.mark(at..at + 4, Role::OverlayDispatch)?;
            }
        }
        Some(())
    }

    fn overlay_callbacks(&mut self, start: usize, end: usize) -> Option<()> {
        for at in (start..end).step_by(4) {
            let target = self.word(at)?;
            if self.callback(at).is_some() {
                self.mark(at..at + 4, Role::Callback)?;
            } else if target.is_multiple_of(4)
                && matches!(target,
                0x8011_7004|0x8011_7610|0x8011_7a30|0x8011_7bf4|
                0x801d_0c04..=0x801d_42a0|0x801d_9b14|0x801e_0bd0|0x801e_0c20|0x801e_1680|0x801e_3e88|
                0x801f_1294..=0x801f_9dbc)
            {
                self.mark(at..at + 4, Role::OverlayDispatch)?;
            } else {
                return None;
            }
        }
        Some(())
    }

    fn dispatch(&mut self) -> Option<()> {
        for (pc, word) in [
            (0x8019_a104, 0x2631_7c70),
            (0x8019_a15c, 0x0040_f809),
            (0x8019_a1ac, 0x9022_7f74),
            (0x8019_f9b0, 0x8c22_81dc),
            (0x8019_fca8, 0x24c6_81e0),
            (0x801a_02fc, 0x2484_8384),
            (0x801a_7848, 0x8c22_8454),
            (0x801a_7cc8, 0x8c22_84bc),
            (0x801a_86f0, 0x8c22_85f0),
            (0x801a_8cd4, 0x9022_86f8),
            (0x801a_8d08, 0x8c22_86fc),
            (0x801a_4d34, 0x9022_8444),
            (0x801a_c994, 0x9022_87fc),
        ] {
            if self.word((pc - GAME) as usize)? != word {
                return None;
            }
        }
        self.scenario_directories()?;
        for (start, end) in [
            (0x32308, 0x32350),
            (0x32354, 0x32374),
            (0x3237c, 0x323bc),
            (0x32470, 0x3275c),
            (0x378ac, 0x378e8),
            (0x32dc4, 0x32df0),
            (0x329dc, 0x32b80),
            (0x32cbc, 0x32dbc),
            (0x32df0, 0x32ef8),
        ] {
            self.overlay_callbacks(start, end)?;
        }
        for index in 0..11 {
            let at = 0x32774 + 28 * index;
            let key = 0x32b84 + 2 * index;
            let selector = self.word(at)?;
            if selector >= 200 || selector != self.word(key)? & 0xffff {
                return None;
            }
            self.mark(at..at + 4, Role::OverlayDispatch)?;
            self.mark(key..key + 2, Role::OverlayDispatch)?;
            let selected = &layout::AREAS[selector as usize];
            for slot in (at - 24..at - 4).step_by(4) {
                let address = self.word(slot)?;
                if !(selector == 104 && matches!(slot, 0x32808 | 0x3280c) && address == 0) {
                    let offset = address.checked_sub(AREA)? as usize;
                    if !offset.is_multiple_of(4) || !selected.code.contains(&offset) {
                        return None;
                    }
                }
                self.mark(slot..slot + 4, Role::OverlayDispatch)?;
            }
            let market = super::market::market(selector as usize)?;
            if self.word(at - 4)? != market.coordinates() {
                return None;
            }
            self.mark(at - 4..at, Role::OverlayDispatch)?;
        }
        for pair in (0x32ef8..0x32fd8).step_by(8) {
            if self.word(pair)? >= 200 {
                return None;
            }
            self.mark(pair..pair + 4, Role::OverlayDispatch)?;
            self.overlay_callbacks(pair + 4, pair + 8)?;
        }
        if self.data.get(0x32c44..0x32c54)? != area::ACTOR_WIDTHS
            || self.data.get(0x32ffc..0x330fc)? != area::LABEL_WIDTHS
        {
            return None;
        }
        self.mark(0x32c44..0x32c54, Role::ScriptWidths)?;
        self.mark(0x32ffc..0x330fc, Role::ScriptWidths)
    }
    pub(super) fn optional_game_callback(&self, at: usize) -> bool {
        let words: &[u32] = match at {
            0xa5c8 => &[
                0x8c22_f974,
                0,
                0x8c42_0040,
                0,
                0x1040_0003,
                0,
                0x0040_f809,
                0,
            ],
            0x12284 => &[
                0x8c42_0010,
                0x3c12_1f80,
                0x8e52_0044,
                0x1040_0005,
                0x2403_ffff,
                0x3204_ffff,
                0x0040_f809,
                0x3225_ffff,
            ],
            _ => return false,
        };
        words
            .iter()
            .enumerate()
            .all(|(i, &w)| self.word(at - 24 + 4 * i) == Some(w))
    }

    pub(super) fn game_switch(&mut self, at: usize) -> Option<()> {
        let (setup, start, count, high, low) = match at {
            0x1134 => (0x10d0, 0x1c, 5, 0x3c18_8019, 0x2718_581c),
            0xee8c => (0xee54, 0xc4, 11, 0x3c11_8019, 0x2631_58c4),
            0xef38 => (0xeefc, 0xf4, 11, 0x3c11_8019, 0x2631_58f4),
            0xf0a4 => (0xf068, 0x124, 11, 0x3c12_8019, 0x2652_5924),
            _ => return None,
        };
        if self.word(setup - 4)? != high
            || self.word(setup)? != low
            || self.word(at - 4)? != 0
            || self.word(at)? != 0x0040_0008
            || self.word(at + 4)? != 0
        {
            return None;
        }
        if count == 5 {
            if self.word(0x10ec)? != 0x01f8_6821
                || self.word(0x1110)? != 0x2c82_0005
                || self.word(at - 8)? != 0x8da2_0000
            {
                return None;
            }
        } else if self.word(at - 28)? != 0x2c62_000b
            || self.word(at - 16)? != 0x0003_1080
            || self.word(at - 12)?
                != if start == 0x124 {
                    0x0052_1021
                } else {
                    0x0051_1021
                }
            || self.word(at - 8)? != 0x8c42_0000
        {
            return None;
        }
        for i in 0..count {
            self.callback(start + i * 4)?;
        }
        self.mark(start..start + count * 4, Role::Callback)
    }
}

pub(super) fn classify(entry: Entry, data: &[u8]) -> Option<Vec<NontextRange>> {
    let code = match (entry.index, entry.check_word, data.len()) {
        (0, 0x1e, PAYLOAD_SIZE) => CODE,
        (0, 0x1c0, 4) => 4..4,
        _ => return None,
    };
    let mut image = Image {
        data,
        base: GAME,
        code,
        roles: vec![Role::Unknown; data.len()],
    };
    if image.word(0)? != entry.check_word {
        return None;
    }
    image.mark(0..4, Role::Check)?;
    if !image.code.is_empty() {
        image.native()?;
        image.records()?;
        image.dispatch()?;
        image.prefix_ends()?;
        image.game_tables()?;
    }
    Some(image.ranges())
}

impl Image<'_> {
    fn paired_handlers(&mut self) -> Option<()> {
        for (at, pc) in [(0x37964, 0x1deb0), (0x379d8, 0x1d478)] {
            if self.operand(pc, at)? != 4
                || self.word(pc + 4)? != 0
                || self.word(pc + 8)? != 0x0040_f809
                || self.word(pc + 12)? != 0
            {
                return None;
            }
        }
        for i in 0..19 {
            let first = self.word(0x37964 + i * 4)?;
            let second = self.word(0x379d8 + i * 4)?;
            if !second.is_multiple_of(4)
                || !(0x801c_e404..0x801d_0c00).contains(&second)
                || second + 0x44 != first
            {
                return None;
            }
        }
        self.mark(0x37964..0x379b0, Role::OverlayDispatch)?;
        self.mark(0x379d8..0x37a24, Role::OverlayDispatch)
    }

    fn game_tables(&mut self) -> Option<()> {
        self.paired_handlers()?;
        for end in [
            0x63, 0x70f, 0x795, 0x7bf, 0x32439, 0x32443, 0x3244a, 0x32453, 0x3245a, 0x32b9a,
        ] {
            self.padding(end)?;
        }
        self.arrays(&[
            (0x7e0, 1, 12, 0x2c834),
            (0x7ec, 1, 12, 0x2d404),
            (0x7f8, 4, 7, 0x2d644),
            (0x814, 4, 2, 0x2d898),
            (0x322c0, 8, 3, 0xb18),
            (0x322d8, 8, 4, 0x1404),
            (0x322f8, 8, 2, 0x1690),
            (0x32350, 1, 4, 0x2104),
            (0x32374, 2, 4, 0x230c),
            (0x323bc, 12, 2, 0x4580),
            (0x323d4, 12, 2, 0x45a0),
            (0x3289c, 1, 8, 0x4d14),
            (0x32908, 8, 3, 0x5794),
            (0x3298c, 1, 12, 0x87d0),
            (0x32b80, 1, 4, 0xa800),
            (0x32c04, 4, 8, 0xd030),
            (0x32c24, 2, 3, 0xdb30),
            (0x32c2a, 2, 5, 0xdaf4),
            (0x32cac, 1, 16, 0x12480),
            (0x32dbc, 1, 8, 0x126cc),
            (0x32fd8, 12, 3, 0x13cf0),
            (0x33138, 1, 4, 0x18160),
            (0x3313c, 4, 10, 0x429c),
            (0x37684, 4, 62, 0x19a80),
            (0x3777c, 4, 53, 0x19a94),
            (0x37850, 1, 16, 0x1a06c),
            (0x37860, 1, 12, 0x1a170),
            (0x3786c, 2, 16, 0x20418),
            (0x3788c, 2, 16, 0x1c6c8),
            (0x378f4, 2, 4, 0x1b950),
            (0x379b8, 2, 8, 0x1e52c),
            (0x379c8, 1, 4, 0x1fe40),
            (0x379cc, 1, 12, 0x209cc),
            (0x37a24, 4, 10, 0x20c2c),
            (0x37a4c, 8, 10, 0x20d08),
            (0x37a9c, 3, 2, 0x20d50),
            (0x37aa4, 1, 12, 0x20e40),
            (0x37c58, 2, 4, 0x29970),
            (0x37c60, 2, 12, 0x29508),
            (0x37c78, 1, 4, 0x29610),
            (0x37c7c, 8, 4, 0x2aff8),
            (0x37cac, 4, 5, 0x2b93c),
            (0x37d60, 1, 8, 0x2e6a0),
            (0x37dbc, 2, 49, 0x314ac),
            (0x37e20, 8, 36, 0x31454),
            (0x37f40, 8, 6, 0x30d58),
            (0x37f70, 1, 8, 0x31350),
            (0x37f78, 4, 5, 0x31bb4),
            (0x37f8c, 4, 56, 0x322a4),
            (0x3806c, 2, 42, 0x25c4),
        ])?;
        self.padding(0x37aa2)?;
        self.padding(0x37e1e)?;
        for (at, pc) in [
            (0x380c0, 0x309ac),
            (0x380c4, 0x30b34),
            (0x380c8, 0x3091c),
            (0x380cc, 0x3099c),
            (0x380d0, 0x308f0),
            (0x38144, 0x30be4),
            (0x38150, 0x30c08),
            (0x38154, 0x2334),
        ] {
            self.operand(pc, at)?;
        }
        if self.data.get(0x380c0..0x38158)?.iter().any(|&b| b != 0) {
            return None;
        }
        self.mark(0x380c0..0x38158, Role::Workspace)?;
        self.game_directions()
    }

    fn game_directions(&mut self) -> Option<()> {
        for (pos, row) in self
            .data
            .get(0x32b9c..0x32bbc)?
            .as_chunks::<16>()
            .0
            .iter()
            .enumerate()
        {
            let entries = row.as_chunks::<2>().0;
            if entries[0] != [4, 0]
                || entries[4] != [0, 0]
                || entries[2] != [2, 0]
                || entries
                    .iter()
                    .any(|&[direction, mirror]| direction > 6 || mirror > 1)
                || !(1..4).all(|i| {
                    entries[i][0] == entries[8 - i][0]
                        && entries[i][1] == 0
                        && entries[8 - i][1] == 1
                })
                || pos == 0 && row != self.data.get(0x3786c..0x3787c)?
            {
                return None;
            }
        }
        self.mark(0x32b9c..0x32bbc, Role::StoredNumeric)?;
        for circle in self.data.get(0x37b84..0x37c04)?.as_chunks::<64>().0 {
            let cells = circle.as_chunks::<4>().0;
            for j in 0..8 {
                let value = i32::from_le_bytes(cells[j]);
                if value.unsigned_abs() > 2 << 16
                    || value & 0xffff != 0
                    || i32::from_le_bytes(cells[j + 8]) != -value
                {
                    return None;
                }
            }
        }
        self.mark(0x37b84..0x37c04, Role::StoredNumeric)?;
        self.operand(0x26678, 0x37c04)?;
        self.callback(0x37c24)?;
        self.callback(0x37c3c)?;
        if self.data.get(0x37c28..0x37c3c)?.iter().any(|&b| b != 0) {
            return None;
        }
        self.mark(0x37c28..0x37c3c, Role::Alignment)?;
        if self.word(0x37d84)? != 0 || self.word(0x37d88)? != 0x101 {
            return None;
        }
        for (n, block) in (2u8..=4).zip(self.data.get(0x37d8c..0x37dbc)?.as_chunks::<16>().0) {
            let m = n - 1;
            if *block != [n, m, 0, 0, m, n, 0, 0, n, m, m, n, n, n, 0, 0] {
                return None;
            }
        }
        self.mark(0x37d84..0x37dbc, Role::StoredNumeric)
    }
}
