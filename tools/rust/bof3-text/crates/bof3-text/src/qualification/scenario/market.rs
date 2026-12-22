//! Shared field traders selected through GAME 0x801C7F5C.

use super::{Image, Role};

pub(super) struct Market {
    items: usize,
    locations: usize,
    count: usize,
    lookup: usize,
    pictures: usize,
}

pub(super) fn market(area: usize) -> Option<Market> {
    let (items, locations, count, lookup, pictures) = match area {
        16 => (0x217c, 0x21a0, 3, 0x540, 0x253c),
        33 => (0x20b0, 0x20c8, 3, 0x474, 0x23a0),
        45 => (0x217c, 0x21a4, 3, 0x540, 0x2774),
        65 => (0x21b4, 0x21e0, 2, 0x578, 0x26b0),
        87 => (0x21ac, 0x21d4, 3, 0x574, 0x2b70),
        88 => (0x2d00, 0x2d1c, 3, 0x10a4, 0x35dc),
        104 => (0x3d80, 0x3d84, 0, 0x604, 0x3ea0),
        115 => (0x217c, 0x2190, 2, 0x544, 0x2384),
        121 => (0x38d8, 0x38e8, 1, 0x558, 0x3c00),
        151 => (0x20e8, 0x2104, 1, 0x4b0, 0x2868),
        152 => (0x203c, 0x2048, 1, 0x404, 0x2194),
        _ => return None,
    };
    Some(Market {
        items,
        locations,
        count,
        lookup,
        pictures,
    })
}

impl Market {
    pub(super) fn coordinates(&self) -> u32 {
        if self.count == 0 {
            0
        } else {
            super::AREA + self.locations as u32
        }
    }

    pub(super) fn check(
        &self,
        image: &mut Image<'_>,
        number: usize,
        descriptor: usize,
    ) -> Option<()> {
        let end = self.locations + self.count * 4;
        if image.operand(self.lookup, self.items)? != 2
            || image.operand(self.lookup + 0x80, self.items + 2)? != 1
        {
            return None;
        }
        for &[item, high, kind, pad] in image
            .data
            .get(self.items..self.locations)?
            .as_chunks::<4>()
            .0
        {
            if item >= 200 || high != 0 || !(2..=10).contains(&kind) || pad != 0 {
                return None;
            }
        }
        if self.count > 0 {
            if !image.referenced(self.locations) || !image.referenced(self.locations + 1) {
                return None;
            }
            for &[x, y, kind, id] in image.data.get(self.locations..end)?.as_chunks::<4>().0 {
                if x > 64 || y > 64 || !matches!(kind, 30 | 89 | 129) || id > 16 {
                    return None;
                }
            }
        }
        image.mark(self.items..end, Role::Market)?;
        let prices = descriptor + 68;
        match number {
            104 => {
                image.linker_tail(0x12, &[16, 0])?;
                for lane in 0..6 {
                    image.operand(0x3c90 + lane * 20, 0x3f2c + lane * 2)?;
                }
                image.numeric(0x3f2c, 12, 4, 0x3c90, 0)?;
            }
            121 => image.arrays(&[(0x3bbc, 2, 4, 0x268), (0x3cb8, 1, 3, 0x3864)])?,
            _ => {
                let lookup = match number {
                    16 | 45 | 115 => 0xc8,
                    33 => 0x16c,
                    65 | 87 | 152 => 0xfc,
                    88 => 0xc28,
                    151 => 0xc0,
                    _ => return None,
                };
                let (count, stride) = image.market_loop(prices, lookup)?;
                if stride != 32 {
                    return None;
                }
                let stock = prices + count * stride;
                for row in image.data.get(prices..stock)?.as_chunks::<32>().0 {
                    if row[0] >= 200
                        || row[1] != 0
                        || row[2..]
                            .as_chunks::<2>()
                            .0
                            .iter()
                            .any(|&amount| u16::from_le_bytes(amount) > 16)
                    {
                        return None;
                    }
                }
                image.mark(prices..stock, Role::Market)?;
                if matches!(number, 33 | 152) {
                    if stock + 60 != self.pictures {
                        return None;
                    }
                } else {
                    self.stock(image, stock, lookup + 0x94)?;
                }
            }
        }
        if matches!(number, 104 | 121) {
            let at = if number == 104 { 0x2844 } else { 0x2d88 };
            if image.word(at + 4)? != 0x88a2_0003 || image.word(at + 8)? != 0x98a2_0000 {
                return None;
            }
            image.numeric(4, 2, 2, at, 0)?;
        }
        self.hud(image, number)
    }

    fn stock(&self, image: &mut Image<'_>, at: usize, pc: usize) -> Option<()> {
        let width = if self.count == 1 {
            image.operand(0x124, at + 1)?;
            6
        } else {
            let (count, stride) = image.market_loop(at, pc)?;
            if self.count != count || !matches!(stride, 5 | 6 | 12) || !image.referenced(at + 1) {
                return None;
            }
            stride
        };
        let end = at + self.count * width;
        for row in 0..self.count {
            let start = at + width * row;
            let fields = image.data.get(start..start + width)?;
            if fields[0] != image.data[self.locations + 4 * row + 3]
                || fields[1..].iter().any(|&id| id != 0xff && id > 22)
            {
                return None;
            }
        }
        let name = end.checked_next_multiple_of(4)?;
        if name + 12 + 60 != self.pictures
            || !image.referenced(name)
            || image.data.get(name..name + 8)? != b"Manillo\0"
            || image.word(name + 8)? != 0
        {
            return None;
        }
        image.aligned(at, end, name, Role::Market)?;
        image.mark(name + 8..name + 12, Role::Alignment)
    }

    fn hud(&self, image: &mut Image<'_>, number: usize) -> Option<()> {
        let at = self.pictures;
        let pc = self.lookup + 0x954;
        for lane in 0..4 {
            if image.operand(pc + lane * 20, at + lane)? != 1 {
                return None;
            }
        }
        for &[w, h, u, v] in image.data.get(at..at + 88)?.as_chunks::<4>().0 {
            if w == 0
                || h == 0
                || (w | h | u | v) & 7 != 0
                || u.checked_add(w)? > 128
                || v.checked_add(h)? > 128
            {
                return None;
            }
        }
        image.operand(pc + 0x194, at + 88)?;
        image.operand(pc + 0x1d8, at + 90)?;
        for &[mask, high, index, pad] in image.data.get(at + 88..at + 112)?.as_chunks::<4>().0 {
            if !mask.is_power_of_two()
                || high != 0
                || !index.is_multiple_of(2)
                || index >= 22
                || pad != 0
            {
                return None;
            }
        }
        image.mark(at..at + 112, Role::MarketHud)?;
        if number != 104 {
            let arrows = self.lookup
                + if matches!(number, 16 | 33 | 45 | 65) {
                    0x1218
                } else {
                    0x1214
                };
            image.arrays(&[(at + 124, 4, 4, arrows), (at + 140, 2, 4, arrows + 0x188)])?;
            if number != 121 {
                image.arrays(&[
                    (at + 156, 1, 4, arrows + 0x798),
                    (at + 160, 1, 4, arrows + 0x7dc),
                    (at + 164, 1, 2, arrows + 0x784),
                ])?;
            }
        }
        Some(())
    }
}

impl Image<'_> {
    fn market_loop(&self, start: usize, pc: usize) -> Option<(usize, usize)> {
        self.operand(pc, start)?;
        let limit = self.word(pc + 20)?;
        let step = self.word(pc + 28)?;
        if limit >> 26 != 10
            || self.word(pc + 24)? != 0x1440_fff7
            || step >> 26 != 9
            || step >> 21 & 31 != step >> 16 & 31
            || !(1..=11).contains(&(limit as u16))
        {
            return None;
        }
        Some((usize::from(limit as u16), usize::from(step as u16)))
    }
}
