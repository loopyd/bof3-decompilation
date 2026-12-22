//! Per-effect numeric inputs to BATTLE entry 15 callbacks.

use super::{Image, Role};

impl Image<'_> {
    pub(super) fn effect_data(&mut self, id: u32) -> Option<()> {
        let rows: &[(usize, usize, usize, usize)] = match id {
            0x145 => &[(0x10, 2, 4, 0x654)],
            0x146 => return self.combo(),
            0x147 => &[
                (0x1210, 3, 12, 0x424),
                (0x1234, 1, 12, 0x1150),
                (0x1240, 2, 12, 0x58c),
            ],
            0x148 => &[(0x1e30, 2, 4, 0x95c)],
            0x149 => &[(0xcb0, 12, 3, 0x60c)],
            0x14c => &[(0x17d4, 1, 4, 0xc6c)],
            0x14d => &[(0x2a40, 2, 2, 0x1ca4)],
            0x14f => &[(0x3004, 8, 3, 0x233c)],
            0x150 => &[(0x12c4, 1, 9, 0x108c)],
            0x152 => &[(0xdc0, 1, 16, 0x780)],
            0x153 => &[
                (0x1804, 8, 1, 0x14fc),
                (0x180c, 8, 1, 0xbb4),
                (0x1814, 8, 1, 0xfc0),
                (0x181c, 1, 8, 0x1f4),
            ],
            0x154 => &[
                (0x1074, 4, 22, 0x990),
                (0x10cc, 4, 22, 0x8c8),
                (0x1124, 1, 25, 0x898),
            ],
            0x156 => &[
                (0xf74, 4, 22, 0x710),
                (0xfcc, 4, 22, 0x648),
                (0x1024, 1, 25, 0x618),
            ],
            0x157 => &[(0x109c, 2, 4, 0xb60)],
            0x158 => return self.short_slots(0x1e38, 0x498),
            0x15c => &[(0xe90, 1, 12, 0x14c), (0xea0, 8, 10, 0x428)],
            0x15e => &[(0x1948, 1, 8, 0x248)],
            0x162 => &[(0xedc, 1, 3, 0x9e8)],
            0x163 => &[(0x23d4, 3, 4, 0x194)],
            0x164 => &[(0x1a5c, 4, 4, 0x4d0)],
            0x165 => return self.point_atlas(),
            0x166 => &[
                (0x1fa4, 3, 16, 0x1788),
                (0x1fd4, 3, 16, 0x1a70),
                (0x2004, 3, 4, 0x1d58),
            ],
            0x167 => &[
                (0x181c, 2, 16, 0xf74),
                (0x183c, 1, 4, 0xfd0),
                (0x2454, 4, 1, 0xac),
            ],
            0x168 => &[
                (0x278c, 2, 4, 0x1938),
                (0x27a4, 4, 4, 0x23d4),
                (0x3cb4, 4, 1, 0x158c),
            ],
            0x169 => &[(0x908, 1, 8, 0x308)],
            0x16a => &[(0x148c, 12, 3, 0xe50), (0x14b0, 1, 4, 0xc84)],
            0x16c => {
                self.numeric(0x1098, 12, 1, 0x544, 7)?;
                &[(0x10a4, 6, 6, 0xa64)]
            }
            0x16d => &[(0x1934, 2, 2, 0x11a0)],
            0x16e..=0x170 => &[
                (0x14bc, 4, 40, 0x904),
                (0x155c, 3, 20, 0x11c0),
                (0x1598, 1, 8, 0x258),
                (0x15a0, 1, 8, 0x318),
                (0x15a8, 1, 8, 0xa20),
                (0x2bb4, 4, 1, 0xec),
            ],
            0x171 => &[
                (0x19a4, 4, 40, 0xcec),
                (0x1a44, 3, 8, 0x15a8),
                (0x1a5c, 1, 4, 0x598),
                (0x1a60, 1, 4, 0x658),
                (0x1a64, 1, 4, 0xe08),
                (0x35f0, 4, 1, 0xcc),
            ],
            0x172 => &[
                (0x1890, 4, 40, 0xcd8),
                (0x1930, 3, 8, 0x1594),
                (0x1948, 1, 4, 0x584),
                (0x194c, 1, 4, 0x644),
                (0x1950, 1, 4, 0xdf4),
                (0x34dc, 4, 1, 0xcc),
            ],
            0x174 => &[(0x189c, 1, 4, 0x8f8)],
            0x175 => &[
                (0x1c9c, 4, 2, 0x9ec),
                (0x1ca4, 4, 5, 0xd60),
                (0x1cb8, 4, 3, 0x7cc),
            ],
            0x176 => &[
                (0x16dc, 4, 16, 0x974),
                (0x171c, 4, 16, 0x9e8),
                (0x177c, 4, 16, 0x15e8),
            ],
            0x178 => &[
                (0x209c, 3, 16, 0x18fc),
                (0x20cc, 3, 16, 0x1be4),
                (0x20fc, 3, 4, 0xbc0),
                (0x2108, 3, 4, 0xe8c),
            ],
            0x179 => &[
                (0x2274, 3, 16, 0x1a28),
                (0x22a4, 3, 16, 0x1d0c),
                (0x22d4, 3, 4, 0xce4),
                (0x22e0, 3, 4, 0xfb0),
            ],
            0x17b => &[(0x1948, 1, 4, 0x163c)],
            0x17c => &[(0x13e0, 3, 24, 0x1034), (0x143c, 4, 8, 0xef0)],
            0x181 => return self.stored_matrix(),
            0x182 => &[
                (0x1808, 8, 16, 0x420),
                (0x1888, 1, 16, 0x720),
                (0x1898, 1, 16, 0x13c),
            ],
            0x187 => &[(0x10c0, 2, 16, 0x880), (0x10e0, 2, 4, 0xa38)],
            0x188 => return self.surface_buffers(),
            0x189 => &[(0x1bac, 12, 2, 0xfe0)],
            0x18a => &[(0x1ca8, 8, 8, 0x1d4)],
            0x18b => &[
                (0x144c, 4, 4, 0x4ac),
                (0x145c, 3, 8, 0x7e8),
                (0x1480, 2, 16, 0x1298),
            ],
            0x18c => &[
                (0xdd4, 2, 16, 0xb0c),
                (0xdf4, 1, 4, 0xb68),
                (0x19f8, 4, 1, 0x98),
            ],
            0x18f => return self.point_buffers(),
            0x190 => &[(0x18a4, 8, 6, 0x1464)],
            0x192 => &[(0x1fa4, 4, 2, 0xc18), (0x1fb8, 2, 4, 0x1298)],
            0x193 => &[(0x25f4, 8, 2, 0x564), (0x2604, 8, 3, 0xc28)],
            0x198 => &[
                (0x20e4, 12, 3, 0x173c),
                (0x2108, 1, 4, 0x1e40),
                (0x210c, 1, 8, 0x13a0),
            ],
            0x19b => &[(0x116c, 2, 4, 0xa00)],
            0x19e => &[(0x2698, 2, 8, 0x1b60), (0x36bc, 4, 1, 0x98)],
            0x1a0 => &[(0xe6c, 2, 6, 0x794)],
            0x1a1 => {
                self.numeric(0x3014, 8, 2, 0x1e28, 7)?;
                &[
                    (0x3038, 1, 16, 0x25d8),
                    (0x3054, 1, 32, 0x295c),
                    (0x3074, 1, 32, 0x29e0),
                    (0x38e0, 4, 1, 0x150),
                ]
            }
            0x1a7 => &[(0x824, 12, 3, 0x35c)],
            0x1a8 => &[(0xdd0, 12, 3, 0x848)],
            0x1a9 => &[
                (0xe9c, 4, 4, 0xcc),
                (0xeac, 2, 4, 0xf8),
                (0xeb4, 4, 16, 0xab4),
                (0xef4, 4, 8, 0xabc),
                (0xf14, 4, 7, 0x914),
            ],
            0x1aa => &[(0x38d0, 2, 16, 0x1f74)],
            0x1ac => &[(0xb6c, 3, 8, 0x49c)],
            0x1af | 0x1b2 => &[
                (0x14b8, 4, 40, 0x900),
                (0x1558, 3, 20, 0x11bc),
                (0x1594, 1, 8, 0x25c),
                (0x159c, 1, 8, 0x31c),
                (0x15a4, 1, 8, 0xa1c),
                (0x2bb0, 4, 1, 0xec),
            ],
            0x1b0 => &[(0xb00, 3, 8, 0x494)],
            0x1b4 => &[(0x1f9c, 2, 8, 0x1dd0)],
            0x1b5 => return self.short_slots(0x1db0, 0x4a8),
            0x1b7 => &[(0x478, 1, 8, 0x1bc)],
            0x1b8 => {
                self.numeric(0xb80, 8, 2, 0x9ec, 7)?;
                &[(0xb90, 1, 8, 0x74)]
            }
            0x1b9 => &[(0xde8, 1, 24, 0x2c4)],
            0x1bc => &[(0x1050, 4, 4, 0x934)],
            0x1bd => &[(0x178c, 3, 4, 0xcc4)],
            0x1be => &[
                (0x2058, 1, 4, 0x864),
                (0x205c, 1, 4, 0x8a4),
                (0x2068, 4, 4, 0x1320),
            ],
            0x1bf => {
                self.operand(0x284, 0x524)?;
                self.operand(0x44c, 0x53c)?;
                return self.atlas(0x524, 13);
            }
            _ => &[],
        };
        self.arrays(rows)
    }

    fn combo(&mut self) -> Option<()> {
        self.arrays(&[
            (0x1e78, 3, 4, 0xcc4),
            (0x1e84, 1, 20, 0x310),
            (0x1e98, 1, 4, 0x3a4),
            (0x1ed4, 1, 4, 0x18c8),
            (0x1f04, 1, 12, 0x1078),
            (0x1f10, 8, 5, 0x1c4c),
        ])?;
        self.operand(0x15ec, 0x1e9c)?;
        if self.data.get(0x1e9c..0x1ea0)? != [9, 5, 4, 4] {
            return None;
        }
        self.mark(0x1e9c..0x1ea0, Role::CaptionLayout)?;
        for (row, capacity) in [13, 6, 5, 5].into_iter().enumerate() {
            let end = 0x1ea0 + 13 * (row + 1);
            let tail = end - 13 + capacity;
            if !self
                .data
                .get(tail..end)?
                .iter()
                .copied()
                .eq(1..=u8::try_from(end - tail).ok()?)
            {
                return None;
            }
            self.mark(tail..end, Role::CaptionLayout)?;
        }
        Some(())
    }

    fn atlas(&mut self, start: usize, count: usize) -> Option<()> {
        let end = start + 4 * count;
        if self
            .data
            .get(start..end)?
            .as_chunks::<2>()
            .0
            .iter()
            .any(|&v| {
                let coord = u16::from_le_bytes(v);
                coord > 240 || !coord.is_multiple_of(12)
            })
        {
            return None;
        }
        self.mark(start..end, Role::Atlas)
    }

    fn point_atlas(&mut self) -> Option<()> {
        if self.data.get(0x1f81..0x1f88)? != b"\0\0\0GET\0"
            || self
                .data
                .as_chunks::<4>()
                .0
                .iter()
                .any(|&word| u32::from_le_bytes(word) == 0x801f_0b84)
            || self
                .code
                .clone()
                .step_by(4)
                .any(|pc| self.word(pc).is_some_and(|w| w as u16 == 0x0b84))
        {
            return None;
        }
        self.mark(0x1f84..0x1f88, Role::StoredLiteral)?;
        for end in [0x1f69, 0x1f72, 0x1f79, 0x1f82, 0x1f8a] {
            self.padding(end)?;
        }
        self.operand(0x1114, 0x1f9a)?;
        self.atlas(0x1f98, 6)
    }

    fn short_slots(&mut self, slots: usize, site: usize) -> Option<()> {
        for i in 0..4 {
            if self.operand(site + 24 * i, slots + 2 * i)? != 2 {
                return None;
            }
        }
        if self.word(self.code.end)? != 0x0006_0002
            || self
                .data
                .get(slots..slots + 32 * 8)?
                .iter()
                .any(|&b| b != 0)
        {
            return None;
        }
        self.mark(self.code.end..self.code.end + 4, Role::StoredNumeric)?;
        self.mark(slots..slots + 32 * 8, Role::Workspace)
    }

    fn stored_matrix(&mut self) -> Option<()> {
        let matrix = self.data.get(0x1a2c..0x1a54)?;
        if matrix[..2] != 0x0c18u16.to_le_bytes()
            || matrix[..2] != matrix[6..8]
            || matrix[6..8] != matrix[12..14]
            || self.word(0x1a4c)? != 0x0a00
            || self.word(0x1a50)? != 0x1000_0000
            || ![2..6, 8..12, 14..32]
                .into_iter()
                .all(|range| matrix[range].iter().all(|&v| v == 0))
            || self.word(0x1f4)? != 0x2e02_000c
        {
            return None;
        }
        self.mark(0x1a2c..0x1a54, Role::StoredNumeric)?;
        self.numeric(0x1a5c, 60, 1, 0xec, 0)
    }

    fn surface_buffers(&mut self) -> Option<()> {
        self.arrays(&[(0x2094, 2, 4, 0x14c), (0x209c, 1, 32, 0x6d8)])?;
        for (pc, limit) in [(0x298, 8), (0x30c, 30), (0x410, 20), (0x638, 16)] {
            if self.word(pc)? & 0xffff != limit {
                return None;
            }
        }
        self.arrays(&[
            (0x20bc, 4, 1, 0x124),
            (0x20c0, 4, 1, 0x5c0),
            (0x20c4, 4, 1, 0x168),
            (0x20c8, 4, 1, 0x198),
            (0x20cc, 16, 16, 0x54c),
            (0x21cc, 16, 16, 0x6e4),
            (0x22cc, 1, 8, 0x130),
            (0x22d4, 2, 30, 0x2ac),
            (0x2310, 1, 8, 0x320),
            (0x2318, 2, 20, 0x398),
            (0x2340, 2, 8, 0x228),
            (0x2350, 2, 8, 0x288),
        ])
    }

    fn point_buffers(&mut self) -> Option<()> {
        if ![0x5d0, 0x738, 0x820]
            .into_iter()
            .all(|pc| self.word(pc) == Some(0x2842_0010))
            || self.word(0x5fc)? != 0x2842_0009
            || self.data.get(0xdf8..)?.len() != 11 * 16 * 8
            || !self.data[0xdf8..].iter().all(|&v| v == 0)
        {
            return None;
        }
        self.numeric(0xdd8, 8, 4, 0x210, 0)?;
        for (pc, at) in [(0x704, 0xdf8), (0x7e0, 0xe78), (0x590, 0xef8)] {
            self.operand(pc, at)?;
        }
        self.mark(0xdf8..self.data.len(), Role::Workspace)
    }
}
