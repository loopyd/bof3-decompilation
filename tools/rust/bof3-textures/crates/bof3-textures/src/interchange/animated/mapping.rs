use serde::{Deserialize, Serialize};

use crate::{
    Error, Result,
    codecs::png::{MAX_PIXELS, WordImage},
    digest::sha256_hex,
    interchange::composition::{self, Geometry, SourcePart, Texel, WordRegion},
};

use super::{Canvas, MAX_FRAME_PIXELS};

const UNMAPPED: u32 = u32::MAX;
const AMBIGUOUS: u32 = u32::MAX - 1;

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub(super) struct CellMetadata {
    pub offset: usize,
    pub origin: [i16; 2],
    pub width: usize,
    pub height: usize,
    pub parts: Vec<Geometry>,
    pub palette: Vec<Option<u16>>,
    pub image_offset: Option<usize>,
    pub color_words_sha256: String,
    pub samples_sha256: String,
}

#[derive(Clone, Copy)]
pub(super) struct Sample {
    pub pixel: u32,
    pub offset: u32,
    pub index: u16,
    pub bits: u8,
    pub shift: u8,
}

pub(super) struct MappedCell {
    pub metadata: CellMetadata,
    pub samples: Vec<Sample>,
    words: Vec<u16>,
    owners: Vec<u32>,
}

fn locate(regions: &[WordRegion<'_>], at: [usize; 2]) -> Result<Option<(usize, u16)>> {
    let mut matches = regions.iter().filter_map(|region| region.locate(at));
    let selected = matches.next();
    if matches.next().is_some() {
        return Err(Error::Invalid(format!(
            "ambiguous animation source at VRAM {at:?}"
        )));
    }
    Ok(selected)
}

fn palette(regions: &[WordRegion<'_>], texel: Texel, clut: u16) -> Result<Vec<Option<u16>>> {
    if texel.bits() == 16 {
        return Ok(Vec::new());
    }
    (0..1u16 << texel.bits())
        .map(|index| {
            let at = texel
                .palette(index << texel.shift(), clut)?
                .ok_or_else(|| Error::Invalid("animation sample lacks a CLUT".into()))?;
            Ok(locate(regions, at)?.map(|(_, word)| word))
        })
        .collect()
}

fn word_digest(words: &[u16]) -> String {
    sha256_hex(
        &words
            .iter()
            .flat_map(|word| word.to_le_bytes())
            .collect::<Vec<_>>(),
    )
}

impl MappedCell {
    pub fn build(
        offset: usize,
        image_offset: Option<usize>,
        parts: &[SourcePart<'_>],
        pixel_budget: &mut usize,
        sample_budget: &mut usize,
    ) -> Result<Self> {
        let [left, top, right, bottom] = if parts.is_empty() {
            [0; 4]
        } else {
            composition::bounds(parts)?
        };
        let width = (right - left) as usize;
        let height = (bottom - top) as usize;
        let count = width
            .checked_mul(height)
            .filter(|&n| n <= MAX_PIXELS && n <= *pixel_budget)
            .ok_or_else(|| Error::Invalid("animation cells exceed decoded pixel limits".into()))?;
        *pixel_budget -= count;
        let mut owners = vec![UNMAPPED; count];
        let mut words = vec![0; count];
        let mut samples = Vec::new();
        let mut colors = Vec::new();
        for part in parts {
            part.geometry.visit(part.state, |[x, y], texel, clut| {
                *sample_budget = sample_budget.checked_sub(1).ok_or_else(|| {
                    Error::Invalid(format!(
                        "animation exceeds {MAX_FRAME_PIXELS} source samples"
                    ))
                })?;
                if samples.is_empty() {
                    colors = palette(part.palette, texel, clut)?;
                }
                let (byte, word) = locate(part.texture, texel.position)?.ok_or_else(|| {
                    Error::Invalid(format!(
                        "animation texel outside supplied texture at {:?}",
                        texel.position
                    ))
                })?;
                let index = texel.index(word);
                let color = if texel.bits() == 16 {
                    index
                } else {
                    colors
                        .get(usize::from(index))
                        .copied()
                        .flatten()
                        .ok_or_else(|| {
                            Error::Invalid(format!(
                                "animation palette index {index} outside supplied palette"
                            ))
                        })?
                };
                let pixel = (y - top) as usize * width + (x - left) as usize;
                if color != 0 || owners[pixel] == UNMAPPED {
                    owners[pixel] = samples.len() as u32;
                    words[pixel] = color;
                } else if words[pixel] == 0 {
                    owners[pixel] = AMBIGUOUS;
                }
                samples.push(Sample {
                    pixel: pixel as u32,
                    offset: byte as u32,
                    index,
                    bits: texel.bits(),
                    shift: texel.shift(),
                });
                Ok(())
            })?;
        }
        let mut mapping = Vec::with_capacity(samples.len() * 13);
        for (position, sample) in samples.iter().enumerate() {
            mapping.extend(sample.pixel.to_le_bytes());
            mapping.extend(sample.offset.to_le_bytes());
            mapping.extend(sample.index.to_le_bytes());
            mapping.extend([
                sample.bits,
                sample.shift,
                u8::from(owners[sample.pixel as usize] == position as u32),
            ]);
        }
        let metadata = CellMetadata {
            offset,
            image_offset,
            origin: [left as i16, top as i16],
            width,
            height,
            parts: parts.iter().map(|part| part.geometry.clone()).collect(),
            palette: colors,
            color_words_sha256: word_digest(&words),
            samples_sha256: sha256_hex(&mapping),
        };
        Ok(Self {
            metadata,
            samples,
            words,
            owners,
        })
    }

    fn canvas_index(&self, canvas: Canvas, pixel: usize) -> usize {
        let x = (self.metadata.origin[0] - canvas.origin[0]) as usize + pixel % self.metadata.width;
        let y = (self.metadata.origin[1] - canvas.origin[1]) as usize + pixel / self.metadata.width;
        y * canvas.width + x
    }

    pub fn render(&self, canvas: Canvas) -> WordImage {
        let mut words = vec![0; canvas.width * canvas.height];
        for (pixel, &word) in self.words.iter().enumerate() {
            words[self.canvas_index(canvas, pixel)] = word;
        }
        WordImage {
            width: canvas.width,
            height: canvas.height,
            words,
        }
    }

    pub fn edited(&self, canvas: Canvas, image: &WordImage, sample: usize) -> bool {
        let pixel = self.samples[sample].pixel as usize;
        self.owners[pixel] == sample as u32
            && image.words[self.canvas_index(canvas, pixel)] != self.words[pixel]
    }

    pub fn changes(
        &self,
        canvas: Canvas,
        frame: usize,
        original: &WordImage,
        edited: &WordImage,
        mut request: impl FnMut(Sample, u16),
    ) -> Result<()> {
        let start_x = i32::from(self.metadata.origin[0]) - i32::from(canvas.origin[0]);
        let start_y = i32::from(self.metadata.origin[1]) - i32::from(canvas.origin[1]);
        for (pixel, (&before, &after)) in original.words.iter().zip(&edited.words).enumerate() {
            if before == after {
                continue;
            }
            let x = pixel % canvas.width;
            let y = pixel / canvas.width;
            let local_x = (x as i32 - start_x) as usize;
            let local_y = (y as i32 - start_y) as usize;
            let invalid = |reason: &str| {
                Error::Invalid(format!("APNG frame {frame}, pixel ({x}, {y}) {reason}"))
            };
            if local_x >= self.metadata.width || local_y >= self.metadata.height {
                return Err(invalid("has no mapped source"));
            }
            let owner = self.owners[local_y * self.metadata.width + local_x];
            let sample = self
                .samples
                .get(owner as usize)
                .ok_or_else(|| invalid("has no unique mapped source"))?;
            let replacement = if sample.bits == 16 {
                after
            } else {
                let mut matches = self
                    .metadata
                    .palette
                    .iter()
                    .enumerate()
                    .filter(|(_, word)| **word == Some(after));
                let (index, _) = matches
                    .next()
                    .ok_or_else(|| invalid("is absent from the source palette"))?;
                if matches.next().is_some() {
                    return Err(invalid("has more than one source palette index"));
                }
                index as u16
            };
            request(*sample, replacement);
        }
        Ok(())
    }
}
