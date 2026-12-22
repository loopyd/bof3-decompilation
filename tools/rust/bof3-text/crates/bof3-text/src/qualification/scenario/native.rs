use super::{AREA, EFFECT, GAME, Image, Role, SCENARIO, game, layout::Pool};

#[derive(Clone, Copy)]
enum Instruction {
    Ordinary,
    Branch,
    Direct { link: bool },
    Switch,
    IndirectCall,
    Return,
}

fn decode(word: u32) -> Option<Instruction> {
    let source = word >> 21 & 31;
    let target = word >> 16 & 31;
    let destination = word >> 11 & 31;
    let shift = word >> 6 & 31;
    match word >> 26 {
        0 => match word & 63 {
            0 | 2 | 3 if source == 0 => {}
            4 | 7 | 33 | 35..=39 | 42 | 43 if shift == 0 => {}
            8 if word == 0x03e0_0008 => return Some(Instruction::Return),
            8 if word & 0x001f_ffff == 8 => return Some(Instruction::Switch),
            9 if word & 0x001f_ffff == 0xf809 => return Some(Instruction::IndirectCall),
            13 if matches!(word, 0x6000d | 0x7000d) => {}
            16 | 18 if shift == 0 && source == 0 && target == 0 => {}
            24..=27 if shift == 0 && destination == 0 => {}
            _ => return None,
        },
        1 if target <= 1 => return Some(Instruction::Branch),
        2 | 3 => {
            return Some(Instruction::Direct {
                link: word >> 26 == 3,
            });
        }
        4 | 5 => return Some(Instruction::Branch),
        6 | 7 if target == 0 => return Some(Instruction::Branch),
        9..=14 | 32..=38 | 40..=43 | 46 | 50 | 58 => {}
        15 if source == 0 => {}
        18 if matches!(word, 0x4a18_0001 | 0x4a28_0030) => {}
        _ => return None,
    }
    Some(Instruction::Ordinary)
}

fn sign_extended(word: u32) -> u32 {
    i32::from(word as i16) as u32
}

impl Image<'_> {
    fn branch_target(&self, target: usize) -> bool {
        self.code.contains(&target)
            && (target == self.code.start
                || matches!(
                    self.word(target - 4).and_then(decode),
                    Some(Instruction::Ordinary)
                ))
    }

    fn direct_edge(&self, at: usize, word: u32, link: bool) -> bool {
        let address = 0x8000_0000 | (word & 0x03ff_ffff) << 2;
        if let Some(target) = self.relative(address) {
            return self.branch_target(target);
        }
        link && self.external_call(at, address)
    }

    fn external_call(&self, at: usize, address: u32) -> bool {
        if (0x8014_b87c..=0x8017_eeac).contains(&address) {
            return true;
        }
        if self.base == GAME {
            return game::overlay_call(at, address);
        }
        if address
            .checked_sub(GAME)
            .is_some_and(|offset| game::CODE.contains(&(offset as usize)))
        {
            return true;
        }
        let Some(id) = self.word(0) else { return false };
        match self.base {
            EFFECT => {
                matches!(id, 0x142..=0x1bf)
                    && matches!(address, 0x800a_68a4..=0x800b_0118 | 0x801d_8270..=0x801e_5a38)
            }
            AREA if id >= 0x34 => matches!(
                (id - 0x34, at, address),
                (77, 0x3544, 0x801f_d34c)
                    | (175, 0x18f0, 0x801e_eca4)
                    | (176..=185, 0x6f0, 0x801e_eca4)
                    | (189, 0x2d0c, 0x801f_8850)
            ),
            SCENARIO if id >= 0x105 => matches!(
                (id - 0x105, at, address),
                (7, 0x3c4, 0x801f_3c3c)
                    | (13, 0x1500 | 0x15b4, 0x801f_3e60)
                    | (14, 0x47d4 | 0x482c | 0x4884 | 0x48dc | 0x4934, 0x801f_326c)
                    | (14, 0x47e4 | 0x483c | 0x4894 | 0x48ec | 0x4944, 0x801f_37ac)
                    | (14, 0x684, 0x801f_4584)
                    | (14, 0x3e48, 0x801f_4400)
                    | (14, 0x3e78, 0x801f_4508)
                    | (14, 0x3ea8, 0x801f_4674)
                    | (14, 0x3ed8, 0x801f_4764)
                    | (15, 0x6e74, 0x801f_32d4)
                    | (15, 0x71ec, 0x801f_326c)
                    | (15, 0x71fc, 0x801f_37ac)
                    | (17, 0x2a64, 0x801d_0ea0)
            ),
            _ => false,
        }
    }

    fn loaded_target(&self, at: usize, jump: u32, distance: usize) -> bool {
        at.checked_sub(distance)
            .filter(|&offset| self.code.contains(&offset))
            .and_then(|offset| self.word(offset))
            .is_some_and(|load| load >> 26 == 35 && load >> 16 & 31 == jump >> 21 & 31)
    }

    fn switch(&mut self, at: usize, jump: u32) -> Option<()> {
        if self.base == GAME && matches!(at, 0x1134 | 0xee8c | 0xef38 | 0xf0a4) {
            return self.game_switch(at);
        }
        let high = self.word(at.checked_sub(16)?)?;
        let index = self.word(at - 12)?;
        let load = self.word(at - 8)?;
        if high >> 16 != 0x3c01
            || index & 0xffe0_ffff != 0x0020_0821
            || load >> 21 != 0x461
            || !self.loaded_target(at, jump, 8)
            || self.word(at - 4)? != 0
        {
            return None;
        }
        let table = self.relative((high << 16).wrapping_add(sign_extended(load)))?;
        if table >= self.code.start {
            return None;
        }
        self.table(table)
    }

    fn check_transfer(&mut self, at: usize, word: u32, inst: Instruction) -> Option<()> {
        if at + 4 >= self.code.end || !matches!(decode(self.word(at + 4)?)?, Instruction::Ordinary)
        {
            return None;
        }
        let previous = self.word(at - 4)?;
        let loaded = previous >> 16 & 31;
        if matches!(previous >> 26, 32 | 33 | 35..=37)
            && !matches!(inst, Instruction::Direct { .. })
            && (loaded == word >> 21 & 31
                || matches!(word >> 26, 4 | 5) && loaded == word >> 16 & 31)
        {
            return None;
        }
        match inst {
            Instruction::Ordinary => None,
            Instruction::Branch => {
                let target = (at + 4).checked_add_signed(isize::from(word as i16) * 4)?;
                self.branch_target(target).then_some(())
            }
            Instruction::Direct { link } => self.direct_edge(at, word, link).then_some(()),
            Instruction::IndirectCall => (self.loaded_target(at, word, 8)
                || self.loaded_target(at, word, 12)
                || self.base == GAME && self.optional_game_callback(at))
            .then_some(()),
            Instruction::Switch => self.switch(at, word),
            Instruction::Return => Some(()),
        }
    }

    fn native_tables(&mut self) -> Option<()> {
        let mut at = 4;
        while at + 4 <= self.data.len() {
            if self.code.contains(&at) {
                at = self.code.end;
                continue;
            }
            if self.callback(at).is_none() {
                at += 4;
                continue;
            }
            let start = at;
            while self.callback(at).is_some() {
                at += 4;
            }
            if (start..at).step_by(4).any(|offset| self.referenced(offset)) {
                self.mark(start..at, Role::Callback)?;
            }
        }
        Some(())
    }

    pub(super) fn referenced(&self, offset: usize) -> bool {
        let address = self.base + offset as u32;
        self.code.clone().step_by(4).any(|at| {
            self.word(at).is_some_and(|w| w as u16 == address as u16)
                && self.operand(at, offset).is_some()
        })
    }

    pub(super) fn native(&mut self) -> Option<()> {
        if self.code.is_empty() {
            return (self.base == AREA).then_some(());
        }
        if self.code.start < 4
            || self.code.end > self.data.len()
            || !self.code.start.is_multiple_of(4)
            || !self.code.end.is_multiple_of(4)
            || self.word(self.code.end.checked_sub(8)?)? != 0x03e0_0008
        {
            return None;
        }
        for at in self.code.clone().step_by(4) {
            let word = self.word(at)?;
            let inst = decode(word)?;
            if !matches!(inst, Instruction::Ordinary) {
                self.check_transfer(at, word, inst)?;
            }
        }
        self.mark(self.code.clone(), Role::Code)?;
        self.native_tables()
    }

    pub(super) fn effect_slots(&mut self, pool: Pool) -> Option<()> {
        let code = self.data.get(self.code.clone())?;
        let end = pool
            .start
            .checked_add(pool.count.checked_mul(pool.stride)?)?;
        if !self.referenced(pool.start)
            || !self
                .data
                .get(pool.start..end)?
                .iter()
                .all(|&byte| byte == 0)
            || !code.as_chunks::<4>().0.windows(2).any(|pair| {
                let limit = u32::from_le_bytes(pair[0]);
                let branch = u32::from_le_bytes(pair[1]);
                limit >> 26 == 11
                    && limit as u16 as usize == pool.count
                    && limit >> 16 & 31 == branch >> 21 & 31
                    && branch >> 26 == 5
                    && (branch as i16) < 0
            })
        {
            return None;
        }
        let scale: &[u32] = match pool.stride {
            120 => &[0x0002_1900, 0x0062_1823, 0x0003_20c0],
            44 => &[
                0x0002_1840,
                0x0062_1821,
                0x0003_1880,
                0x0062_1823,
                0x0003_2080,
            ],
            32 => &[0x0002_2140],
            28 => &[0x0002_18c0, 0x0062_1823, 0x0003_1880],
            60 => &[0x2463_003c],
            _ => return None,
        };
        if !code.as_chunks::<4>().0.windows(scale.len()).any(|window| {
            window
                .iter()
                .zip(scale)
                .all(|(&bytes, &word)| u32::from_le_bytes(bytes) == word)
        }) {
            return None;
        }
        self.mark(pool.start..end, Role::EffectSlots)
    }
}
