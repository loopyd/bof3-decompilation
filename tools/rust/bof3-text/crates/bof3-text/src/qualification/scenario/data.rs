use super::{Image, Role};

impl Image<'_> {
    pub(super) fn operand(&self, site: usize, offset: usize) -> Option<usize> {
        if !self.code.contains(&site) || !site.is_multiple_of(4) {
            return None;
        }
        let instruction = self.word(site)?;
        let width = match instruction >> 26 {
            9 => 0,
            32 | 36 | 40 => 1,
            33 | 37 | 41 => 2,
            35 | 43 => 4,
            _ => return None,
        };
        let base = self.base.checked_add(u32::try_from(offset).ok()?)?;
        let high = base.wrapping_add(0x8000) >> 16;
        if instruction as u16 != base as u16 || width > 1 && !offset.is_multiple_of(width) {
            return None;
        }
        let mut registers = 1u32 << (instruction >> 21 & 31);
        for pc in (self.code.start.max(site.saturating_sub(96))..site)
            .step_by(4)
            .rev()
        {
            let word = self.word(pc)?;
            let source = word >> 21 & 31;
            let target = word >> 16 & 31;
            let destination = word >> 11 & 31;
            match word >> 26 {
                15 if registers & (1 << target) != 0 && word & 0xffff == high => {
                    return Some(width);
                }
                0 if registers & (1 << destination) != 0 && matches!(word & 63, 33 | 35) => {
                    registers &= !(1 << destination);
                    registers |= 1 << source;
                    if word & 63 == 33 {
                        registers |= 1 << target;
                    }
                }
                0 if matches!(word & 63, 0 | 2 | 3 | 4 | 7 | 16 | 18 | 36..=39 | 42 | 43) => {
                    registers &= !(1 << destination)
                }
                9..=15 | 32..=38 => registers &= !(1 << target),
                _ => {}
            }
            registers &= !1;
            if registers == 0 {
                break;
            }
        }
        None
    }

    pub(super) fn arrays(&mut self, records: &[(usize, usize, usize, usize)]) -> Option<()> {
        for &(start, stride, count, site) in records {
            self.numeric(start, stride, count, site, 0)?;
        }
        Some(())
    }

    pub(super) fn numeric(
        &mut self,
        start: usize,
        stride: usize,
        count: usize,
        site: usize,
        field: usize,
    ) -> Option<()> {
        let end = start.checked_add(stride.checked_mul(count)?)?;
        let width = self.operand(site, start.checked_add(field)?)?;
        if field >= stride || field.checked_add(width)? > stride || count == 0 {
            return None;
        }
        self.mark(start..end, Role::Numeric)
    }

    pub(super) fn aligned(
        &mut self,
        start: usize,
        end: usize,
        limit: usize,
        role: Role,
    ) -> Option<()> {
        let aligned = end.checked_next_multiple_of(4)?;
        if aligned > limit || !self.data.get(end..aligned)?.iter().all(|&v| v == 0) {
            return None;
        }
        self.mark(start..aligned, role)
    }

    pub(super) fn padding(&mut self, end: usize) -> Option<()> {
        self.aligned(end, end, self.data.len(), Role::Alignment)
    }

    pub(super) fn prefix_ends(&mut self) -> Option<()> {
        for at in (4..self.code.start).step_by(4) {
            if self.roles[at] == Role::Unknown
                && self.roles[at - 1] == Role::Callback
                && self.word(at)? == 0
                && (at + 4 == self.code.start || self.roles[at + 4] == Role::Callback)
            {
                self.mark(at..at + 4, Role::Alignment)?;
            }
        }
        Some(())
    }
}
