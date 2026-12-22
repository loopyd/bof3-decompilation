use bof3_textures::ranges::NontextRange;

type Word = [u8; 4];

struct Surface<'a> {
    width: u8,
    height: u8,
    ids: &'a [[u8; 2]],
    tiles: usize,
    coordinate_counts: [usize; 8],
}

pub(super) fn ranges(data: &[u8]) -> Option<Vec<NontextRange>> {
    let header = data.first_chunk::<48>()?;
    let [width, height] = *header.first_chunk()?;
    let cells = usize::from(width) * usize::from(height);
    let offset = |i: usize| usize::from(u16::from_le_bytes([header[i], header[i + 1]])) * 4;
    let [walk, grid, setup, controls, switches, features, plane] =
        [20, 2, 32, 34, 40, 36, 42].map(offset);
    let tiles = (grid + 2 * cells).next_multiple_of(4);
    let auxiliary = data.get(plane..)?;
    if cells == 0
        || header[22..30] != [0; 8]
        || header[38..40] != [0; 2]
        || header[44..] != [0; 4]
        || i16::from_le_bytes([header[30], header[31]]) > 0
        || header[30] & 15 != 0
        || walk != 48 + 4 * cells
        || grid != (walk + cells).next_multiple_of(4)
        || data.get(walk + cells..grid)?.iter().any(|&b| b != 0)
        || data.get(grid + 2 * cells..tiles)?.iter().any(|&b| b != 0)
        || (!auxiliary.is_empty() && auxiliary.len() != cells)
    {
        return None;
    }
    let coordinates = offset(4);
    let records = data.get(tiles..coordinates)?.as_chunks::<4>().0;
    let mut coordinate_counts = [0; 8];
    let mut start = coordinates;
    for (index, count) in coordinate_counts.iter_mut().enumerate() {
        let end = if index == 7 {
            setup
        } else {
            offset(6 + 2 * index)
        };
        let stride = if index.is_multiple_of(2) { 4 } else { 8 };
        let size = data.get(start..end)?.len();
        if !size.is_multiple_of(stride) {
            return None;
        }
        *count = size / stride;
        start = end;
    }
    let surface = Surface {
        width,
        height,
        ids: data.get(grid..grid + 2 * cells)?.as_chunks::<2>().0,
        tiles: records.len(),
        coordinate_counts,
    };
    let last_id = surface
        .ids
        .iter()
        .map(|&id| usize::from(u16::from_le_bytes(id)))
        .max()?;
    if records.first()? != &[0; 4]
        || !(last_id + 1..=last_id + 3).contains(&records.len())
        || !records.iter().all(|word| surface.has_coordinates(*word))
        || coordinates == setup
    {
        return None;
    }
    let block = |start, end| {
        Some(
            data.get(start..end)?
                .strip_suffix(&[0; 4])?
                .as_chunks::<4>()
                .0,
        )
    };
    surface.setup(block(setup, controls)?)?;
    surface.controls(block(controls, switches)?)?;
    surface.switches(block(switches, features)?)?;
    surface.features(block(features, plane)?)?;
    let mut ranges = vec![
        NontextRange {
            offset: 0,
            length: tiles,
            evidence: "US AREA surface header, packed heights, walk bytes and u16 tile grid with checked word alignment. SLUS 0x80154064, 0x80154294, 0x80154ABC, 0x801583EC and 0x801583F4 use the numeric header fields.",
        },
        NontextRange {
            offset: tiles,
            length: setup - tiles,
            evidence: "US AREA floor and wall words followed by four pairs of coordinate arrays. SLUS 0x80154294 advances through floor, south and east records. 0x80155560 selects four-byte or eight-byte entries. Every physical word resolves within its selected table or uses inline coordinates.",
        },
        NontextRange {
            offset: setup,
            length: switches - setup,
            evidence: "US AREA terminated setup and control lists. SLUS 0x80157F98 and 0x801584CC use each record's word count and dispatch C0..C2 or 80..83 through 0x8017F8F0 or 0x8017F8FC.",
        },
        NontextRange {
            offset: switches,
            length: features - switches,
            evidence: "US AREA terminated switch groups. SLUS 0x80158040 and 0x801576FC use counted cell commands with one or two numeric replacement words.",
        },
        NontextRange {
            offset: features,
            length: plane - features,
            evidence: "US AREA terminated feature groups with anchor cells, counted quads, frame sequences and decoration selectors. SLUS 0x80158B64 indexes the groups. 0x80155CC4 and 0x80155D18 dispatch through 0x8017F668.",
        },
    ];
    if !auxiliary.is_empty() {
        ranges.push(NontextRange {
            offset: plane,
            length: cells,
            evidence: "US AREA signed-byte plane indexed by cell at SLUS 0x80154B84 and 0x80155038.",
        });
    }
    Some(ranges)
}

impl Surface<'_> {
    fn id(&self, y: u8, x: u8) -> Option<usize> {
        if x >= self.width || y >= self.height {
            return None;
        }
        let i = usize::from(y) * usize::from(self.width) + usize::from(x);
        Some(usize::from(u16::from_le_bytes(*self.ids.get(i)?)))
    }

    fn has_coordinates(&self, [index, mode, _, flags]: Word) -> bool {
        if mode & 15 == 0 {
            return true;
        }
        let pair = usize::from((flags >> 4) & 3) * 2;
        if mode & 8 == 0 {
            usize::from(index) < self.coordinate_counts[pair]
        } else {
            usize::from(u16::from_le_bytes([index, mode & 7])) < self.coordinate_counts[pair + 1]
        }
    }

    fn setup(&self, words: &[Word]) -> Option<()> {
        let (records, []) = words.as_chunks::<3>() else {
            return None;
        };
        for &[header, first, second] in records {
            match header {
                [_, _, 3, 0xc0 | 0xc1] => {}
                [y, x, 3, 0xc2]
                    if self.id(y, x)? != 0
                        && self.has_coordinates(first)
                        && self.has_coordinates(second) => {}
                _ => return None,
            }
        }
        Some(())
    }

    fn controls(&self, mut words: &[Word]) -> Option<()> {
        while let Some(&[period, high, length, op]) = words.first() {
            let (record, next) = words.split_at_checked(usize::from(length))?;
            match op {
                0x80 | 0x82 if length >= 3 => {
                    let stride = if op == 0x80 { 1 } else { 2 };
                    let frames = &record[2..];
                    if !frames.len().is_multiple_of(stride)
                        || (op == 0x80 && (high != 0 || record[1][3] != 0 || frames[0][3] == 0))
                        || frames[frames.len() - stride][3] != period
                        || !frames
                            .iter()
                            .step_by(stride)
                            .map(|frame| frame[3])
                            .is_sorted_by(|a, b| a < b)
                    {
                        return None;
                    }
                }
                0x81 if length == 4 => {}
                0x83 if length >= 2 => {
                    for &rect in &record[1..] {
                        let packed = u16::from_le_bytes([rect[0], rect[1]]);
                        let dx = (packed >> 9) & 127;
                        let dy = (packed >> 2) & 127;
                        if dx == 0
                            || dy == 0
                            || u16::from(rect[3]) + dx > u16::from(self.width)
                            || u16::from(rect[2]) + dy > u16::from(self.height)
                        {
                            return None;
                        }
                    }
                }
                _ => return None,
            }
            words = next;
        }
        Some(())
    }

    fn switches(&self, mut words: &[Word]) -> Option<()> {
        while let Some((&[lo, hi, a, b], tail)) = words.split_first() {
            let (mut commands, next) =
                tail.split_at_checked(usize::from(u16::from_le_bytes([a, b])))?;
            if commands.is_empty() {
                return None;
            }
            while let Some((&[y, x, flags, op], rest)) = commands.split_first() {
                let tile = self.id(y, x)?;
                let (values, tail) = rest.split_at_checked(if op & 1 == 0 { 2 } else { 1 })?;
                match op {
                    0 if tile + usize::from(flags & 15) < self.tiles => {}
                    1 if [lo, hi] == [0, 0x40] => {}
                    2 | 3 => {}
                    _ => return None,
                }
                if op < 2 && !values.iter().all(|&word| self.has_coordinates(word)) {
                    return None;
                }
                commands = tail;
            }
            words = next;
        }
        Some(())
    }

    fn features(&self, mut words: &[Word]) -> Option<()> {
        while let Some(&[y, x, lo, hi]) = words.first() {
            self.id(y, x)?;
            let (block, next) =
                words.split_at_checked(usize::from(u16::from_le_bytes([lo, hi])))?;
            let mut features = block.get(1..)?;
            while let Some(&[_, _, length, op]) = features.first() {
                let (feature, tail) = features.split_at_checked(usize::from(length))?;
                let body = feature.get(1..)?;
                match op {
                    0 | 0x22 => {
                        let (quads, stride) = if op == 0 {
                            (body, 5)
                        } else {
                            (body.get(2..)?, 6)
                        };
                        if quads.is_empty()
                            || !quads.len().is_multiple_of(stride)
                            || !quads
                                .chunks_exact(stride)
                                .all(|quad| self.has_coordinates(quad[stride - 1]))
                        {
                            return None;
                        }
                    }
                    0x10 | 0x27 => self.frames(body, op == 0x27)?,
                    0x21 if !body.is_empty() && body.len().is_multiple_of(8) => {}
                    1..=7
                    | 9
                    | 15
                    | 0x12
                    | 0x14
                    | 0x16
                    | 0x1a
                    | 0x1c
                    | 0x23
                    | 0x31
                    | 0x3f..=0x4a
                        if body.is_empty() => {}
                    _ => return None,
                }
                features = tail;
            }
            words = next;
        }
        Some(())
    }

    fn frames(&self, mut words: &[Word], billboard: bool) -> Option<()> {
        let (geometry, stride) = if billboard { (1, 2) } else { (4, 1) };
        loop {
            let timing = words.get(geometry..)?;
            let [period, count, ..] = *timing.first()?;
            let count = usize::from(count);
            let (table, following) = timing.split_at_checked((count + 2).div_ceil(4))?;
            let ticks = table.as_flattened();
            let (frames, next) = following.split_at_checked(count * stride)?;
            if count == 0
                || period == 0
                || ticks[count + 1] < period
                || !ticks[2..count + 2].is_sorted()
                || ticks[count + 2..].iter().any(|&byte| byte != 0)
                || !frames
                    .chunks_exact(stride)
                    .all(|frame| self.has_coordinates(frame[stride - 1]))
                || billboard && !next.is_empty()
            {
                return None;
            }
            if next.is_empty() {
                return Some(());
            }
            words = next;
        }
    }
}
