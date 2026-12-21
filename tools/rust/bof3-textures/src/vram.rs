use crate::{
    Error, Result,
    catalog::Resource,
    formats::{CHUNK_BYTES, Upload},
    loader::Destination,
    residency::Load,
};
use serde::{Deserialize, Serialize};

const WIDTH: usize = 1024;
const HEIGHT: usize = 512;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Word {
    pub resource: usize,
    pub offset: usize,
}

#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Overwrite {
    pub chunk: usize,
    pub previous_entry: usize,
    pub previous_chunk: usize,
}

fn invalid() -> Error {
    Error::Invalid("transfer outside retail VRAM or source bounds".into())
}

fn rect([x, y]: [usize; 2], [width, height]: [usize; 2]) -> Result<()> {
    if width == 0
        || height == 0
        || x.checked_add(width).is_none_or(|end| end > WIDTH)
        || y.checked_add(height).is_none_or(|end| end > HEIGHT)
    {
        return Err(invalid());
    }
    Ok(())
}

pub struct Vram {
    words: Vec<Option<Word>>,
}

impl Default for Vram {
    fn default() -> Self {
        Self {
            words: vec![None; WIDTH * HEIGHT],
        }
    }
}

impl Vram {
    pub fn word(&self, [x, y]: [usize; 2]) -> Option<Word> {
        if x >= WIDTH || y >= HEIGHT {
            return None;
        }
        self.words[y * WIDTH + x]
    }

    pub fn write(
        &mut self,
        at: [usize; 2],
        extent: [usize; 2],
        source: Option<Word>,
    ) -> Result<()> {
        rect(at, extent)?;
        let [width, height] = extent;
        if let Some(s) = source
            && (s.offset % 2 != 0 || s.offset.checked_add(width * height * 2).is_none())
        {
            return Err(invalid());
        }
        for y in 0..height {
            let first = (at[1] + y) * WIDTH + at[0];
            for (x, slot) in self.words[first..first + width].iter_mut().enumerate() {
                *slot = source.map(|w| Word {
                    resource: w.resource,
                    offset: w.offset + 2 * (y * width + x),
                });
            }
        }
        Ok(())
    }

    pub fn copy(&mut self, from: [usize; 2], to: [usize; 2], extent: [usize; 2]) -> Result<()> {
        if extent.contains(&0) {
            return Ok(());
        }
        rect(from, extent)?;
        rect(to, extent)?;
        if from == to {
            return Ok(());
        }
        let [width, height] = extent;
        if from[0].abs_diff(to[0]) < width && from[1].abs_diff(to[1]) < height {
            return Err(Error::Invalid(
                "source and destination overlap in a VRAM copy".into(),
            ));
        }
        for dy in 0..height {
            let first = (from[1] + dy) * WIDTH + from[0];
            let out = (to[1] + dy) * WIDTH + to[0];
            self.words.copy_within(first..first + width, out);
        }
        Ok(())
    }

    pub fn upload(&mut self, resource: usize, entry: &Resource, mode: Load) -> Result<()> {
        let info = entry.upload.as_ref().ok_or_else(invalid)?;
        if info.chunks_per_row == 0
            || info.chunks == 0
            || info.chunks.checked_mul(CHUNK_BYTES).map(|n| n as u64) != Some(entry.size)
        {
            return Err(invalid());
        }
        if !mode.writes(entry) {
            return Ok(());
        }
        for chunk in 0..info.chunks {
            if info.skipped_chunks.binary_search(&chunk).is_ok() {
                continue;
            }
            let (x, y) = info.position(chunk);
            let source = (mode != Load::Interrupted).then_some(Word {
                resource,
                offset: chunk * CHUNK_BYTES,
            });
            self.write([x, y], [32, 32], source)?;
        }
        Ok(())
    }
}

#[derive(Clone)]
pub(crate) struct Pages {
    tiles: [Option<usize>; 512],
    slots: [Option<usize>; 512],
    active: [Option<usize>; 512],
}

impl Pages {
    pub(crate) fn new(resources: &[Resource]) -> Result<Self> {
        let mut pages = Self {
            tiles: [None; 512],
            slots: [None; 512],
            active: [None; 512],
        };
        for (index, r) in resources.iter().enumerate() {
            pages.install(index, r, Load::Completed)?;
        }
        Ok(pages)
    }

    pub(crate) fn install(&mut self, index: usize, r: &Resource, mode: Load) -> Result<()> {
        if !mode.writes(r) {
            return Ok(());
        }
        let owner = (mode != Load::Interrupted).then_some(index);
        if let Some(upload) = &r.upload {
            for chunk in 0..upload.chunks {
                if upload.skipped_chunks.binary_search(&chunk).is_ok() {
                    continue;
                }
                let (x, y) = upload.position(chunk);
                rect([x, y], [32, 32])?;
                self.tiles[y / 32 * 32 + x / 32] = owner;
            }
        }
        if let Some(palette) = &r.palette_upload {
            let first = (palette.vram_y - 480) * 16 + palette.vram_x_words / 16;
            self.slots
                .get_mut(first..first + palette.word_count / 16)
                .ok_or_else(invalid)?
                .fill(owner);
        }
        Ok(())
    }

    pub(crate) fn stage(&mut self, clut: u16, count: usize) -> Result<()> {
        let span = Self::span(clut, count).ok_or_else(invalid)?;
        self.active[span.clone()].copy_from_slice(&self.slots[span]);
        Ok(())
    }

    pub(crate) fn rectangle(&self, at: [usize; 2], extent: [usize; 2]) -> Option<usize> {
        rect(at, extent).ok()?;
        let [x, y] = at;
        let id = self.tiles[y / 32 * 32 + x / 32]?;
        for v in y / 32..=(y + extent[1] - 1) / 32 {
            let scan = v * 32;
            if !self.tiles[scan + x / 32..=scan + (x + extent[0] - 1) / 32]
                .iter()
                .all(|&i| i == Some(id))
            {
                return None;
            }
        }
        Some(id)
    }

    pub(crate) fn page(&self, page: u16) -> Option<usize> {
        if page > 0x17f {
            return None;
        }
        let x = usize::from(page & 15) * 64;
        let y = usize::from(page & 16) * 16;
        let w: usize = 64 << (page >> 7);
        let first = self.rectangle([x, y], [w.min(WIDTH - x), 256])?;
        if x + w > WIDTH && self.rectangle([0, y], [x + w - WIDTH, 256])? != first {
            return None;
        }
        Some(first)
    }

    fn span(clut: u16, count: usize) -> Option<std::ops::Range<usize>> {
        let x = usize::from(clut & 63);
        let row = usize::from(clut >> 6).checked_sub(480)?;
        if row >= 32 || x >= 16 || count == 0 || count > 256 - x * 16 {
            return None;
        }
        let i = row * 16 + x;
        Some(i..i + count.div_ceil(16))
    }

    fn bank(slots: &[Option<usize>]) -> Option<usize> {
        let first = slots[0]?;
        slots.iter().all(|&s| s == Some(first)).then_some(first)
    }

    pub(crate) fn palette(&self, clut: u16, count: usize) -> Option<usize> {
        Self::bank(&self.slots[Self::span(clut, count)?])
    }

    pub(crate) fn active(&self, clut: u16, count: usize) -> Option<usize> {
        Self::bank(&self.active[Self::span(clut, count)?])
    }
}

fn replay(
    info: &Upload,
    entry: usize,
    grid: &mut [Option<(usize, usize)>; 512],
) -> Result<Vec<Overwrite>> {
    let mut replaced = Vec::new();
    for chunk in 0..info.chunks {
        let (x, y) = info.position(chunk);
        if info.skipped_chunks.binary_search(&chunk).is_ok() {
            if x < 1001 && y < 501 {
                return Err(invalid());
            }
            continue;
        }
        rect([x, y], [32, 32])?;
        if let Some((previous_entry, previous_chunk)) =
            grid[32 * (y / 32) + x / 32].replace((entry, chunk))
        {
            replaced.push(Overwrite {
                chunk,
                previous_entry,
                previous_chunk,
            });
        }
    }
    Ok(replaced)
}

pub(crate) fn associate(resources: &mut [Resource]) -> Result<()> {
    for archive in resources.chunk_by_mut(|a, b| a.source == b.source) {
        let mut grid = [None; 512];
        for r in archive {
            let Some(info) = r.upload.as_ref() else {
                continue;
            };
            let transfer = r.transfer.as_mut().ok_or_else(invalid)?;
            let Destination::Vram {
                overwrites,
                submitted,
                skipped,
            } = &mut transfer.destination
            else {
                return Err(invalid());
            };
            if transfer.admitted_with_flag_20
                || *submitted + *skipped != info.chunks
                || r.size != (info.chunks * CHUNK_BYTES) as u64
            {
                return Err(invalid());
            }
            *overwrites = replay(info, r.entry.ok_or_else(invalid)?, &mut grid)?;
            for edge in r
                .dependencies
                .iter_mut()
                .filter(|d| d.kind == "resident-base")
            {
                edge.target = Some(format!(
                    "{}:{}#file",
                    crate::sources::RELEASE,
                    crate::sources::RELEASE
                ));
                edge.reason="A submitted chunk replaces exactly its 32 by 32 words. Other words retain their previous source. Skipped chunks and restricted loads leave the incoming page intact.".into();
                edge.status = "verified".into();
            }
        }
    }
    Ok(())
}
