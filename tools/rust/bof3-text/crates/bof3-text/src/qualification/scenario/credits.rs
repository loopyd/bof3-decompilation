//! The SCENA17 scroll window and the uneditable control tokens in its rows.

use super::{Image, Role};

impl Image<'_> {
    pub(super) fn credits(&mut self) -> Option<()> {
        for (pc, operand) in [
            (0x267c, 0x2402_0021),
            (0x26a0, 0x2402_0023),
            (0x26ac, 0x2402_0040),
            (0x27c0, 0x0002_1080),
            (0x27c8, 0x8c46_0000),
            (0x27cc, 0x2402_ffff),
            (0x27d0, 0x10c2_000a),
            (0x27d8, 0x10c0_0008),
            (0x27f4, 0x0c07_e47c),
            (0x2800, 0x2a02_0010),
        ] {
            if self.word(pc)? != operand {
                return None;
            }
        }
        self.operand(0x2748, 0x2bdc)?;
        self.operand(0x27a0, 0x2c1c)?;
        self.operand(0x2824, 0x2c1c)?;
        if self
            .data
            .get(0x2bdc..0x2c1a)?
            .iter()
            .any(|v| !(8..=16).contains(v))
        {
            return None;
        }
        self.aligned(0x2bdc, 0x2c1a, 0x2c1c, Role::Credits)?;
        self.arrays(&[
            (0x31d0, 4, 1, 0x14f0),
            (0x31d4, 4, 1, 0x14f8),
            (0x31d8, 4, 1, 0x1944),
        ])?;
        let mut rows = Vec::new();
        for at in (0x2c1c..0x31bc).step_by(4) {
            let address = self.word(at)?;
            if address == 0 || address == u32::MAX {
                if (address == u32::MAX) != (at == 0x3180) {
                    return None;
                }
                self.mark(at..at + 4, Role::Credits)?;
                continue;
            }
            let row = self.relative(address)?;
            if !row.is_multiple_of(4) || !(4..self.code.start).contains(&row) {
                return None;
            }
            if self.data[row] == b'!' {
                self.mark(at..at + 4, Role::Credits)?;
            }
            rows.push(row);
        }
        if rows.len() != 172 {
            return None;
        }
        rows.sort_unstable();
        rows.dedup();
        if rows.len() != 145 || rows[0] != 4 {
            return None;
        }
        rows.push(self.code.start);
        for ends in rows.windows(2) {
            self.credit_row(ends[0], ends[1])?;
        }
        Some(())
    }

    fn credit_row(&mut self, start: usize, limit: usize) -> Option<()> {
        let end = start + self.data.get(start..limit)?.iter().position(|&b| b == 0)?;
        if !(5..=28).contains(&(end - start))
            || end.checked_add(1)?.checked_next_multiple_of(4)? != limit
        {
            return None;
        }
        let mut at = start;
        while at < end {
            let byte = self.data[at];
            match byte {
                b'!' | b'#' => {
                    let digit = *self.data.get(at + 1)?;
                    if !digit.is_ascii_digit() || (byte == b'!' && !matches!(digit, b'1' | b'2')) {
                        return None;
                    }
                    self.mark(at..at + 2, Role::Credits)?;
                    at += 2;
                }
                b'@' if at == 0x14 => {
                    self.mark(at..at + 1, Role::Credits)?;
                    at += 1;
                }
                b'A'..=b'Z' | b'a'..=b'z' | b' ' => at += 1,
                _ => return None,
            }
        }
        self.mark(end..end + 1, Role::Credits)?;
        if limit == self.code.start {
            self.linker_tail(end + 1, &[0x65])
        } else {
            self.padding(end + 1)
        }
    }
}
