//! Data reached from the three GAME scenario directories.

use super::{Image, Role, area::ACTOR_WIDTHS};

impl Image<'_> {
    pub(super) fn scene_data(&mut self, number: u32, dispatch: usize) -> Option<()> {
        if matches!(number, 0 | 2 | 8 | 10 | 13..=19) {
            self.empty_slot(dispatch + 16)?;
        }
        match number {
            0 => self.scene_zero(),
            1 => {
                self.scene_gate(0x7750, 2, 0x7450)?;
                self.numeric(0x7680, 1, 8, 0x67c4, 0)
            }
            2 => self.numeric(0x766c, 1, 8, 0x624c, 0),
            3 => {
                self.scene_gate(0x6430, 1, 0x61c8)?;
                self.scene_actor(0x6330, 1, 0x398, 0x3c0)?;
                self.scene_actor(0x635c, 1, 0xa30, 0xa58)?;
                self.arrays(&[
                    (0x6340, 4, 4, 0x7f0),
                    (0x6404, 1, 4, 0x57d0),
                    (0x6408, 1, 4, 0x582c),
                ])
            }
            4 => {
                self.scene_gate(0x3628, 1, 0x3424)?;
                self.arrays(&[
                    (0x35a4, 4, 8, 0xc24),
                    (0x35c4, 4, 8, 0xc7c),
                    (0x361c, 1, 4, 0x1cd0),
                    (0x3620, 1, 4, 0x3118),
                    (0x3640, 16, 8, 0x4d8),
                    (0x36c0, 32, 5, 0x880),
                ])
            }
            5 => {
                self.scene_gate(0x6a68, 2, 0x6524)?;
                self.numeric(0x69c0, 1, 8, 0x5dd8, 0)?;
                for at in (0x6aa8..0x6abc).step_by(4) {
                    self.callback(at)?;
                }
                if self.data.len() != 0x6b04
                    || self.data.get(0x6abc..)?.iter().any(|&b| b != 0)
                    || (0x6abc..0x6b04).step_by(4).any(|at| self.referenced(at))
                {
                    return None;
                }
                self.mark(0x6abc..0x6b04, Role::ReservedTail)
            }
            6 => {
                self.scene_gate(0x7878, 4, 0x7128)?;
                self.arrays(&[
                    (0x77bc, 1, 8, 0x49ac),
                    (0x7864, 1, 8, 0x66a0),
                    (0x78e4, 1, 8, 0x3414),
                    (0x78ec, 1, 8, 0x33bc),
                ])
            }
            7 => {
                self.scene_gate(0x73a0, 1, 0x6eac)?;
                self.scene_actor(0x728c, 14, 0x6444, 0x6448)?;
                self.arrays(&[
                    (0x717c, 1, 8, 0x8a4),
                    (0x7184, 1, 8, 0x8c8),
                    (0x719c, 1, 8, 0xaf0),
                    (0x71a4, 1, 8, 0xb14),
                    (0x7240, 6, 12, 0x5538),
                    (0x7288, 1, 4, 0x63cc),
                    (0x737c, 1, 16, 0x6468),
                    (0x73bc, 4, 1, 0x8bc),
                    (0x73c0, 4, 1, 0xcec),
                    (0x73c4, 4, 1, 0x1780),
                    (0x73c8, 4, 1, 0x1788),
                ])
            }
            8 => {
                self.scene_actor(0x7da0, 2, 0x6520, 0x6554)?;
                self.arrays(&[
                    (0x7dec, 1, 128, 0x15fc),
                    (0x7e6c, 4, 1, 0x51a0),
                    (0x7e70, 4, 1, 0x3b6c),
                    (0x7e74, 4, 1, 0x3b74),
                    (0x7e78, 4, 1, 0x3b7c),
                    (0x7e7c, 4, 1, 0x5f00),
                ])
            }
            9 => {
                self.scene_gate(0x7874, 14, 0x6694)?;
                self.arrays(&[
                    (0x778c, 8, 8, 0x8b8),
                    (0x7830, 1, 4, 0x59a8),
                    (0x7954, 4, 1, 0x51e8),
                ])
            }
            10 => self.scene_ten(),
            11 => self.numeric(0x42cc, 1, 16, 0x1474, 0),
            12 => {
                self.operand(0xa28, 4)?;
                self.linker_tail(9, b"get")?;
                self.scene_gate(0x6628, 4, 0x6068)?;
                self.numeric(0x6688, 2, 1, 0x620, 0)
            }
            13 => {
                self.scene_actor(0x5320, 1, 0xb20, 0xb48)?;
                self.scene_actor(0x5378, 2, 0x20a0, 0x20d0)?;
                self.scene_actor(0x5398, 2, 0x2190, 0x21c0)?;
                self.numeric(0x53ec, 4, 1, 0x141c, 0)
            }
            14 => self.arrays(&[
                (0x584c, 1, 4, 0x1c18),
                (0x5850, 1, 4, 0x2d2c),
                (0x5854, 1, 4, 0x2e14),
                (0x5858, 2, 4, 0x2d34),
                (0x5860, 2, 4, 0x2e28),
                (0x58c0, 4, 1, 0xe5c),
            ]),
            15 => {
                self.scene_actor(0x7a94, 3, 0x551c, 0x554c)?;
                self.scene_actor(0x7ac8, 2, 0x5574, 0x55a0)?;
                self.arrays(&[
                    (0x79e8, 6, 2, 0x292c),
                    (0x7a08, 10, 10, 0x3b90),
                    (0x7ae8, 1, 4, 0x703c),
                    (0x7b1c, 1, 8, 0x71e0),
                    (0x7b38, 4, 1, 0x20d4),
                    (0x7b3c, 4, 1, 0x20e8),
                    (0x7b40, 4, 2, 0x20fc),
                    (0x7b48, 4, 1, 0x3af0),
                    (0x7b4c, 4, 1, 0x4f74),
                    (0x7b50, 4, 1, 0x3228),
                    (0x7b54, 4, 1, 0x3a0c),
                ])
            }
            16 | 18 | 19 => Some(()),
            17 => self.credits(),
            _ => None,
        }
    }

    pub(super) fn linker_tail(&mut self, at: usize, tail: &[u8]) -> Option<()> {
        let end = at.checked_next_multiple_of(4)?;
        if self.data.get(at..end)? != tail
            || (at..end).any(|pos| self.referenced(pos))
            || self.data.as_chunks::<4>().0.iter().any(|&v| {
                self.relative(u32::from_le_bytes(v))
                    .is_some_and(|pos| (at..end).contains(&pos))
            })
        {
            return None;
        }
        self.mark(at..end, Role::Alignment)
    }

    fn empty_slot(&mut self, at: usize) -> Option<()> {
        if self.roles.get(at.checked_sub(4)?)? != &Role::Callback || self.word(at)? != 0 {
            return None;
        }
        self.mark(at..at + 4, Role::Alignment)
    }

    pub(super) fn scene_gate(&mut self, at: usize, count: usize, pc: usize) -> Option<()> {
        if self.operand(pc, at)? != 0
            || self.word(pc + 4)? != 0x0c06_9eb6
            || self.word(pc + 8)? != 0x2405_0000 | u32::try_from(count).ok()?
        {
            return None;
        }
        let end = at.checked_add(count.checked_mul(5)?)?;
        if self
            .data
            .get(at..end)?
            .as_chunks::<5>()
            .0
            .iter()
            .any(|row| row[4] == 0)
        {
            return None;
        }
        self.aligned(at, end, self.data.len(), Role::SceneGate)
    }

    pub(super) fn scene_actor(
        &mut self,
        at: usize,
        count: usize,
        pc: usize,
        call: usize,
    ) -> Option<()> {
        let (kind, width) = match self.word(call)? {
            0x0c06_9355 => (0, 17),
            0x0c06_9968 => (6, 16),
            0x0c06_9ccc => (9, 13),
            _ => return None,
        };
        if self.operand(pc, at)? != 0 || ACTOR_WIDTHS[kind] as usize != width {
            return None;
        }
        let end = at.checked_add(count.checked_mul(width)?)?;
        for row in (at..end).step_by(width) {
            if usize::from(self.data.get(row)? >> 4) != kind {
                return None;
            }
        }
        self.mark(at..end, Role::SceneActor)?;
        if end == self.data.len() {
            return Some(());
        }
        match at {
            0x635c => self.linker_tail(end, b"fak"),
            0x5320 => self.linker_tail(end, b"t\0\0"),
            _ => self.padding(end),
        }
    }

    fn scene_zero(&mut self) -> Option<()> {
        self.numeric(4, 3, 1, 0x904, 0)?;
        self.linker_tail(7, &[0x65])?;
        self.arrays(&[
            (0x5de8, 4, 1, 0x1b90),
            (0x5dec, 1, 16, 0x1c5c),
            (0x5e4c, 4, 4, 0x3e20),
            (0x5e5c, 1, 8, 0x43b0),
            (0x5e64, 2, 16, 0x4fcc),
        ])?;
        self.empty_slot(0x5e8c)?;
        if self.word(0x545c)? != 0x0003_8040
            || self.word(0x5460)? != 0x0203_8021
            || self.word(0x5474)? != 0x0010_8100
            || self.data.get(0x5e90..0x6f70)?.iter().any(|&v| v != 0)
        {
            return None;
        }
        for (at, pc, step) in [
            (0x5e90, 0x54a8, 48),
            (0x6430, 0x5490, 48),
            (0x69d0, 0x56dc, 12),
        ] {
            for i in 0..12 {
                if self.operand(pc + i * step, at + i * 4)? != 4
                    || self.word(pc + i * step)? >> 26 != 43
                {
                    return None;
                }
            }
            self.mark(at..at + 30 * 48, Role::Workspace)?;
        }
        Some(())
    }

    fn scene_ten(&mut self) -> Option<()> {
        self.padding(7)?;
        self.padding(13)?;
        self.linker_tail(21, &[0xcb, 0x41, 0xbe])?;
        self.empty_slot(0x7d20)?;
        if self.word(0x7d24)? != 0 {
            return None;
        }
        self.mark(0x7d24..0x7d28, Role::Alignment)?;
        self.table(0x7d28)?;
        self.empty_slot(0x7da4)?;
        self.table(0x7da8)?;
        self.scene_actor(0x7d38, 1, 0x33f4, 0x33f8)?;
        for (i, row) in self
            .data
            .get(0x7c94..0x7cf4)?
            .as_chunks::<6>()
            .0
            .iter()
            .enumerate()
        {
            if usize::from(row[0]) != i || row[1] > 7 {
                return None;
            }
        }
        self.arrays(&[
            (0x7bcc, 8, 8, 0x51c),
            (0x7c30, 1, 24, 0xc5c),
            (0x7c48, 4, 11, 0xd68),
            (0x7c94, 6, 16, 0x6aa8),
            (0x7d4c, 1, 4, 0x564c),
            (0x7d50, 1, 4, 0x66ac),
            (0x7d54, 2, 4, 0x6688),
            (0x7d5c, 1, 8, 0x6750),
            (0x7d64, 2, 6, 0x672c),
            (0x7d70, 1, 4, 0x67f4),
            (0x7d74, 2, 4, 0x67d0),
            (0x7dd8, 4, 1, 0x1870),
            (0x7ddc, 4, 1, 0x17e4),
        ])
    }
}
