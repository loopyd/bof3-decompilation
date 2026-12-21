use serde::{Deserialize, Serialize};

use crate::{Error, Result, formats::color_rgba, png::IndexedImage};

/// Type-0 words copied through the visible palette staging buffer.
/// CLUT selection and asset uses require separate consumer evidence.
#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct PaletteUpload {
    pub ram_address: u32,
    pub vram_x_words: usize,
    pub vram_y: usize,
    pub word_count: usize,
}

impl PaletteUpload {
    pub fn from_argument(address: u32, byte_count: usize) -> Option<Self> {
        const BASE: u32 = 0x8003_3800;
        const CLEARED_ROWS: u32 = 0x8003_7000;
        let end = address.checked_add(u32::try_from(byte_count).ok()?)?;
        if address < BASE
            || end > CLEARED_ROWS
            || !address.is_multiple_of(32)
            || byte_count == 0
            || !byte_count.is_multiple_of(32)
        {
            return None;
        }
        let offset = (address - BASE) as usize;
        Some(Self {
            ram_address: address,
            vram_x_words: offset % 512 / 2,
            vram_y: 480 + offset / 512,
            word_count: byte_count / 2,
        })
    }

    pub fn decode_words(&self, bytes: &[u8]) -> Result<Vec<u16>> {
        self.validate(bytes)?;
        Ok(bytes
            .as_chunks::<2>()
            .0
            .iter()
            .map(|word| u16::from_le_bytes(*word))
            .collect())
    }

    pub fn encode_words(&self, words: &[u16], original: &[u8]) -> Result<Vec<u8>> {
        self.validate(original)?;
        if words.len() != self.word_count {
            return Err(Error::Invalid(
                "edited palette word count differs from its source allocation".into(),
            ));
        }
        Ok(words.iter().flat_map(|word| word.to_le_bytes()).collect())
    }

    fn validate(&self, bytes: &[u8]) -> Result<()> {
        if Self::from_argument(self.ram_address, bytes.len()).as_ref() != Some(self) {
            return Err(Error::Invalid(
                "palette span differs from the visible source buffer".into(),
            ));
        }
        Ok(())
    }
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Color {
    pub source: Option<crate::vram::Word>,
    pub value: Option<u16>,
}

const ROW: usize = 256;
const WORDS: usize = ROW * 32;

fn bad_stage() -> Error {
    Error::Invalid("palette operation exceeds the staged CLUT".into())
}

fn position([x, y]: [usize; 2], count: usize) -> Result<usize> {
    if !(480..512).contains(&y) || count == 0 || x.checked_add(count).is_none_or(|end| end > ROW) {
        return Err(bad_stage());
    }
    Ok((y - 480) * ROW + x)
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Clut {
    pub origin: [usize; 2],
    pub length: usize,
}

impl Clut {
    pub fn entity(mode: u8, selector: u8, flags: u8) -> Result<Self> {
        let length = *[16, 256, 32, 64, 128]
            .get(usize::from(mode))
            .ok_or_else(bad_stage)?;
        let colors = usize::from(selector) * length;
        let origin = [
            colors % ROW,
            480 + colors / ROW + usize::from(flags & 4 != 0) * 16,
        ];
        position(origin, length)?;
        Ok(Self { origin, length })
    }

    pub fn address(self) -> Result<u16> {
        position(self.origin, self.length)?;
        let [x, y] = self.origin;
        if !x.is_multiple_of(16) {
            return Err(bad_stage());
        }
        Ok(((y << 6) | (x >> 4)) as u16)
    }
}

pub fn with_stp(word: u16, set: bool) -> u16 {
    (word & 0x7fff) | (u16::from(set) << 15)
}

pub fn fade(word: u16, delta: [i8; 3]) -> u16 {
    let mut color = word & 0x8000;
    for (shift, change) in [0, 5, 10].into_iter().zip(delta) {
        let channel = ((word >> shift) & 31) as i16;
        if channel != 0 {
            color |= ((channel + i16::from(change)).clamp(1, 31) as u16) << shift;
        }
    }
    color
}

pub struct Stage {
    base: Vec<Color>,
    active: Vec<Color>,
    dirty: bool,
}

impl Default for Stage {
    fn default() -> Self {
        Self {
            base: vec![Color::default(); WORDS],
            active: vec![Color::default(); WORDS],
            dirty: false,
        }
    }
}

impl Stage {
    pub fn install(&mut self, resource: usize, bank: &PaletteUpload, bytes: &[u8]) -> Result<()> {
        bank.validate(bytes)?;
        let start = position([bank.vram_x_words, bank.vram_y], 1)?;
        for (i, pair) in bytes.as_chunks::<2>().0.iter().enumerate() {
            self.base[start + i] = Color {
                source: Some(crate::vram::Word {
                    resource,
                    offset: i * 2,
                }),
                value: Some(u16::from_le_bytes(*pair)),
            };
        }
        Ok(())
    }

    pub(crate) fn install_sprite(
        &mut self,
        resource: usize,
        palette: &crate::sprite_bank::Palette,
        clut: Clut,
    ) -> Result<()> {
        let start = position(clut.origin, clut.length)?;
        if clut.length != palette.words.len() {
            return Err(bad_stage());
        }
        for (i, &value) in palette.words.iter().enumerate() {
            let color = Color {
                source: Some(crate::vram::Word {
                    resource,
                    offset: palette.offset + i * 2,
                }),
                value: Some(value),
            };
            self.base[start + i] = color;
            self.active[start + i] = color;
        }
        self.dirty = true;
        Ok(())
    }

    pub fn stage_all(&mut self) {
        self.base[28 * ROW..].fill(Color {
            source: None,
            value: Some(0),
        });
        self.active.copy_from_slice(&self.base);
    }

    pub fn restore_row(&mut self, row: u8) -> Result<()> {
        let at = [0, 480 + usize::from(row)];
        self.restore(at, at, ROW, false)
    }

    pub fn game_over_input(&mut self, input: u16) {
        if input == 0 {
            return;
        }
        for row in [26, 15] {
            for color in &mut self.active[row * ROW..(row + 1) * ROW] {
                color.value = color.value.map(|word| {
                    let mean = ((word & 31) + (word >> 5 & 31) + (word >> 10 & 31)) / 3;
                    (word & 0x8000) | (mean * 0x421)
                });
            }
        }
        self.dirty = true;
    }

    pub fn restore(
        &mut self,
        from: [usize; 2],
        to: [usize; 2],
        count: usize,
        force_stp: bool,
    ) -> Result<()> {
        let start = position(from, count)?;
        let dest = position(to, count)?;
        self.active[dest..dest + count].copy_from_slice(&self.base[start..start + count]);
        if force_stp {
            for color in &mut self.active[dest..dest + count] {
                color.value = color.value.map(|v| v | 0x8000);
            }
        }
        self.dirty = true;
        Ok(())
    }

    pub(crate) fn clear(&mut self, at: [usize; 2]) -> Result<()> {
        self.active[position(at, 1)?] = Color {
            source: None,
            value: Some(0),
        };
        self.dirty = true;
        Ok(())
    }

    pub fn word(&self, at: [usize; 2]) -> Result<Color> {
        Ok(self.active[position(at, 1)?])
    }

    pub fn copy(&mut self, from: [usize; 2], to: [usize; 2], count: usize) -> Result<()> {
        let from = position(from, count)?;
        let to = position(to, count)?;
        for i in 0..count {
            self.active[to + i] = self.active[from + i];
        }
        self.dirty = true;
        Ok(())
    }

    pub fn mark(&mut self, clut: Clut, set: bool) -> Result<()> {
        let start = position(clut.origin, clut.length)?;
        for color in &mut self.active[start + 1..start + clut.length] {
            color.value = color.value.map(|v| with_stp(v, set));
        }
        self.dirty = true;
        Ok(())
    }

    pub fn fade(&mut self, mut slots: i32, mut rows: i32, delta: [i8; 3]) {
        for row in 3..15 {
            if rows & 1 != 0 {
                for slot in 0..16 {
                    if row != 3 || slots & 1 != 0 {
                        let start = row * ROW + slot * 16;
                        for i in start..start + 16 {
                            let mut color = self.base[i];
                            color.value = color.value.map(|word| fade(word, delta));
                            self.active[i] = color;
                        }
                    }
                    slots /= 2;
                }
            }
            rows /= 2;
        }
        self.dirty = true;
    }

    pub fn request_upload(&mut self) {
        self.dirty = true;
    }

    pub fn flush(&mut self) -> Option<&[Color]> {
        std::mem::take(&mut self.dirty).then_some(&self.active)
    }
}

/// Original PSX color words. Duplicate colors, palette order, and STP are retained.
#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Palette {
    pub words: Vec<u16>,
}

impl Palette {
    pub fn validate(&self) -> Result<()> {
        if ![16, 256].contains(&self.words.len()) {
            return Err(Error::Invalid(
                "PSX indexed palettes require exactly 16 or 256 color words".into(),
            ));
        }
        Ok(())
    }

    pub fn from_bytes(bytes: &[u8]) -> Result<Self> {
        if ![32, 512].contains(&bytes.len()) {
            return Err(Error::Invalid(
                "palette extent must contain 32 or 512 bytes".into(),
            ));
        }
        let palette = Self {
            words: bytes
                .as_chunks::<2>()
                .0
                .iter()
                .map(|word| u16::from_le_bytes(*word))
                .collect(),
        };
        palette.validate()?;
        Ok(palette)
    }

    pub fn encode(&self) -> Result<Vec<u8>> {
        self.validate()?;
        Ok(self
            .words
            .iter()
            .flat_map(|word| word.to_le_bytes())
            .collect())
    }

    pub fn image(&self, width: usize, height: usize, indices: Vec<u8>) -> Result<IndexedImage> {
        self.validate()?;
        if indices
            .iter()
            .any(|index| usize::from(*index) >= self.words.len())
        {
            return Err(Error::Invalid(
                "image uses indices outside its declared palette".into(),
            ));
        }
        let mut palette_bgra = vec![0; 1024];
        for (word, bgra) in self.words.iter().zip(palette_bgra.as_chunks_mut::<4>().0) {
            let [r, g, b, a] = color_rgba(*word);
            *bgra = [b, g, r, a];
        }
        let image = IndexedImage {
            width,
            height,
            indices,
            palette_bgra,
        };
        image.validate()?;
        Ok(image)
    }

    pub fn import_indices(&self, image: &IndexedImage) -> Result<Vec<u8>> {
        let expected = self.image(image.width, image.height, image.indices.clone())?;
        if expected.palette_bgra != image.palette_bgra {
            return Err(Error::Invalid("PNG colors differ from palette words; edit the exact palette-word document explicitly".into()));
        }
        Ok(image.indices.clone())
    }
}
