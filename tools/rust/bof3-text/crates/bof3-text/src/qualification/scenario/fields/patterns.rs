use super::{Image, Role};

impl Image<'_> {
    pub(super) fn four_way(&mut self, offset: usize, groups: usize, first: usize) -> Option<()> {
        for i in 0..groups {
            let pc = first + i * 0xc4;
            let at = offset + i * 12;
            if self.operand(pc, at + 4)? != 0
                || self.operand(pc + 0x48, at)? != 1
                || self.word(pc + 0x58)? != 0x84e4_0000
                || self.word(pc + 0x5c)? != 0x0c05_4089
                || self.word(pc + 0x60)? != 0
                || self.word(pc + 0x98)? != 0x2c42_0004
            {
                return None;
            }
            let mut keys = self.word(at)?.to_le_bytes();
            keys.sort_unstable();
            if keys != [2, 4, 5, 8] {
                return None;
            }
            let first_id = u16::from_le_bytes(*self.data.get(at + 4..)?.first_chunk()?);
            for (j, &id) in self
                .data
                .get(at + 4..at + 12)?
                .as_chunks::<2>()
                .0
                .iter()
                .enumerate()
            {
                if first_id.checked_add(j as u16)? != u16::from_le_bytes(id) {
                    return None;
                }
            }
            self.mark(at..at + 12, Role::FieldSelectors)?;
        }
        Some(())
    }

    pub(super) fn actor_sets(&mut self, start: usize, load: usize) -> Option<()> {
        let table = start + 104 * 3;
        self.operand(load, table)?;
        for (offset, word) in [
            (4, 0x0002_1080),
            (0x2c, 0x0002_2100),
            (0x30, 0x8e23_0000),
            (0x34, 0x0082_2021),
            (0x38, 0x0c06_9355),
            (0x3c, 0x0064_2021),
            (0x48, 0x2c42_0006),
            (0x4c, 0x1440_ffef),
        ] {
            if self.word(load + offset)? != word {
                return None;
            }
        }
        for i in 0..3 {
            let group = start + 104 * i;
            if self.pointer(table + i * 4)? != group {
                return None;
            }
            for record in self.data.get(group..group + 102)?.as_chunks::<17>().0 {
                if record[0] >> 4 != 0 || record[14] != 0x80 || record[15] > 6 {
                    return None;
                }
            }
            self.aligned(group, group + 102, group + 104, Role::ActorSets)?;
        }
        self.mark(table..table + 12, Role::ActorSets)
    }

    pub(super) fn map_tiles(&mut self) -> Option<()> {
        self.operand(0xd8c, 0x26e8)?;
        self.operand(0xd98, 0x26e9)?;
        self.operand(0xdc8, 0x2315)?;
        self.operand(0xf04, 0x2324)?;
        if self.word(0xdb8)? != 0x26d6_0014 || self.word(0xdd0)? != 0x2463_ffff {
            return None;
        }
        let mut previous = 0;
        for &[first, end] in self.data.get(0x26e8..0x26ee)?.as_chunks::<2>().0 {
            if first != previous || first >= end {
                return None;
            }
            previous = end;
        }
        if 0x2314 + usize::from(previous) * 20 != 0x26e8 {
            return None;
        }
        for row in self.data.get(0x2314..0x26e8)?.as_chunks::<20>().0 {
            if !(44..=53).contains(&row[0])
                || !matches!(row[1], 112 | 113)
                || row[2..14].iter().any(|&v| v > 6)
                || row[14..16] != [0, 0]
                || row[18..] != [0x80, 0x15]
            {
                return None;
            }
        }
        self.aligned(0x2314, 0x26ee, 0x26f0, Role::FieldTiles)
    }

    pub(super) fn paired_state(&mut self) -> Option<()> {
        for (pc, word) in [
            (0x22c, 0x2403_001f),
            (0x230, 0x24a2_00ba),
            (0x244, 0x0461_fffb),
            (0x248, 0x2442_fffa),
            (0x250, 0x2882_0002),
            (0x258, 0x24a5_0003),
            (0x74c, 0x2652_000e),
            (0x750, 0x2631_000e),
        ] {
            if self.word(pc)? != word {
                return None;
            }
        }
        for (i, pc) in [0x1a4, 0x1b0, 0x1bc, 0x1c8, 0x1d4, 0x1dc]
            .into_iter()
            .enumerate()
        {
            self.operand(pc, 0x28d0 + i)?;
        }
        self.operand(0x23c, 0x28d0)?;
        if self.data.get(0x28d0..0x2990)?.iter().any(|&byte| byte != 0) {
            return None;
        }
        self.mark(0x28d0..0x2990, Role::Workspace)?;
        self.linker_tail(0x194a, &[0x42, 0x4a])?;
        self.arrays(&[
            (0x18b4, 4, 1, 0x228),
            (0x18d4, 14, 8, 0x51c),
            (0x1944, 2, 2, 0x948),
            (0x1948, 1, 2, 0x998),
        ])
    }

    pub(super) fn field_pattern(
        &mut self,
        table: usize,
        pc: usize,
        size: usize,
        start: usize,
        count: usize,
    ) -> Option<()> {
        self.operand(pc, table)?;
        let end = start + 4 * count;
        if self.word(pc + 4)? != 0x0c06_5b3c || self.word(end)? != 0xff | (count as u32) << 8 {
            return None;
        }
        for lane in 0..size {
            if self.pointer(table + lane * 4)? != start {
                return None;
            }
        }
        let first = self.word(start)?.to_le_bytes();
        if !matches!(first, [33, 42, 9, 3] | [8, 32 | 33, 7, 4]) {
            return None;
        }
        let [x, y, step, kind] = first;
        for (i, &row) in self
            .data
            .get(start..end)?
            .as_chunks::<4>()
            .0
            .iter()
            .enumerate()
        {
            if row != [x, y + i as u8 * step, step, kind] {
                return None;
            }
        }
        self.mark(start..end + 4, Role::FieldPattern)?;
        self.mark(table..table + size * 4, Role::FieldPattern)
    }
}
