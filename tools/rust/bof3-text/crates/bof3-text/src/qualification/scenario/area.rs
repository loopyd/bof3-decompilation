//! Field descriptors selected through the resident directory at 0x8017F974.

use super::{Image, Role};

pub(super) const ACTOR_WIDTHS: [u8; 16] =
    [17, 16, 19, 18, 17, 18, 16, 17, 12, 13, 14, 14, 2, 4, 7, 0];

#[rustfmt::skip]
pub(super) const LABEL_WIDTHS: [u8; 256] = [
    0, 3, 3, 2, 7, 7, 7, 7, 7, 7, 2, 1, 2, 5, 4, 4,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 1, 1, 1, 3, 1, 2, 1, 1, 3, 3, 1, 2, 0, 0, 0,
    3, 3, 3, 3, 3, 3, 0, 0, 3, 3, 3, 3, 3, 3, 0, 1,
    2, 2, 1, 1, 2, 2, 1, 1, 2, 2, 1, 1, 2, 2, 1, 1,
    2, 2, 2, 2, 2, 2, 0, 0, 4, 3, 5, 5, 5, 4, 2, 0,
    5, 5, 4, 6, 6, 2, 4, 11, 3, 2, 2, 5, 1, 1, 1, 0,
    1, 5, 1, 1, 8, 1, 1, 2, 1, 1, 1, 1, 1, 1, 2, 1,
    2, 3, 3, 2, 1, 1, 1, 2, 2, 9, 5, 1, 1, 1, 1, 1,
    1, 1, 3, 5, 4, 1, 2, 7, 2, 3, 5, 1, 1, 1, 3, 1,
];

struct Area {
    fields: [usize; 17],
    bounds: Vec<usize>,
    settings: [u8; 4],
}

impl Area {
    fn read(image: &mut Image<'_>, at: usize) -> Option<Self> {
        let mut fields = [0; 17];
        let mut bounds = vec![at, image.data.len()];
        for (i, field) in fields.iter_mut().enumerate() {
            let offset = at + 4 * i;
            if i == 12 || (image.word(offset)? == 0 && !matches!(i, 0 | 2 | 4)) {
                continue;
            }
            *field = image.pointer(offset)?;
            if *field < 4 || !field.is_multiple_of(4) {
                return None;
            }
            bounds.push(*field);
        }
        if fields[16] == 0 {
            image.mark(at..at + 68, Role::Descriptor)?;
        } else {
            image.callback(at + 64)?;
            image.mark(at..at + 64, Role::Descriptor)?;
            image.mark(at + 64..at + 68, Role::Callback)?;
        }
        let settings = image.word(at + 48)?.to_le_bytes();
        bounds.sort_unstable();
        Some(Self {
            fields,
            bounds,
            settings,
        })
    }

    fn upper(&self, start: usize) -> usize {
        self.bounds[self.bounds.partition_point(|&v| v <= start)]
    }

    fn directory(&self, image: &mut Image<'_>, index: usize) -> Option<Vec<usize>> {
        let start = self.fields[index];
        if start == 0 {
            return Some(Vec::new());
        }
        if index == 4 && image.pointer(start) == Some(start) {
            image.mark(start..start + 4, Role::Directory)?;
            return Some(Vec::new());
        }
        let number = image.word(0)?.checked_sub(0x34)?;
        let callbacks = matches!(index, 13 | 15);
        let mut targets = Vec::new();
        for cursor in (start..self.upper(start)).step_by(4) {
            if index == 1 && number == 192 && cursor == 0xba4 && image.word(cursor)? == 0 {
                image.mark(cursor..cursor + 4, Role::Directory)?;
                continue;
            }
            if index == 15
                && matches!(
                    (number, cursor),
                    (75, 0x2b58 | 0x2b5c) | (86, 0x10a0 | 0x10a4)
                )
            {
                let address = image.word(cursor)?;
                let expected = if cursor.is_multiple_of(8) {
                    0x801f_d734
                } else {
                    0x801f_d814
                };
                if address != expected {
                    return None;
                }
                image.mark(cursor..cursor + 4, Role::CrossScene)?;
                targets.push((address - image.base) as usize);
                continue;
            }
            let target = if callbacks {
                image.callback(cursor)
            } else {
                image
                    .pointer(cursor)
                    .filter(|p| p.is_multiple_of(4) && (image.code.end..start).contains(p))
            };
            let Some(target) = target else {
                break;
            };
            image.mark(
                cursor..cursor + 4,
                if callbacks {
                    Role::Callback
                } else {
                    Role::Directory
                },
            )?;
            targets.push(target);
        }
        if targets.is_empty() {
            return None;
        }
        Some(targets)
    }

    fn geometry(&self, image: &mut Image<'_>) -> Option<()> {
        let at = self.fields[2];
        if image.roles[at] == Role::Unknown {
            let end = self.upper(at);
            if end - at == 24
                && image.referenced(at)
                && image.referenced(at + 1)
                && image.referenced(at + 16)
                && image.data[at + 16..end]
                    .iter()
                    .map(|&b| usize::from(b))
                    .sum::<usize>()
                    == 64
                && image
                    .data
                    .get(image.code.clone())?
                    .as_chunks::<4>()
                    .0
                    .contains(&0x0c05_f8f5u32.to_le_bytes())
            {
                image.mark(at..end, Role::Spawn)?;
            } else if (end - at).is_multiple_of(8) {
                let external_limit = match image.word(0)?.checked_sub(0x34)? {
                    67 => 5964,
                    77 => 1764,
                    104 => 1444,
                    108 => 4644,
                    121 => 3244,
                    135 => 4044,
                    145 => 5884,
                    173 => 2804,
                    _ => 0,
                };
                for row in (at..end).step_by(8) {
                    let count = image.data[row];
                    if !(1..=127).contains(&count) {
                        return None;
                    }
                    let length = usize::from(count) * 40;
                    if let Some(start) = image.pointer(row + 4) {
                        let finish = start + length;
                        if start < image.code.end
                            || !start.is_multiple_of(4)
                            || finish > at
                            || image
                                .data
                                .get(start..finish)?
                                .as_chunks::<40>()
                                .0
                                .iter()
                                .any(|q| u16::from_le_bytes([q[0], q[1]]) >= 16)
                        {
                            return None;
                        }
                        image.mark(start..finish, Role::Mesh)?;
                    } else {
                        let offset = image.word(row + 4)?.checked_sub(0x8011_7004)? as usize;
                        if !offset.is_multiple_of(40) || offset + length + 4 > external_limit {
                            return None;
                        }
                    }
                    image.mark(row..row + 8, Role::Mesh)?;
                }
            }
        }
        let at = self.fields[3];
        if at != 0 && image.roles[at] == Role::Unknown {
            let end = if image.word(0)? == 0x34 + 49 {
                at + 8
            } else {
                self.upper(at)
            };
            let vectors = at + (end - at) / 6 * 6;
            if vectors == at
                || end - vectors > 2
                || image
                    .data
                    .get(at..vectors)?
                    .as_chunks::<2>()
                    .0
                    .iter()
                    .any(|&v| i16::from_le_bytes(v).unsigned_abs() > 576)
            {
                return None;
            }
            image.aligned(at, vectors, end, Role::Vector)?;
        }
        Some(())
    }

    fn exits(&self, image: &mut Image<'_>, conditional: &[usize]) -> Option<()> {
        let [_, _, _, _, _, _, _, _, gates, _, counts, triggers, ..] = self.fields;
        if gates != 0 && gates != self.fields[0] {
            let end = gates + 12 * (usize::from(self.settings[0]) + 1);
            if end > self.upper(gates)
                || !image
                    .data
                    .get(gates..end)?
                    .as_chunks::<12>()
                    .0
                    .iter()
                    .all(|record| {
                        matches!(record[3], 0 | 255)
                            && matches!(record[6], 0 | 128)
                            && record[8] <= 1
                            && record[11] == 0
                    })
            {
                return None;
            }
            image.mark(gates..end, Role::Transition)?;
        }
        if triggers != 0 {
            let end = triggers + 8 * (usize::from(self.settings[1]) + 1);
            if end > self.upper(triggers) {
                return None;
            }
            image.mark(triggers..end, Role::Trigger)?;
        }
        if !conditional.is_empty() {
            image.aligned(
                counts,
                counts + conditional.len(),
                self.upper(counts),
                Role::Transition,
            )?;
            for (i, &start) in conditional.iter().enumerate() {
                let count = usize::from(*image.data.get(counts + i)?) + 1;
                let stop = self.upper(start);
                let end = start + 10 * count;
                if end <= stop {
                    image.aligned(start, end, stop, Role::Transition)?;
                } else if image.word(0)? != 0x34
                    || !matches!((i, start, stop), (0, 0x1f0, 0x1fc) | (1, 0x1fc, 0x208))
                    || count != 3
                {
                    return None;
                }
            }
        }
        Some(())
    }
}

pub(super) fn event(data: &[u8]) -> Option<usize> {
    let mut pc = 0;
    loop {
        let op = *data.get(pc)?;
        pc += match op {
            0..=0xef => usize::from(ACTOR_WIDTHS[usize::from(op >> 4)]),
            0xf0 | 0xf1 if data.get(pc + 1)? & 0x1f < 17 => 3,
            0xf4 | 0xf6 | 0xf9 => 2,
            0xf5 | 0xf7 | 0xf8 | 0xfa | 0xfd | 0xfe => 1,
            0xff => return Some(pc + 1),
            _ => return None,
        };
    }
}

impl Image<'_> {
    fn formation(&mut self, start: usize, limit: usize) -> Option<()> {
        let cmd = *self.data.get(start)?;
        let width = if cmd & 0xc0 == 0 { 2 } else { 1 };
        let count = usize::from(cmd & 15);
        let end = start + 1 + width * count + usize::from(cmd & 0x30 == 0x30);
        self.aligned(start, end, limit, Role::Formation)
    }

    fn motion_width(&self, pc: usize, callbacks: &[usize]) -> Option<usize> {
        let op = *self.data.get(pc)?;
        let width = match op {
            0x0e | 0x0f if self.data.get(pc + 3)? & 2 != 0 => 5,
            0xf8 if *self.data.get(pc + 1)? == 7 => 5,
            0xc1 => 4,
            0x03 | 0xde => {
                let selector = usize::from(*self.data.get(pc + 1)?);
                let entry = *callbacks.get(selector)?;
                match (self.word(0)?, entry) {
                    (0x81, 0x34c4) => (self.word(0x35bc)? == 0x2442_0001).then_some(3)?,
                    (0xe2, 0x1500) => (self.word(0x158c)? == 0x2442_0002).then_some(4)?,
                    (0xe2, 0x1994) => (self.word(0x1a78)? == 0x2442_0001).then_some(3)?,
                    (0xe2, 0x1dc8) => (self.word(0x1e48)? == 0x2442_0001).then_some(3)?,
                    (0xe3, 0x179c) => (self.word(0x1858)? == 0x2442_0001).then_some(3)?,
                    (0xfa, 0x25c) => (self.word(0x2e8)? == 0x2442_0002).then_some(4)?,
                    _ => 2,
                }
            }
            _ => usize::from(LABEL_WIDTHS[usize::from(op)]),
        };
        (width != 0).then_some(width)
    }

    fn motion(&mut self, start: usize, limit: usize, callbacks: &[usize]) -> Option<()> {
        let mut pc = start;
        let mut last = None;
        while pc < limit && self.data[pc] != 0 {
            last = Some(self.data[pc]);
            pc += self.motion_width(pc, callbacks)?;
        }
        if self.word(0)? == 0x34 + 131
            && start == 0xc58
            && pc == 0xc60
            && last == Some(0xa1)
            && self.data.get(pc..limit)? == [0, 0, 0, 0xfd, 0xff, 0, 0, 0]
        {
            self.mark(start..pc, Role::Motion)?;
            return self.mark(pc..limit, Role::StoredMotion);
        }
        if !matches!(last, Some(0xff | 0xef | 0xd8 | 0xe6 | 0x0b | 1 | 0x86)) {
            return None;
        }
        self.aligned(start, pc, limit, Role::Motion)?;
        let next = pc.checked_next_multiple_of(4)?;
        if next < limit && matches!((self.word(0)?, next), (0x8a, 0x1088) | (0xa9, 0x1eac)) {
            let mut cursor = next;
            while cursor < limit && self.data[cursor] != 0 {
                cursor += self.motion_width(cursor, callbacks)?;
            }
            if self.data.get(cursor - 1) != Some(&0xef) {
                return None;
            }
            self.aligned(next, cursor, limit, Role::StoredMotion)?;
        }
        Some(())
    }

    fn stored_neighbors(&mut self, area: &Area) -> Option<()> {
        match self.word(0)?.checked_sub(0x34)? {
            id @ (0 | 7) => {
                let start = area.fields[8] + (usize::from(area.settings[0]) + 1) * 12;
                if self.data.get(start..start + 12)? != [21, 1, 255, 255, 1, 0, 0, 0, 0, 2, 1, 0] {
                    return None;
                }
                self.mark(start..start + 12, Role::StoredExit)?;
                if id == 0 {
                    let rows = start + 12;
                    if self.pointer(area.fields[9])? != rows
                        || self.pointer(area.fields[9] + 4)? != rows + 12
                        || self
                            .data
                            .get(area.fields[8]..start)?
                            .as_chunks::<12>()
                            .0
                            .iter()
                            .any(|r| r[2..4] == [0xff, 0xff])
                        || self.data.get(rows..rows + 12)? != self.data.get(rows + 12..rows + 24)?
                        || self.data.get(rows + 10..rows + 12)? != [0, 0]
                    {
                        return None;
                    }
                    self.mark(rows..rows + 24, Role::StoredConditions)?;
                }
            }
            40 | 44 => {
                let at = area.fields[2];
                let start = self.pointer(at + 4)? + 40 * usize::from(self.data[at]);
                let quad = self.data.get(start..start + 40)?;
                if self.pointer(at + 12)? != start + 40
                    || quad[..2] != [3, 0]
                    || quad[26..32] != [0, 0, 0, 0, 0, 0xf0]
                    || quad[32] != quad[34]
                    || quad[36] != quad[38]
                    || quad[33] != quad[37]
                    || quad[35] != quad[39]
                {
                    return None;
                }
                self.mark(start..start + 40, Role::StoredMesh)?;
            }
            80 => {
                let colors = self.data.get(0x11c4..area.fields[8])?;
                if colors.len() != 32
                    || !colors.as_chunks::<4>().0.iter().all(|row| {
                        row[3] == 0 && row[..3].iter().all(|&v| matches!(v, 0 | 16 | 32 | 64))
                    })
                {
                    return None;
                }
                self.mark(0x11c4..area.fields[8], Role::StoredNumeric)?;
            }
            118 => {
                if self.data.get(0x2828..0x2830)? != self.data.get(0x2830..0x2838)?
                    || self.roles[0x2828] != Role::Formation
                {
                    return None;
                }
                self.mark(0x2830..0x2838, Role::StoredMotion)?;
            }
            _ => {}
        }
        Some(())
    }

    pub(super) fn area(&mut self, at: usize) -> Option<()> {
        let mut area = Area::read(self, at)?;
        let mut events = area.directory(self, 1)?;
        events.push(area.fields[0]);
        let mut motion = area.directory(self, 4)?;
        let groups = area.directory(self, 5)?;
        motion.extend(area.directory(self, 6)?);
        motion.extend(area.directory(self, 7)?);
        let conditions = area.directory(self, 9)?;
        area.directory(self, 13)?;
        let callbacks = area.directory(self, 15)?;
        area.bounds.extend(
            events
                .iter()
                .chain(&motion)
                .chain(&groups)
                .chain(&conditions),
        );
        area.bounds.sort_unstable();
        area.bounds.dedup();
        area.exits(self, &conditions)?;
        for start in events {
            let limit = area.upper(start);
            let end = start + event(self.data.get(start..limit)?)?;
            self.aligned(start, end, limit, Role::Event)?;
        }
        for start in groups {
            self.formation(start, area.upper(start))?;
        }
        for start in motion {
            self.motion(start, area.upper(start), &callbacks)?;
        }
        area.geometry(self)?;
        self.stored_neighbors(&area)
    }
}
