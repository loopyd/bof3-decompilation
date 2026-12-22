//! Per-field indexed records. Each tuple identifies the storage base,
//! element width, element count and the original reader or writer instruction.

use super::{Image, Role};

mod late;
mod middle;
mod patterns;

impl Image<'_> {
    pub(super) fn field_tables(&mut self, number: usize) -> Option<()> {
        let records: &[(usize, usize, usize, usize)] = match number {
            5 => &[(0xed4, 2, 4, 0x9c), (0xedc, 2, 4, 0xc8)],
            8 => {
                self.padding(14)?;
                self.linker_tail(23, &[0xc])?;
                &[
                    (0x1a74, 1, 12, 0x1ec),
                    (0x1a80, 1, 8, 0x2f4),
                    (0x27f0, 2, 2, 0x16ec),
                    (0x27f4, 4, 1, 0x7c),
                ]
            }
            10 => &[(0xa2c, 2, 4, 0x9c), (0xa34, 2, 4, 0xc8)],
            11 => &[(0x178, 1, 8, 0x80)],
            13 => &[(0x1744, 2, 2, 0x1c)],
            15 => &[(0x14f8, 2, 2, 0x1f8), (0x1504, 2, 2, 0x368)],
            21 => {
                self.padding(7)?;
                &[(0x7b4, 2, 5, 0x84)]
            }
            24 => &[(4, 4, 4, 0x127c), (0x2f00, 4, 1, 0x49c)],
            26 => &[
                (0x7fc, 4, 4, 0x190),
                (0x80c, 4, 4, 0x198),
                (0x20dc, 2, 2, 0x424),
                (0x20e0, 1, 5, 0x6f4),
            ],
            28 => &[(0x1200, 4, 1, 0x140)],
            32 => return self.scene_actor(0x138c, 1, 0x5d0, 0x5f8),
            37 => &[
                (0xf34, 1, 4, 0x48),
                (0xf38, 1, 4, 0x68),
                (0xf3c, 4, 9, 0x8c),
            ],
            38 => &[(0x42c, 1, 8, 0x1e0)],
            39 => &[(0x2018, 4, 4, 0xac)],
            40 => {
                self.scene_actor(0x1d70, 1, 0x34, 0x38)?;
                &[(0x1d60, 1, 16, 0x984), (0x1d84, 4, 4, 0x770)]
            }
            41 => {
                self.numeric(0x1764, 2, 6, 0xb2c, 1)?;
                if self.data.get(0x2a8c..)? != self.data.get(0x16d1..0x16d3)?
                    || self.callback(0x2a88).is_none()
                    || self.referenced(0x2a8c)
                {
                    return None;
                }
                self.mark(0x2a8c..0x2a8e, Role::CopiedPair)?;
                &[
                    (0x16c8, 1, 4, 0xd0),
                    (0x16cc, 1, 4, 0x7c),
                    (0x16d0, 1, 4, 0x88),
                    (0x16d4, 4, 2, 0x3f8),
                    (0x1708, 1, 44, 0x81c),
                    (0x1734, 1, 16, 0x8d8),
                    (0x1744, 2, 8, 0x958),
                    (0x1754, 2, 8, 0x940),
                    (0x1770, 1, 8, 0xc10),
                    (0x2a78, 2, 2, 0xf64),
                ]
            }
            42 => {
                self.prefix_cell(14)?;
                self.numeric(0x26f4, 3, 18, 0xbd8, 1)?;
                self.padding(0x272a)?;
                self.scene_actor(0x2ad0, 3, 0x2550, 0x2554)?;
                &[
                    (0x26c4, 3, 4, 0x33c),
                    (0x26e0, 1, 8, 0x1e8),
                    (0x272c, 1, 8, 0xdb4),
                    (0x274c, 1, 4, 0xeac),
                    (0x2750, 1, 4, 0x102c),
                    (0x2754, 1, 4, 0x10ac),
                    (0x2758, 1, 8, 0x1160),
                    (0x2ac4, 2, 6, 0x11a8),
                    (0x2af8, 4, 1, 0x1650),
                ]
            }
            44 => &[
                (0x13b4, 2, 4, 0x130),
                (0x13bc, 2, 4, 0x18c),
                (0x13c4, 5, 4, 0x7d4),
            ],
            48 => &[
                (0x215c, 3, 4, 0x4f0),
                (0x2178, 2, 4, 0x304),
                (0x2194, 3, 32, 0xff0),
                (0x21f4, 32, 2, 0xfa4),
                (0x2234, 8, 4, 0x10e8),
                (0x226c, 1, 4, 0x1308),
                (0x2270, 1, 4, 0x14ec),
                (0x2274, 1, 4, 0x156c),
                (0x2278, 4, 1, 0x1698),
                (0x227c, 4, 1, 0x16b4),
                (0x2280, 4, 1, 0x16d4),
                (0x2284, 4, 1, 0x17d8),
            ],
            49 => {
                self.padding(0x3032)?;
                &[
                    (0xd8c, 1, 12, 0x890),
                    (0x3008, 6, 7, 0x138),
                    (0x30d4, 2, 2, 0x20),
                    (0x30d8, 2, 2, 0x6c),
                    (0x30dc, 4, 9, 0x5c4),
                ]
            }
            52 => {
                for at in [0x24e8, 0x24f9] {
                    if self.word(at)? != 0x0083_0000
                        || self.word(at + 12)? != 0xffff_8800
                        || self.data.get(at + 16)? != &3
                        || self.referenced(at)
                    {
                        return None;
                    }
                }
                self.aligned(0x24e8, 0x250a, 0x250c, Role::StoredActor)?;
                &[(0x250c, 4, 2, 0x1174), (0x2514, 5, 4, 0x1244)]
            }
            53 => &[(0xa3c, 2, 6, 0x2c)],
            57 => &[
                (0x1efc, 2, 6, 0x1c),
                (0x1f08, 1, 8, 0x6c),
                (0x1f10, 1, 7, 0xec),
            ],
            60 => &[(0x738, 2, 6, 0x380), (0x744, 2, 4, 0x3ec)],
            67 => &[
                (0x1a44, 1, 8, 0x13bc),
                (0x1a4c, 1, 8, 0x16e0),
                (0x1a54, 1, 12, 0x18d8),
                (0x2784, 2, 6, 0x121c),
                (0x2790, 2, 6, 0x1268),
                (0x279c, 2, 2, 0x1294),
                (0x27a0, 4, 1, 0x60),
                (0x27a4, 4, 1, 0x74),
            ],
            68 => &[
                (0x13e4, 1, 16, 0x204),
                (0x1460, 1, 12, 0xe54),
                (0x146c, 1, 12, 0x117c),
                (0x2164, 2, 2, 0xc34),
                (0x2168, 2, 2, 0xc84),
                (0x21d4, 4, 4, 0xfc0),
                (0x21ec, 4, 4, 0x10d4),
                (0x21fc, 4, 1, 0x20c),
                (0x2200, 4, 1, 0x250),
                (0x2204, 4, 1, 0x240),
                (0x2208, 4, 1, 0x248),
                (0x220c, 4, 1, 0x228),
                (0x2210, 4, 1, 0x230),
                (0x2214, 4, 1, 0x238),
            ],
            69 => &[(0x11f8, 4, 4, 0xac)],
            75 => return self.action_groups(),
            77 => return self.projection(),
            78 => &[(0x1584, 2, 2, 0x194)],
            79 => &[(0x2070, 2, 6, 0x138), (0x2084, 4, 4, 0x2cc)],
            80..=144 => return self.middle_fields(number),
            145..=199 => return self.late_fields(number),
            _ => &[],
        };
        self.arrays(records)
    }

    pub(super) fn prefix_cell(&mut self, end: usize) -> Option<()> {
        self.padding(end)?;
        let at = end.checked_next_multiple_of(4)?;
        if self.word(at)? != 0 || self.callback(at + 4).is_none() {
            return None;
        }
        self.mark(at..at + 4, Role::Alignment)
    }

    fn action_groups(&mut self) -> Option<()> {
        self.linker_tail(0x9f, &[0xef])?;
        self.scene_actor(0x2bb0, 5, 0x754, 0x758)?;
        self.operand(0x1614, 0x2c58)?;
        self.operand(0x15cc, 0x2c5c)?;
        let mut start = 0x2c34;
        for row in (0x2c58..0x2c70).step_by(8) {
            if self.pointer(row)? != start {
                return None;
            }
            let count = self.word(row + 4)?;
            if count == 0 || !count.is_multiple_of(2) {
                return None;
            }
            start += count as usize * 2;
        }
        if start != 0x2c58 {
            return None;
        }
        self.mark(0x2c34..0x2c70, Role::ActionGroups)?;
        self.arrays(&[
            (0x2c10, 1, 8, 0x82c),
            (0x2c70, 1, 16, 0x15a4),
            (0x2c80, 1, 16, 0x15f4),
            (0x2c90, 1, 16, 0x164c),
            (0x2ca0, 1, 32, 0x19cc),
            (0x2cc0, 4, 1, 0xd68),
            (0x2cc4, 2, 1, 0x108c),
            (0x2cc6, 1, 4, 0xd60),
            (0x2cca, 2, 1, 0xe58),
            (0x2ccc, 2, 1, 0xde8),
            (0x2cce, 2, 1, 0x130),
            (0x2cd0, 4, 1, 0x65c),
        ])
    }

    fn projection(&mut self) -> Option<()> {
        let start = self.pointer(0x3ed0 + 0x38)?;
        if start != 0x36f4 {
            return None;
        }
        for (i, &word) in self
            .data
            .get(start..start + 32)?
            .as_chunks::<2>()
            .0
            .iter()
            .enumerate()
        {
            if u16::from_le_bytes(word) != if matches!(i, 0 | 3 | 6) { 0x1000 } else { 0 } {
                return None;
            }
        }
        if self.word(start + 32)? != 0xe00 || self.word(start + 36)? != 0x1000_0000 {
            return None;
        }
        self.mark(start..start + 40, Role::Projection)?;
        self.linker_tail(0x3f6a, b"ak")?;
        self.arrays(&[
            (0x3678, 1, 5, 0x2178),
            (0x367d, 1, 7, 0x21d8),
            (0x3698, 1, 8, 0x2464),
            (0x36a0, 1, 8, 0x2620),
            (0x36cc, 4, 4, 0x2be8),
            (0x36dc, 4, 4, 0x2c18),
            (0x36ec, 1, 8, 0x3240),
            (0x3f14, 4, 2, 0x2cd4),
            (0x3f1c, 2, 6, 0x2df4),
            (0x3f28, 1, 8, 0x2ee8),
            (0x3f30, 1, 8, 0x2f68),
            (0x3f38, 1, 8, 0x303c),
            (0x3f40, 1, 8, 0x30bc),
            (0x3f48, 1, 8, 0x313c),
            (0x3f50, 1, 8, 0x33c0),
            (0x3f58, 1, 8, 0x3440),
            (0x3f60, 2, 5, 0x3528),
            (0x3f6c, 4, 1, 0x534),
            (0x3f70, 4, 1, 0x544),
            (0x3f74, 4, 1, 0x554),
        ])
    }
}
