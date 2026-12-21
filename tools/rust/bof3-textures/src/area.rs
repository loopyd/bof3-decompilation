//! Conditional area-cell records consumed by SLUS_004.22@0x80154294/0x80155560.

use std::collections::{BTreeMap, BTreeSet};

use serde::{Deserialize, Serialize};

use crate::{Error, Result, digest::sha256_hex};

pub const SCHEMA: &str = "bof3.area-surface/v4";
const MAX_BYTES: usize = 1024 * 1024;

pub struct Attributes<'a> {
    data: &'a [u8],
    width: u8,
    height: u8,
}

impl<'a> Attributes<'a> {
    pub fn decode(data: &'a [u8], [width, height]: [u8; 2]) -> Result<Self> {
        let cells = usize::from(width) * usize::from(height);
        let used = cells.div_ceil(2);
        if cells == 0
            || cells > 10000
            || data.len() != 5000
            || !cells.is_multiple_of(2) && data[used - 1] & 15 != 0
            || data[used..].iter().any(|&byte| byte != 0)
        {
            return Err(invalid("invalid attribute grid or nonzero padding"));
        }
        Ok(Self {
            data: &data[..used],
            width,
            height,
        })
    }

    pub fn get(&self, x: u16, y: u16) -> u8 {
        if x >= u16::from(self.width) || y >= u16::from(self.height) {
            return 0;
        }
        let cell = usize::from(y * u16::from(self.width) + x);
        let packed = self.data[cell / 2];
        if cell.is_multiple_of(2) {
            packed >> 4
        } else {
            packed & 15
        }
    }

    pub fn used_bytes(&self) -> usize {
        self.data.len()
    }
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct SourceRequest {
    pub index: u16,
    pub slot: u16,
    pub lba: u32,
    pub staged_rows: Option<Box<[PaletteRow; 32]>>,
}

#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(tag = "kind", rename_all = "kebab-case", deny_unknown_fields)]
pub enum PaletteRow {
    Incoming,
    Entry { entry: usize, offset: usize },
    Clear,
}

// Original EXE table 0x80182444, slots 683..882. Each selected original-disc
// extent equals its complete qualified AREA archive, across WORLD directories.
const AREA_LBAS: [u32; 200] = [
    0x1acb8, 0x1ae50, 0x1afdd, 0x1b166, 0x1b2e0, 0x1b490, 0x1b5e9, 0x1b76e, 0x1b8d6, 0x1ba56,
    0x1bbcc, 0x1bd57, 0x1bece, 0x1c031, 0x1c199, 0x1c2fc, 0x1c447, 0x1c5d3, 0x1c712, 0x1c899,
    0x1c9d4, 0x1cb56, 0x1ccd7, 0x1ce76, 0x1d01e, 0x1d1d3, 0x1d351, 0x1d4e9, 0x1d684, 0x1d820,
    0x1d9a7, 0x1db93, 0x1dd0a, 0x1dea9, 0x1e035, 0x1e17a, 0x1e2d8, 0x1e408, 0x1e5a8, 0x1e735,
    0x1e8c9, 0x1ea53, 0x1ebea, 0x1ed70, 0x1eee4, 0x1f081, 0x1f20f, 0x1f39d, 0x1f514, 0x1f6b5,
    0x1f851, 0x1f9c5, 0x1fb2c, 0x1fcbe, 0x1fded, 0x1ff7b, 0x200f4, 0x2028a, 0x20427, 0x205bc,
    0x206f0, 0x2087a, 0x209f5, 0x20b73, 0x20cf6, 0x20e80, 0x21004, 0x21148, 0x212ec, 0x21443,
    0x21597, 0x2172c, 0x218c2, 0x21a4a, 0x21bdc, 0x21d73, 0x21efe, 0x2208e, 0x22226, 0x223be,
    0x2255b, 0x226f7, 0x2288f, 0x22a3a, 0x22bde, 0x22d7e, 0x22f15, 0x23053, 0x231de, 0x2331f,
    0x2350b, 0x23698, 0x237ee, 0x23933, 0x23aa9, 0x23c48, 0x23da9, 0x23f0a, 0x24093, 0x24224,
    0x243c9, 0x24545, 0x24681, 0x247c2, 0x2495d, 0x24aec, 0x24c6e, 0x24df1, 0x24f6a, 0x2511c,
    0x252ab, 0x2542a, 0x255c7, 0x25751, 0x258ca, 0x25a47, 0x25bd2, 0x25d0a, 0x25e63, 0x25fbf,
    0x26167, 0x262f4, 0x2648a, 0x265ff, 0x26774, 0x268f9, 0x26a7c, 0x26c10, 0x26da9, 0x26f23,
    0x2710f, 0x27257, 0x273eb, 0x27584, 0x27719, 0x278ac, 0x27a59, 0x27bfb, 0x27d91, 0x27ef3,
    0x2805c, 0x281c9, 0x2833a, 0x284d8, 0x2865d, 0x287ca, 0x28965, 0x28aa9, 0x28c3f, 0x28de6,
    0x28f57, 0x290e9, 0x29276, 0x293ff, 0x2958c, 0x29716, 0x298a5, 0x29a20, 0x29b51, 0x29c79,
    0x29d9a, 0x29ebf, 0x29fe8, 0x2a117, 0x2a23a, 0x2a358, 0x2a485, 0x2a5ac, 0x2a751, 0x2a8c6,
    0x2aa09, 0x2aba5, 0x2acfc, 0x2ae81, 0x2b012, 0x2b1b9, 0x2b355, 0x2b4e7, 0x2b67a, 0x2b80d,
    0x2b9a0, 0x2bb33, 0x2bcc6, 0x2be59, 0x2bfed, 0x2c181, 0x2c315, 0x2c482, 0x2c5f9, 0x2c794,
    0x2c925, 0x2caab, 0x2cbe0, 0x2cd67, 0x2cee1, 0x2d020, 0x2d1a9, 0x2d2f0, 0x2d499, 0x2d5fb,
];

/// The original GAME path requests current (s0 & 0xffff) + 683 conditionally;
/// these known entries do not establish a bound on that unchecked argument.
pub(crate) fn source_request(source: &str) -> Option<SourceRequest> {
    if !source.starts_with("BIN/WORLD") {
        return None;
    }
    let number = source
        .rsplit('/')
        .next()?
        .strip_prefix("AREA")?
        .strip_suffix(".EMI")?;
    if number.len() != 3 || !number.bytes().all(|byte| byte.is_ascii_digit()) {
        return None;
    }
    let index: u16 = number.parse().ok()?;
    let lba = *AREA_LBAS.get(usize::from(index))?;
    Some(SourceRequest {
        index,
        slot: 683 + index,
        lba,
        staged_rows: None,
    })
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Info {
    pub width: u8,
    pub height: u8,
    pub grid_cells: usize,
    pub selected_records: usize,
    pub coordinate_spans: Vec<Span>,
    pub request: Option<SourceRequest>,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Record {
    pub offset: usize,
    pub word: u32,
    pub placement: Placement,
}

#[derive(Clone, Debug, Default, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Placement {
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub floors: Vec<u16>,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub south_walls: Vec<u16>,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub east_walls: Vec<u16>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub feature: Option<Feature>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub replacement: Option<Replacement>,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Replacement {
    pub cell: u16,
    pub target: Option<usize>,
    pub alternate: bool,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub switch: Option<Switch>,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Feature {
    pub offset: usize,
    pub kind: u8,
    pub anchor: [u8; 2],
    pub condition: u16,
    pub geometry_offset: usize,
    pub geometry_bytes: usize,
    pub geometry_sha256: String,
    pub period: Option<u8>,
    pub threshold: Option<u8>,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Document {
    pub schema: String,
    pub width: u8,
    pub height: u8,
    pub grid_offset: usize,
    pub grid_sha256: String,
    pub records: Vec<Record>,
    pub east_wall_releases: BTreeMap<usize, Vec<u16>>,
    pub coordinates: Vec<Coordinates>,
    pub timings: Vec<crate::environment::Timing>,
    pub tints: Vec<crate::environment::Tint>,
    pub decorations: Vec<crate::decoration::Decoration>,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(tag = "kind", rename_all = "kebab-case", deny_unknown_fields)]
pub enum Coordinates {
    Rectangle {
        offset: usize,
        origin: [u8; 2],
        extent: [u8; 2],
    },
    Pair {
        offset: usize,
        corners: [[u8; 2]; 4],
    },
}

impl Coordinates {
    fn decode(source: &[u8], span: &Span) -> Result<Self> {
        let offset = span.offset;
        match *bytes(source, offset, span.size)? {
            [dv, du, v, u] => Ok(Self::Rectangle {
                offset,
                origin: [u, v],
                extent: [du, dv],
            }),
            [v1, u1, v0, u0, v3, u3, v2, u2] => Ok(Self::Pair {
                offset,
                corners: [[u0, v0], [u1, v1], [u2, v2], [u3, v3]],
            }),
            _ => Err(invalid("coordinate read must contain four or eight bytes")),
        }
    }
    fn span(&self) -> Span {
        match *self {
            Self::Rectangle { offset, .. } => Span { offset, size: 4 },
            Self::Pair { offset, .. } => Span { offset, size: 8 },
        }
    }
    fn corners(&self) -> Result<[[u8; 2]; 4]> {
        match *self {
            Self::Rectangle {
                origin: [u, v],
                extent: [du, dv],
                ..
            } => {
                let end = |x: u8, delta| {
                    x.checked_add(delta)
                        .ok_or_else(|| invalid("coordinate exceeds the texture page"))
                };
                let (right, bottom) = (end(u, du)?, end(v, dv)?);
                Ok([[u, v], [right, v], [u, bottom], [right, bottom]])
            }
            Self::Pair { corners, .. } => Ok(corners),
        }
    }
    fn write(&self, output: &mut [u8]) -> Result<()> {
        let span = self.span();
        let [[u0, v0], [u1, v1], [u2, v2], [u3, v3]] = self.corners()?;
        let target = &mut output[span.offset..span.offset + span.size];
        match self {
            Self::Rectangle {
                extent: [du, dv], ..
            } => target.copy_from_slice(&[*dv, *du, v0, u0]),
            Self::Pair { .. } => target.copy_from_slice(&[v1, u1, v0, u0, v3, u3, v2, u2]),
        }
        Ok(())
    }
}

impl Info {
    pub(crate) fn encode(&self, original: &[u8], document: &Document) -> Result<Vec<u8>> {
        encode_with(self, original, document)
    }

    pub fn decode(&self, bytes: &[u8]) -> Result<Document> {
        let mut document = decode(bytes)?;
        document.coordinates = self
            .coordinate_spans
            .iter()
            .map(|span| Coordinates::decode(bytes, span))
            .collect::<Result<_>>()?;
        Ok(document)
    }
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq, PartialOrd, Ord)]
#[serde(deny_unknown_fields)]
pub struct Span {
    pub offset: usize,
    pub size: usize,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct View {
    pub uv: [[u8; 2]; 4],
    pub clut: u16,
    pub normal_page: u16,
    pub alternate_page: u16,
    pub gray_rgb: u8,
    pub semi_transparency: bool,
    pub coordinate_read: Option<Span>,
}

fn invalid(reason: &str) -> Error {
    Error::Codec(format!("area surface: {reason}"))
}

pub(crate) fn bytes(source: &[u8], offset: usize, size: usize) -> Result<&[u8]> {
    let end = offset
        .checked_add(size)
        .ok_or_else(|| invalid("source extent overflows"))?;
    source
        .get(offset..end)
        .ok_or_else(|| invalid("selected record exceeds its payload"))
}

pub(crate) fn half(source: &[u8], offset: usize) -> Result<usize> {
    Ok(usize::from(u16::from_le_bytes(
        bytes(source, offset, 2)?.try_into().unwrap(),
    )))
}

/// Decode source-selected coordinate fields. Page alternatives require the
/// original getter branch; neither alternative binds physical texels or a CLUT.
pub fn resolve(source: &[u8], word: u32) -> Result<View> {
    if source.len() > MAX_BYTES {
        return Err(invalid("source exceeds 1 MiB"));
    }
    let selector = (word >> 28) & 3;
    let (mut uv, coordinate_read) = if word & 0xf00 == 0 {
        let u = ((word & 15) * 16) as u8;
        let v = (word & 0xf0) as u8;
        ([[u, v], [u | 15, v], [u, v | 15], [u | 15, v | 15]], None)
    } else {
        let paired = word & 0x800 != 0;
        let size = if paired { 8 } else { 4 };
        let header = if paired { 6 } else { 4 } + 4 * selector as usize;
        let index = (word & if paired { 0x7ff } else { 0xff }) as usize;
        let offset = half(source, header)? * 4 + index * size;
        let span = Span { offset, size };
        (Coordinates::decode(source, &span)?.corners()?, Some(span))
    };
    for (bit, permutation) in [(18, [2, 0, 3, 1]), (16, [1, 0, 3, 2]), (17, [2, 3, 0, 1])] {
        if word & (1 << bit) != 0 {
            uv = permutation.map(|index| uv[index]);
        }
    }
    let indexed_8 = u32::from(word & 0x8000_0000 == 0);
    let palette = (word >> 24) & 15;
    let clut = ((0x1e3 + palette * indexed_8) << 6) | if indexed_8 == 0 { palette } else { 0 };
    Ok(View {
        uv,
        clut: clut as u16,
        normal_page: ((indexed_8 << 7) | ((word >> 7) & 0x60) | 0x10 | (5 + 2 * selector)) as u16,
        alternate_page: ((indexed_8 << 9) | ((word >> 5) & 0x180) | 0x20 | (5 + 2 * selector))
            as u16,
        gray_rgb: ((word >> 16) & 0xf8) as u8,
        semi_transparency: word & 0x8000 != 0,
        coordinate_read,
    })
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Switch {
    pub offset: usize,
    pub group: usize,
    pub condition: u16,
    pub opcode: u8,
    pub cell: u16,
    pub part: u8,
    pub target: Option<usize>,
}

impl Switch {
    pub fn source_offset(
        &self,
        state: &crate::environment::Conditions<'_>,
        trigger: bool,
    ) -> Result<usize> {
        let mut condition = self.condition;
        if condition == 0x8000 && trigger {
            condition |= 1;
        }
        let enabled = state.enabled(condition)?;
        if self.opcode == 1 && enabled || self.opcode > 3 {
            return Err(invalid("no second word for a direct packet update"));
        }
        Ok(self.offset
            + if self.opcode == 3 {
                4 + usize::from(enabled) * 2
            } else {
                4 + usize::from(enabled) * 4
            })
    }
}

pub fn switches(source: &[u8]) -> Result<Vec<Switch>> {
    let header = bytes(source, 0, 48)?;
    let width = usize::from(header[0]);
    let height = usize::from(header[1]);
    let grid = half(source, 2)? * 4;
    let base = grid + 4 * (width * height).div_ceil(2);
    let mut group = 4 * half(source, 40)?;
    let mut out = Vec::new();
    while bytes(source, group, 4)? != [0; 4] {
        let condition = half(source, group)? as u16;
        let mut offset = group + 4;
        let end = offset + 4 * half(source, group + 2)?;
        if end <= offset || end > source.len() {
            return Err(invalid("unbounded switch table"));
        }
        while offset < end {
            let [y, x, flags, opcode] = bytes(source, offset, 4)?
                .first_chunk::<4>()
                .copied()
                .unwrap();
            if usize::from(x) >= width
                || usize::from(y) >= height
                || opcode > 3
                || opcode == 1 && condition != 0x4000
            {
                return Err(invalid("unsupported switch selector or cell"));
            }
            let cell = usize::from(y) * width + usize::from(x);
            let index = half(source, grid + 2 * cell)?;
            let target = match opcode {
                0 => {
                    let at = base + 4 * (index + usize::from(flags & 15));
                    if at + 4 > half(source, 4)? * 4 {
                        return Err(invalid("switch exceeds surface records"));
                    }
                    (index != 0).then_some(at)
                }
                1 => None,
                2 => Some(48 + 4 * cell),
                _ => Some(4 * half(source, 20)? + cell),
            };
            out.push(Switch {
                offset,
                group,
                condition,
                opcode,
                cell: cell as u16,
                part: flags >> 4,
                target,
            });
            offset += if matches!(opcode, 0 | 2) { 12 } else { 8 };
        }
        if offset != end {
            return Err(invalid("partial switch command"));
        }
        group = end;
    }
    Ok(out)
}

pub fn decode(source: &[u8]) -> Result<Document> {
    if source.len() > MAX_BYTES {
        return Err(invalid("source exceeds 1 MiB"));
    }
    let header = bytes(source, 0, 48)?;
    let width = header[0];
    let height = header[1];
    if width == 0 || height == 0 {
        return Err(invalid("zero grid dimensions"));
    }
    let cells = usize::from(width) * usize::from(height);
    let grid_offset = half(source, 2)? * 4;
    let grid = bytes(source, grid_offset, 2 * cells)?;
    let walk = half(source, 20)? * 4;
    let heights = bytes(source, 48, cells * 4)?;
    bytes(source, walk, cells)?;
    if walk < 48 + cells * 4 || grid_offset < walk + cells {
        return Err(invalid("height, walk or grid data overlap"));
    }
    let records_offset = grid_offset + 4 * cells.div_ceil(2);
    let mut selected: BTreeMap<usize, Placement> = BTreeMap::new();
    let mut east_wall_releases = BTreeMap::<usize, Vec<u16>>::new();
    let cols = usize::from(width);
    let limit = half(source, 4)? * 4;
    for (cell, pair) in grid.as_chunks::<2>().0.iter().enumerate() {
        let id = u16::from_le_bytes(*pair);
        if id == 0 {
            continue;
        }
        let mut offset = records_offset + 4 * usize::from(id);
        selected.entry(offset).or_default().floors.push(cell as u16);
        let (col, row) = (cell % cols, cell / cols);
        if col == 0 || col + 1 == cols || row == 0 || row + 1 == usize::from(height) {
            continue;
        }
        let h = |delta| heights[4 * cell + delta] as i8;
        if h(4 * cols) < h(2) || h(4 * cols + 1) < h(3) {
            offset += 4;
            selected
                .entry(offset)
                .or_default()
                .south_walls
                .push(cell as u16);
        }
        if h(4) < h(1) || h(6) < h(3) {
            offset += 4;
            if bytes(source, offset, 4)? == [0; 4] {
                east_wall_releases
                    .entry(offset)
                    .or_default()
                    .push(cell as u16);
            } else {
                selected
                    .entry(offset)
                    .or_default()
                    .east_walls
                    .push(cell as u16);
            }
        }
    }
    if selected
        .keys()
        .chain(east_wall_releases.keys())
        .any(|offset| offset + 4 > limit)
    {
        return Err(invalid("selected floor or wall overlaps coordinate data"));
    }
    for init in crate::environment::initializers(source)? {
        if let crate::environment::Initializer::Replace { offset, x, y } = init {
            if x >= width || y >= height {
                return Err(invalid("replacement cell outside grid"));
            }
            let cell = u16::from(y) * u16::from(width) + u16::from(x);
            let target = records_offset + 4 * half(grid, usize::from(cell) * 2)?;
            if !selected
                .get(&target)
                .is_some_and(|p| p.floors.contains(&cell))
            {
                return Err(invalid("replacement does not select an allocated floor"));
            }
            for (location, alternate) in [(offset + 4, true), (offset + 8, false)] {
                let placement = Placement {
                    replacement: Some(Replacement {
                        cell,
                        target: Some(target),
                        alternate,
                        switch: None,
                    }),
                    ..Placement::default()
                };
                if selected.insert(location, placement).is_some() {
                    return Err(invalid("overlapping floor replacements"));
                }
            }
        }
    }
    for operation in switches(source)? {
        if operation.opcode > 1 {
            continue;
        }
        if operation
            .target
            .is_some_and(|at| !selected.contains_key(&at))
        {
            return Err(invalid("switch target is outside the allocated terrain"));
        }
        let count = if operation.opcode == 1 { 1 } else { 2 };
        for choice in 0..count {
            let replacement = Replacement {
                cell: operation.cell,
                target: operation.target,
                alternate: choice == 1,
                switch: Some(operation.clone()),
            };
            let placement = Placement {
                replacement: Some(replacement),
                ..Placement::default()
            };
            if selected
                .insert(operation.offset + 4 + choice * 4, placement)
                .is_some()
            {
                return Err(invalid("overlapping switch source"));
            }
        }
    }
    let mut decorations = Vec::new();
    features(source, &mut selected, &mut decorations)?;
    let mut records = Vec::with_capacity(selected.len());
    let mut reads = BTreeSet::new();
    decoration_reads(source, &decorations, &mut reads)?;
    for (offset, placement) in selected {
        let word = u32::from_le_bytes(bytes(source, offset, 4)?.try_into().unwrap());
        if let Some(span) = resolve(source, word)?.coordinate_read {
            reads.insert(span);
        }
        records.push(Record {
            offset,
            word,
            placement,
        });
    }
    Ok(Document {
        schema: SCHEMA.into(),
        width,
        height,
        grid_offset,
        grid_sha256: sha256_hex(grid),
        records,
        east_wall_releases,
        coordinates: reads
            .iter()
            .map(|span| Coordinates::decode(source, span))
            .collect::<Result<_>>()?,
        timings: crate::environment::timings(source)?,
        tints: crate::environment::tints(source, &decorations)?,
        decorations,
    })
}

fn decoration_reads(
    source: &[u8],
    decorations: &[crate::decoration::Decoration],
    reads: &mut BTreeSet<Span>,
) -> Result<()> {
    for d in decorations {
        if let crate::decoration::Draw::Packed { words } = d.draw(source)? {
            for word in words {
                if let Some(span) = resolve(source, word)?.coordinate_read {
                    reads.insert(span);
                }
            }
        }
    }
    Ok(())
}

fn features(
    source: &[u8],
    selected: &mut BTreeMap<usize, Placement>,
    decorations: &mut Vec<crate::decoration::Decoration>,
) -> Result<()> {
    let mut pos = half(source, 36)? * 4;
    if pos < half(source, 4)? * 4 {
        return Err(invalid("feature table precedes coordinate data"));
    }
    loop {
        let header = bytes(source, pos, 4)?;
        if header == [0; 4] {
            return Ok(());
        }
        let anchor = [header[1], header[0]];
        let end = pos + half(source, pos + 2)? * 4;
        pos += 4;
        if end < pos || end > source.len() {
            return Err(invalid("invalid feature block extent"));
        }
        while pos < end {
            let kind = source[pos + 3];
            let len = usize::from(source[pos + 2]) * 4;
            if len == 0 || pos + len > end {
                return Err(invalid("invalid feature extent"));
            }
            let mut insert = |offset,
                              geometry_offset,
                              geometry_bytes,
                              period,
                              threshold|
             -> Result<()> {
                let feature = Feature {
                    offset: pos,
                    kind,
                    anchor,
                    condition: half(source, pos)? as u16,
                    geometry_offset,
                    geometry_bytes,
                    geometry_sha256: sha256_hex(bytes(source, geometry_offset, geometry_bytes)?),
                    period,
                    threshold,
                };
                if selected
                    .insert(
                        offset,
                        Placement {
                            feature: Some(feature),
                            ..Placement::default()
                        },
                    )
                    .is_some()
                {
                    return Err(invalid("feature texture aliases another selection"));
                }
                Ok(())
            };
            match kind {
                0 | 0x22 => {
                    let (start, stride) = if kind == 0 { (4, 20) } else { (12, 24) };
                    if len < start || !(len - start).is_multiple_of(stride) {
                        return Err(invalid("misaligned feature quads"));
                    }
                    for step in (start..len).step_by(stride) {
                        let offset = pos + step + stride - 4;
                        insert(offset, offset - 16, 16, None, None)?;
                    }
                }
                0x10 | 0x27 => {
                    let mut cursor = pos + 4;
                    let limit = pos + len;
                    while cursor < limit {
                        let timetable = cursor + if kind == 0x10 { 16 } else { 4 };
                        if timetable + 2 > limit {
                            return Err(invalid("missing feature timing"));
                        }
                        let period = source[timetable];
                        let count = usize::from(source[timetable + 1]);
                        let stride = if kind == 0x10 { 4 } else { 8 };
                        let table = timetable + 4 * ((count + 5) / 4);
                        if period == 0 || count == 0 || table + count * stride > limit {
                            return Err(invalid("feature frames exceed record"));
                        }
                        let ticks = &source[timetable + 2..timetable + 2 + count];
                        if !ticks.is_sorted() || ticks[count - 1] < period {
                            return Err(invalid("unbounded feature frame lookup"));
                        }
                        for (i, tick) in ticks.iter().enumerate() {
                            let offset = table + stride * (i + 1) - 4;
                            let (geometry, bytes) = if kind == 0x10 {
                                (cursor, 16)
                            } else {
                                (offset - 4, 4)
                            };
                            insert(offset, geometry, bytes, Some(period), Some(*tick))?;
                        }
                        cursor = table + stride * count;
                        if kind == 0x27 && cursor != limit {
                            return Err(invalid("trailing billboard data"));
                        }
                    }
                }
                _ => decorations.push(crate::decoration::Decoration::read(
                    source, pos, anchor, len,
                )?),
            }
            pos += len;
        }
    }
}

impl Document {
    pub fn coordinate_reads(&self, source: &[u8]) -> Result<BTreeSet<Span>> {
        let mut reads = BTreeSet::new();
        decoration_reads(source, &self.decorations, &mut reads)?;
        for record in &self.records {
            if let Some(span) = resolve(source, record.word)?.coordinate_read {
                reads.insert(span);
            }
        }
        Ok(reads)
    }

    pub fn info(&self, source: &[u8]) -> Result<Info> {
        Ok(Info {
            width: self.width,
            height: self.height,
            grid_cells: usize::from(self.width) * usize::from(self.height),
            selected_records: self.records.len(),
            coordinate_spans: self.coordinate_reads(source)?.into_iter().collect(),
            request: None,
        })
    }
}

pub fn encode(original: &[u8], document: &Document) -> Result<Vec<u8>> {
    encode_with(&decode(original)?.info(original)?, original, document)
}

fn encode_with(info: &Info, original: &[u8], document: &Document) -> Result<Vec<u8>> {
    let before = info.decode(original)?;
    let mut shape = document.clone();
    shape.timings.clone_from(&before.timings);
    shape.tints.clone_from(&before.tints);
    if before.decorations.len() != shape.decorations.len() {
        return Err(invalid("decoration count changed"));
    }
    shape.decorations.clone_from(&before.decorations);
    if !shape
        .coordinates
        .iter()
        .map(Coordinates::span)
        .eq(before.coordinates.iter().map(Coordinates::span))
    {
        return Err(invalid(
            "coordinate offsets, encodings and allocation must match the source",
        ));
    }
    shape.coordinates.clone_from(&before.coordinates);
    for (record, old) in shape.records.iter_mut().zip(&before.records) {
        record.word = old.word;
    }
    if shape != before {
        return Err(invalid(
            "preserve schema, dimensions, grid identity and record locators",
        ));
    }
    let reads = &info.coordinate_spans;
    let mut protected = vec![false; original.len()];
    let mut allowed_coordinates = vec![false; original.len()];
    for span in reads {
        allowed_coordinates[span.offset..span.offset + span.size].fill(true);
    }
    for (offset, size) in [
        (
            0,
            48 + 4 * usize::from(before.width) * usize::from(before.height),
        ),
        (
            before.grid_offset,
            usize::from(before.width) * usize::from(before.height) * 2,
        ),
    ]
    .into_iter()
    .chain(reads.iter().map(|span| (span.offset, span.size)))
    .chain(std::iter::once((
        half(original, 20)? * 4,
        usize::from(before.width) * usize::from(before.height),
    ))) {
        protected[offset..offset + size].fill(true);
    }
    let mut edited = original.to_vec();
    crate::environment::retime(&mut edited, &document.timings)?;
    crate::environment::adjust_tints(&mut edited, &before.tints, &document.tints)?;
    for (item, old) in document.decorations.iter().zip(&before.decorations) {
        item.write(old, &mut edited)?;
    }
    let mut end = half(original, 4)? * 4;
    let limit = half(original, 32)? * 4;
    for row in &document.coordinates {
        let span = row.span();
        if span.offset < end || span.offset + span.size > limit {
            return Err(invalid("coordinate ranges overlap reserved data"));
        }
        row.write(&mut edited)?;
        end = span.offset + span.size;
    }
    for record in &document.records {
        if record.word == 0 && !record.placement.east_walls.is_empty() {
            return Err(invalid(&format!(
                "zero at {:#x} would release east walls at cells {:?}",
                record.offset, record.placement.east_walls
            )));
        }
        if record.word != 0
            && let Some(cells) = before.east_wall_releases.get(&record.offset)
        {
            return Err(invalid(&format!(
                "nonzero word at {:#x} would activate east walls at cells {cells:?}",
                record.offset
            )));
        }
        let encoded = record.word.to_le_bytes();
        for (index, byte) in encoded.into_iter().enumerate() {
            let offset = record.offset + index;
            if protected[offset] && byte != original[offset] {
                return Err(invalid("packed-word edit overlaps immutable source data"));
            }
            edited[offset] = byte;
        }
    }
    // Resolve the complete edit together, never against stale per-word inputs.
    for record in &document.records {
        if let Some(span) = resolve(&edited, record.word)?.coordinate_read
            && !allowed_coordinates[span.offset..span.offset + span.size]
                .iter()
                .all(|allowed| *allowed)
        {
            return Err(invalid(
                "edit selects coordinates outside original qualified read spans",
            ));
        }
    }
    if info.decode(&edited)? != *document {
        return Err(invalid(
            "edited surface metadata does not re-decode to its intent",
        ));
    }
    Ok(edited)
}
