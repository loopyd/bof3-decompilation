use super::{Image, Role};

impl Image<'_> {
    pub(super) fn middle_fields(&mut self, number: usize) -> Option<()> {
        let records: &[(usize, usize, usize, usize)] = match number {
            80 => &[
                (0x1894, 2, 2, 0x100c),
                (0x1898, 2, 2, 0x105c),
                (0x189c, 2, 2, 0x10ac),
                (0x18a0, 4, 1, 0xc0),
                (0x18a4, 4, 2, 0xc40),
            ],
            81 => &[(0xbfc, 2, 2, 0x5c)],
            82 => &[(0x2b64, 2, 4, 0x1320), (0x2b8c, 2, 34, 0x1c48)],
            85 => {
                self.scene_actor(0x114c, 2, 0x650, 0x668)?;
                self.linker_tail(0x1182, b"xe")?;
                self.field_pattern(0x1730, 0xf80, 3, 0x1708, 9)?;
                &[(0x1170, 3, 6, 0x61c)]
            }
            86 => {
                self.tile_groups(0xa7c, 3, 0x4b0, 0x4dc, 0x588, 0x68c)?;
                &[
                    (0xa4c, 4, 3, 0x228),
                    (0xa64, 1, 4, 0x68),
                    (0xa68, 2, 4, 0x80),
                    (0xa70, 1, 4, 0x148),
                    (0xa74, 2, 4, 0x6bc),
                    (0x10ec, 4, 3, 0x788),
                    (0x10f8, 4, 3, 0x7f0),
                ]
            }
            90 => &[(0x1530, 2, 6, 0x2c)],
            91 => &[(0xfa4, 1, 3, 0xc94)],
            92 => &[
                (0xe88, 1, 8, 0x580),
                (0xe90, 1, 8, 0xa8c),
                (0x15b0, 2, 6, 0x38),
                (0x15bc, 2, 2, 0xf4),
                (0x15c0, 2, 2, 0x170),
                (0x15c4, 2, 2, 0x1f0),
                (0x15c8, 1, 7, 0x3d0),
            ],
            94 => &[
                (0x904, 1, 8, 0x30c),
                (0x90c, 1, 8, 0x48c),
                (0x914, 1, 8, 0x554),
                (0x273c, 2, 6, 0x1c),
                (0x2748, 2, 6, 0x48),
                (0x2754, 2, 2, 0x78),
                (0x2758, 2, 2, 0xd0),
                (0x275c, 2, 4, 0x1e0),
                (0x2764, 1, 8, 0x66c),
                (0x276c, 1, 9, 0x81c),
            ],
            95 => {
                self.numeric(0xa94, 3, 15, 0x36c, 1)?;
                return self.linker_tail(0xac1, &[0, 0, 0x94]);
            }
            96 => {
                self.numeric(0xa24, 3, 15, 0x2fc, 1)?;
                return self.linker_tail(0xa51, &[0x96, 8, 0]);
            }
            98 => {
                self.operand(0x2e8, 0x335c)?;
                &[
                    (0x3358, 8, 2, 0x1ec),
                    (0x3910, 4, 1, 0x216c),
                    (0x3914, 4, 2, 0x2174),
                    (0x391c, 4, 1, 0x3fc),
                    (0x3920, 4, 1, 0xb0),
                ]
            }
            99 => &[(0x1d90, 4, 4, 0x214)],
            100 => &[(0x235c, 2, 6, 0xbcc)],
            102 => &[(0xd44, 1, 4, 0x98), (0xd5c, 1, 4, 0x6d8)],
            103 => &[
                (0x2d44, 4, 1, 0xb74),
                (0x2d94, 8, 16, 0x1f20),
                (0x2e14, 2, 10, 0x2288),
                (0x3164, 1, 4, 0x2ad4),
                (0x3168, 1, 8, 0x2bcc),
            ],
            105 => return self.numeric(0x730, 4, 3, 0x23c, 1),
            106 => &[
                (0x1290, 1, 28, 0x130),
                (0x12bc, 1, 28, 0x2b4),
                (0x12d8, 1, 16, 0x2c0),
                (0x12e8, 3, 16, 0x46c),
                (0x1318, 2, 4, 0x414),
                (0x1320, 4, 4, 0x57c),
                (0x1330, 1, 4, 0x558),
                (0x1334, 3, 12, 0x6a8),
                (0x1c50, 2, 4, 0xeb0),
            ],
            107 => &[(0x258, 1, 4, 0x1c0)],
            108 => &[
                (0x376c, 4, 4, 0x188c),
                (0x377c, 4, 9, 0x1d3c),
                (0x37a0, 4, 9, 0x1dbc),
                (0x37cc, 4, 4, 0x2394),
                (0x37dc, 4, 4, 0x2a28),
                (0x37ec, 4, 1, 0x3e4),
            ],
            109 => {
                self.linker_tail(0x2a7, &[0x66])?;
                &[
                    (0x290, 1, 2, 0x12c),
                    (0x292, 2, 7, 0x64),
                    (0x29f, 1, 8, 0xe4),
                ]
            }
            111 => &[
                (0x2fc8, 1, 52, 0x1afc),
                (0x2ffc, 4, 7, 0x1b74),
                (0x3018, 4, 7, 0x8d0),
            ],
            112 => {
                self.tile_groups(0x1650, 4, 0x6b4, 0x6e0, 0x784, 0x878)?;
                &[
                    (0x160c, 1, 4, 0x78),
                    (0x1610, 2, 4, 0xb4),
                    (0x1618, 4, 4, 0x2f8),
                    (0x1628, 2, 12, 0x42c),
                    (0x1640, 2, 8, 0x890),
                    (0x1cfc, 1, 4, 0xac4),
                    (0x1d00, 2, 4, 0xa7c),
                    (0x1d08, 4, 8, 0xe4c),
                    (0x1d28, 1, 4, 0xf50),
                    (0x1d2c, 4, 4, 0x1180),
                ]
            }
            117 => &[
                (0x1a3c, 1, 4, 0x864),
                (0x1a40, 1, 4, 0x948),
                (0x1a58, 2, 4, 0x834),
                (0x1a60, 1, 12, 0x11ac),
                (0x1a6c, 1, 12, 0x122c),
                (0x1a78, 1, 12, 0x132c),
                (0x298c, 4, 2, 0x1548),
                (0x29d8, 2, 6, 0x140c),
                (0x29e4, 2, 6, 0x1464),
                (0x29f0, 4, 1, 0x1964),
            ],
            118 => &[
                (0x251c, 1, 8, 0x2e4),
                (0x2538, 1, 4, 0x498),
                (0x253c, 2, 8, 0x508),
                (0x254c, 2, 8, 0x53c),
                (0x255c, 2, 8, 0x4b4),
                (0x2598, 1, 4, 0x1614),
                (0x25b0, 2, 2, 0x158c),
                (0x25b4, 2, 2, 0x15e4),
                (0x25b8, 1, 12, 0x1fc4),
                (0x2d94, 4, 2, 0x2040),
                (0x2de0, 4, 1, 0x245c),
                (0x2de4, 4, 3, 0x54),
            ],
            119 => &[
                (0x19c4, 1, 8, 0x74),
                (0x1a14, 4, 8, 0x1078),
                (0x1a44, 1, 12, 0x1574),
                (0x1a50, 1, 12, 0x16e0),
            ],
            120 => {
                self.operand(0xed4, 0x1805)?;
                if self.word(0xeac)? != 0x0002_1400 {
                    return None;
                }
                &[
                    (0x17b8, 4, 1, 0x300),
                    (0x17bc, 4, 1, 0x3b8),
                    (0x17e4, 1, 4, 0xa64),
                    (0x1804, 2, 2, 0xea4),
                    (0x2334, 4, 40, 0x420),
                    (0x23d4, 2, 4, 0x4bc),
                ]
            }
            125 => &[
                (0xa4c, 4, 16, 0x5fc),
                (0xa8c, 4, 16, 0x62c),
                (0xaf0, 1, 8, 0x310),
                (0xaf8, 1, 8, 0x334),
                (0xc34, 4, 1, 0x2ac),
            ],
            128 => &[
                (0x6e0, 8, 9, 0xd4),
                (0x728, 4, 9, 0x170),
                (0x74c, 1, 6, 0x80),
                (0x752, 1, 2, 0x2fc),
            ],
            130 => {
                if self.roles[0x1af7] != Role::Directory
                    || self.word(0x1af8)? != 0
                    || self.roles[0x1afc] != Role::Formation
                {
                    return None;
                }
                self.mark(0x1af8..0x1afc, Role::Alignment)?;
                &[
                    (0x12f4, 1, 12, 0xa78),
                    (0x1300, 1, 12, 0xaf8),
                    (0x130c, 1, 12, 0xeb8),
                    (0x2458, 2, 2, 0x9c8),
                ]
            }
            132 => &[(0x1e88, 4, 2, 0xc0c)],
            133 => &[(0x1d4, 1, 12, 0x128), (0x11f0, 2, 6, 0x4c)],
            134 => &[
                (0x2b24, 1, 16, 0x1348),
                (0x2b34, 1, 16, 0x1440),
                (0x2c18, 4, 1, 0x1618),
                (0x2c48, 4, 4, 0x2298),
                (0x2c58, 4, 4, 0x22a0),
                (0x2c68, 1, 12, 0x263c),
                (0x2c74, 1, 12, 0x2550),
            ],
            135 => {
                self.prefix_cell(7)?;
                self.scene_actor(0x3f74, 4, 0x2388, 0x238c)?;
                &[
                    (0x3610, 4, 1, 0x900),
                    (0x3614, 4, 1, 0x9c0),
                    (0x3630, 8, 3, 0xc6c),
                    (0x3648, 4, 4, 0xd4c),
                    (0x366c, 1, 12, 0x24ec),
                    (0x3eac, 2, 4, 0x1604),
                    (0x3eb4, 2, 4, 0x1630),
                    (0x3ebc, 7, 16, 0x16c4),
                    (0x3f2c, 2, 4, 0x1d04),
                    (0x3f3c, 1, 4, 0x1f44),
                    (0x3fa8, 4, 2, 0x255c),
                    (0x3fb0, 16, 1, 0x2e74),
                    (0x3fc0, 4, 1, 0x13f0),
                ]
            }
            136 => &[
                (0x824, 1, 12, 0x28c),
                (0x830, 1, 12, 0x38c),
                (0x17f8, 2, 2, 0x108),
                (0x17fc, 2, 2, 0x144),
                (0x1800, 1, 2, 0x1a4),
            ],
            139 => &[
                (0x182c, 4, 1, 0x754),
                (0x1840, 1, 4, 0x4ac),
                (0x1844, 1, 4, 0x598),
                (0x185c, 2, 2, 0xf2c),
                (0x1860, 2, 2, 0xf44),
                (0x1864, 2, 2, 0xf04),
                (0x19e4, 4, 2, 0x178c),
            ],
            140 => &[
                (0x1bf4, 4, 3, 0x744),
                (0x1c00, 3, 12, 0xe94),
                (0x1c24, 4, 12, 0xda4),
                (0x1c54, 1, 4, 0xd64),
                (0x1c58, 1, 4, 0xfdc),
                (0x1e6c, 2, 4, 0x13e4),
                (0x1e74, 4, 4, 0x15c0),
                (0x1e84, 4, 1, 0x17b0),
                (0x1e88, 2, 22, 0x19a4),
                (0x1eb4, 4, 4, 0x1928),
            ],
            141 => {
                self.scene_actor(0x21dc, 2, 0x1884, 0x18b4)?;
                self.scene_actor(0x21fc, 1, 0x1930, 0x1960)?;
                self.scene_actor(0x220c, 2, 0x1a08, 0x1a38)?;
                self.scene_actor(0x222c, 2, 0x1af8, 0x1b28)?;
                self.scene_actor(0x2250, 1, 0x1bb0, 0x1bbc)?;
                self.padding(0x21c1)?;
                &[
                    (0x1bd4, 4, 5, 0x1ac),
                    (0x1bf4, 1, 4, 0x7d8),
                    (0x2194, 5, 2, 0xf24),
                    (0x219e, 5, 2, 0x12c4),
                    (0x21a8, 5, 2, 0x13e8),
                    (0x21b2, 5, 2, 0x1450),
                    (0x21bc, 5, 1, 0xe78),
                    (0x21d4, 4, 2, 0x1584),
                ]
            }
            142 => &[(0x95c, 1, 4, 0x674)],
            143 => &[
                (0x16e8, 2, 16, 0x440),
                (0x1720, 2, 2, 0xbf8),
                (0x26fc, 1, 4, 0x10cc),
                (0x2700, 2, 4, 0x1084),
                (0x2710, 4, 1, 0x310),
            ],
            144 => &[
                (0x1180, 16, 14, 0x930),
                (0x1260, 2, 4, 0xa0c),
                (0x1d60, 4, 1, 0x84),
            ],
            _ => &[],
        };
        self.arrays(records)
    }

    fn tile_groups(
        &mut self,
        start: usize,
        count: usize,
        bounds: usize,
        base: usize,
        offsets: usize,
        tiles: usize,
    ) -> Option<()> {
        let rows = start + 68;
        self.operand(bounds, start)?;
        self.operand(bounds + 12, start + 1)?;
        self.operand(offsets, start + 8)?;
        self.operand(base, rows)?;
        self.operand(tiles, rows + 4)?;
        let mut previous = 0;
        for &[from, to] in self.data.get(start..start + count * 2)?.as_chunks::<2>().0 {
            if from != previous || from >= to {
                return None;
            }
            previous = to;
        }
        if self
            .data
            .get(start + count * 2..start + 8)?
            .iter()
            .any(|&v| v != 0)
            || self.data.get(start + 8..rows)?.iter().any(|&v| v > 2)
        {
            return None;
        }
        let end = rows + usize::from(previous) * 8;
        for &[first, second, x, y, _, high, _, page] in self.data.get(rows..end)?.as_chunks::<8>().0
        {
            if first > 6
                || second > 4
                || x > 63
                || y > 63
                || high != 0
                || !matches!(page, 0x13 | 0x21)
            {
                return None;
            }
        }
        self.mark(start..end, Role::TileGroups)
    }
}
