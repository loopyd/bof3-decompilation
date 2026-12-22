//! Save, battle result and community tables carried at the effects load base.

use super::{Image, Role};

impl Image<'_> {
    pub(super) fn auxiliary(&mut self, check: u32) -> Option<()> {
        match check {
            0x18 => self.community(),
            0x141 => self.save(),
            0x142 => self.result(),
            0x143 => {
                for (at, pc) in [(0xa0c, 0x110), (0xa14, 0x1a8), (0xa1c, 0x238)] {
                    self.operand(pc, at)?;
                    self.operand(pc + 20, at + 4)?;
                }
                for pair in self.data.get(0xa0c..0xa54)?.as_chunks::<8>().0 {
                    if u32::from_le_bytes(*pair.first_chunk()?) >= 320
                        || u32::from_le_bytes(*pair.last_chunk()?) >= 240
                    {
                        return None;
                    }
                }
                self.mark(0xa0c..0xa54, Role::Numeric)
            }
            _ => None,
        }
    }

    fn result(&mut self) -> Option<()> {
        self.operand(0x14c, 4)?;
        self.operand(0xdd8, 0xc)?;
        self.operand(0x11ac, 0x28)?;
        self.operand(0x1f54, 0x50)?;
        self.operand(0x1e54, 0x20d0)?;
        if self.word(8)? != 0
            || self.data.get(0x55..0x58)? != [0x1d, 0, 0]
            || self.word(0x20d0)? != 0x60
            || self.word(0x11f8)? != 0x0040_f809
        {
            return None;
        }
        for i in 0..6 {
            let at = 0x28 + i * 4;
            if matches!(i, 2 | 3) {
                if self.word(at)? != 0 {
                    return None;
                }
            } else {
                self.callback(at)?;
            }
        }
        self.mark(0x28..0x40, Role::Callback)?;
        self.padding(7)?;
        self.mark(8..12, Role::Alignment)?;
        self.padding(0x43)?;
        self.mark(0x55..0x58, Role::Alignment)?;
        self.padding(0x20d2)?;
        self.numeric(0x20d4, 1, 13, 0x1eec, 0)
    }

    fn save(&mut self) -> Option<()> {
        if self.data.get(4..0x30)? != b"bu00:\0\0\0bu10:\0\0\0BASLUS\0\0bu00:*\0\0bu10:*\0\0*\0\0\0"
        {
            return None;
        }
        for (at, pc) in [
            (4, 0x618),
            (8, 0x620),
            (12, 0x638),
            (16, 0x640),
            (20, 0xe98),
            (28, 0x1154),
            (32, 0x115c),
            (34, 0x1164),
            (36, 0x1180),
            (40, 0x1188),
            (42, 0x1190),
            (44, 0x11c0),
        ] {
            self.operand(pc, at)?;
        }
        self.mark(4..0x30, Role::Protocol)?;
        self.operand(0x6f4, 0x1268)?;
        for (i, pc) in [0x85c, 0xa40, 0xcc0].into_iter().enumerate() {
            let at = 0x1254 + 0xc0 * i;
            let pixels = at + 0x40;
            self.operand(pc, pixels)?;
            if self.word(at)? != 0x10
                || self.word(at + 4)? != 8
                || self.word(at + 8)? != 12 + 16 * 2
                || self.word(at + 12)? != 0x01e0_0100
                || self.word(at + 16)? != 0x0001_0010
                || self.word(at + 0x34)? != 12 + 4 * 2 * 16
                || self.word(at + 0x38)? != 0x0200
                || self.word(at + 0x3c)? != 0x0010_0004
                || self.data.get(at + 20..at + 52)? != self.data.get(0x1268..0x1288)?
            {
                return None;
            }
            self.data.get(pixels..pixels + 128)?;
            self.mark(at..at + 20, Role::TimHeader)?;
            if i != 0 {
                self.mark(at + 20..at + 52, Role::TimHeader)?;
            }
            self.mark(at + 52..pixels, Role::TimHeader)?;
        }
        Some(())
    }

    fn community(&mut self) -> Option<()> {
        self.community_tasks()?;
        self.community_members()?;
        self.padding(0x47)?;
        if self.word(0x2d1c)? != 0x24c8_0050
            || self
                .data
                .get(0x3908..0x3912)?
                .iter()
                .any(|&v| !matches!(v, 4 | 5))
            || self.word(0x3958)? >> 16 != 0xffff
        {
            return None;
        }
        self.aligned(0x3908, 0x3912, 0x3914, Role::StoredSelectors)?;
        for (at, pc) in [
            (0x3932, 0x1074),
            (0x3934, 0x10d0),
            (0x3969, 0x1c0c),
            (0x396a, 0x1b6c),
            (0x39a5, 0x1dd4),
            (0x39a6, 0x1e20),
            (0x3a19, 0x3178),
            (0x3ace, 0x35e0),
            (0x3ad0, 0x34a4),
        ] {
            self.operand(pc, at)?;
        }
        self.arrays(&[
            (4, 4, 1, 0xbb4),
            (8, 4, 1, 0x17f4),
            (0x48, 4, 20, 0x2d04),
            (0x98, 4, 3, 0x2fdc),
            (0x38fc, 2, 6, 0x1ca0),
            (0x3914, 2, 7, 0x704),
            (0x3923, 1, 13, 0x8c8),
            (0x3930, 6, 8, 0x1028),
            (0x3960, 1, 8, 0x1314),
            (0x3968, 3, 20, 0x1bf4),
            (0x39a4, 3, 24, 0x1da4),
            (0x3a18, 2, 48, 0x3184),
            (0x3acc, 6, 5, 0x34bc),
        ])?;
        if self.data[0x3922] != 0 {
            return None;
        }
        self.mark(0x3922..0x3923, Role::Alignment)?;
        self.padding(0x3aea)
    }

    fn community_tasks(&mut self) -> Option<()> {
        for (at, pc, count) in [
            (0x39ec, 0x2ad8, 6),
            (0x3a8c, 0x332c, 4),
            (0x3a9c, 0x33b8, 5),
            (0x3ab0, 0x343c, 7),
            (0x3aec, 0x36a8, 5),
        ] {
            if self.operand(pc, at)? != 4 {
                return None;
            }
            for pos in (at..at + count * 4).step_by(4) {
                let external = match pos {
                    0x39f8 => 0x801d_0c2c,
                    0x3a8c => 0x801d_0c50,
                    0x3a90 => 0x801d_3568,
                    0x3a94 => 0x801d_5034,
                    0x3a98 => 0x801d_5d5c,
                    0x3aa4 => 0x801d_0c44,
                    0x3ac0 => 0x801d_0c04,
                    0x3af4 => 0x801d_0c10,
                    _ => {
                        self.callback(pos)?;
                        self.mark(pos..pos + 4, Role::Callback)?;
                        continue;
                    }
                };
                if self.word(pos)? != external {
                    return None;
                }
                self.mark(pos..pos + 4, Role::CommunityDispatch)?;
            }
        }
        Some(())
    }

    fn community_members(&mut self) -> Option<()> {
        for (at, pc) in [
            (0x3b00, 0x150c),
            (0x3b05, 0x594),
            (0x3b06, 0x173c),
            (0x3b07, 0x9d8),
            (0x3b08, 0x6b0),
        ] {
            self.operand(pc, at)?;
        }
        for i in 0..60 {
            let at = 0x3b05 + 9 * i;
            if self.data.get(at..at + 4)?.iter().any(|&v| v > 5) {
                return None;
            }
            self.mark(at..at + 4, Role::CommunityMetrics)?;
        }
        let levels = self.data.get(0x3d1c..0x3d27)?;
        if levels[0] != 1
            || levels[10] != 8
            || levels
                .windows(2)
                .any(|pair| !matches!(pair[1].checked_sub(pair[0]), Some(0 | 1)))
        {
            return None;
        }
        self.aligned(0x3d1c, 0x3d27, 0x3d28, Role::StoredSelectors)?;
        for (at, pc) in [
            (0x3d28, 0x1d80),
            (0x3d2f, 0x1944),
            (0x3d30, 0x1818),
            (0x3d44, 0x2c00),
            (0x3d45, 0x2c08),
            (0x3d48, 0x26a4),
            (0x3d4c, 0x2be0),
            (0x3d4d, 0x2be8),
            (0x3d4e, 0x2bf0),
            (0x3d4f, 0x2bf8),
        ] {
            self.operand(pc, at)?;
        }
        if self.data.get(0x3d28..0x3d50)?.iter().any(|&v| v != 0) {
            return None;
        }
        self.mark(0x3d28..0x3d50, Role::Workspace)
    }
}
