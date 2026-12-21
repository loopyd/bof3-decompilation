use std::collections::{BTreeMap, BTreeSet};

use serde::{Deserialize, Serialize};

use crate::{
    Error, Result,
    catalog::Resource,
    codecs::png::{
        self, MAX_APNG_FRAMES as MAX_FRAMES, MAX_APNG_PIXELS as MAX_FRAME_PIXELS, MAX_PIXELS,
        WordImage,
    },
    interchange::{
        animation::{self, PlaybackMode, Step, Trace},
        preview::{self, FrameContext},
    },
    readers::combat::{resident, sprite_bank},
};

mod edits;
mod mapping;
#[cfg(test)]
mod tests;

use mapping::{CellMetadata, MappedCell};

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct AnimationContext {
    pub program_offset: usize,
    pub start_step: usize,
    pub mode: PlaybackMode,
    pub updates_per_second: u16,
    pub cells: Vec<FrameContext>,
}

#[derive(Clone, Copy)]
pub(crate) enum Inputs<'a> {
    Sprite {
        resource: &'a Resource,
        bank: &'a [u8],
    },
    Resident {
        resource: &'a Resource,
        bank: &'a [u8],
        texture: (&'a Resource, &'a [u8]),
        palette: (&'a Resource, &'a [u8]),
    },
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub(crate) struct AnimationMetadata {
    pub origin: [i16; 2],
    pub width: usize,
    pub height: usize,
    pub updates_per_second: u16,
    pub program_offset: usize,
    pub program_end: usize,
    pub steps: Vec<Step>,
    pub trace: Trace,
    cells: Vec<CellMetadata>,
}

pub(crate) struct Edits {
    pub bank: Vec<u8>,
    pub texture: Option<Vec<u8>>,
    pub affected: Vec<String>,
}

#[derive(Clone, Copy)]
struct Canvas {
    origin: [i16; 2],
    width: usize,
    height: usize,
}

impl Canvas {
    fn fit(cells: &BTreeMap<usize, MappedCell>, frames: usize) -> Result<Self> {
        let mut origin = [i16::MAX; 2];
        let mut end = [i32::MIN; 2];
        for cell in cells
            .values()
            .map(|cell| &cell.metadata)
            .filter(|cell| cell.width != 0)
        {
            origin[0] = origin[0].min(cell.origin[0]);
            origin[1] = origin[1].min(cell.origin[1]);
            end[0] = end[0].max(i32::from(cell.origin[0]) + cell.width as i32);
            end[1] = end[1].max(i32::from(cell.origin[1]) + cell.height as i32);
        }
        if origin[0] == i16::MAX {
            return Err(Error::Invalid("animation has no drawable parts".into()));
        }
        let width = (end[0] - i32::from(origin[0])) as usize;
        let height = (end[1] - i32::from(origin[1])) as usize;
        if width * height > MAX_PIXELS || width * height * frames > MAX_FRAME_PIXELS {
            return Err(Error::Invalid(
                "animation exceeds the canvas or total pixel limit".into(),
            ));
        }
        Ok(Self {
            origin,
            width,
            height,
        })
    }
}

enum Document {
    Sprite(sprite_bank::Document),
    Resident(resident::Document),
}

pub(crate) struct Sequence {
    document: Document,
    program: animation::Program,
    program_end: usize,
    trace: Trace,
    canvas: Canvas,
    cells: BTreeMap<usize, MappedCell>,
}

fn invalid(reason: &str) -> Error {
    Error::Invalid(format!("animation bindings: {reason}"))
}

fn duration(index: usize, [numerator, denominator]: [u16; 2], rate: u16) -> Result<u16> {
    let updates = u32::from(numerator) * u32::from(rate);
    let divisor = if denominator == 0 {
        100
    } else {
        u32::from(denominator)
    };
    if updates == 0 || !updates.is_multiple_of(divisor) {
        return Err(invalid(&format!(
            "frame {index} delay must be a positive whole number of updates"
        )));
    }
    u16::try_from(updates / divisor)
        .map_err(|_| invalid(&format!("frame {index} delay exceeds the game counter")))
}

impl Sequence {
    pub(crate) fn encode_apng(&self, rate: u16) -> Result<Vec<u8>> {
        let delays = self
            .trace
            .frames
            .iter()
            .map(|frame| [frame.ticks, rate])
            .collect::<Vec<_>>();
        png::encode_apng(&self.render(), &delays, self.plays())
    }

    pub(crate) fn image_offsets(&self) -> impl Iterator<Item = usize> + '_ {
        self.cells
            .values()
            .filter_map(|cell| cell.metadata.image_offset)
    }

    pub(crate) fn texture_bytes(&self) -> impl Iterator<Item = usize> + '_ {
        self.cells
            .values()
            .flat_map(|cell| &cell.samples)
            .flat_map(|sample| {
                let first = sample.offset as usize + usize::from(sample.shift / 8);
                first..first + usize::from(sample.bits.div_ceil(8))
            })
    }

    pub(crate) fn duration_offsets(&self) -> impl Iterator<Item = usize> + '_ {
        self.trace
            .frames
            .iter()
            .filter(|frame| {
                self.program.metadata_cells().is_empty()
                    && self.program.steps()[frame.step].duration < 128
            })
            .map(|frame| 2 + 2 * frame.step)
    }

    pub(crate) fn repack(
        &self,
        inputs: Inputs<'_>,
        context: &AnimationContext,
        metadata: &AnimationMetadata,
        image: &[u8],
    ) -> Result<Edits> {
        if self.metadata(context) != *metadata {
            return Err(invalid(
                "companion disagrees with the original program, cells, or sample mapping",
            ));
        }
        let edited = png::decode_apng(image)?;
        let ticks = edited
            .delays
            .iter()
            .enumerate()
            .map(|(index, &delay)| duration(index, delay, context.updates_per_second))
            .collect::<Result<Vec<_>>>()?;
        self.apply(inputs, context, &edited.images, &ticks, edited.plays)
    }
}

impl<'a> Inputs<'a> {
    fn bank(self) -> (&'a Resource, &'a [u8]) {
        match self {
            Self::Sprite { resource, bank } | Self::Resident { resource, bank, .. } => {
                (resource, bank)
            }
        }
    }

    fn program(self, context: &AnimationContext) -> Result<(Document, usize)> {
        match (self, context.cells.first()) {
            (Self::Sprite { bank, .. }, Some(FrameContext::SpriteBank(binding))) => {
                if context.cells.iter().any(|cell| {
                    !matches!(
                        cell,
                        FrameContext::SpriteBank(other) if other.same_binding(binding)
                    )
                }) {
                    return Err(invalid(
                        "all sprite cells must share a root and consistent staged palette bindings",
                    ));
                }
                let document = sprite_bank::decode(bank)?;
                let end = document
                    .roots
                    .get(binding.root)
                    .and_then(|root| {
                        root.programs
                            .iter()
                            .find(|program| program.offset == context.program_offset)
                    })
                    .ok_or_else(|| invalid("program offset is not declared in this sprite root"))?
                    .end;
                Ok((Document::Sprite(document), end))
            }
            (Self::Resident { bank, .. }, Some(FrameContext::Resident(_))) => {
                let document = resident::decode(bank)?;
                let end = document
                    .groups
                    .iter()
                    .flat_map(|group| &group.programs)
                    .find(|program| program.offset() == context.program_offset)
                    .ok_or_else(|| invalid("program offset is not declared by the resident bank"))?
                    .sequence()?
                    .end;
                Ok((Document::Resident(document), end))
            }
            _ => Err(invalid(
                "supply matching frame contexts for the selected bank",
            )),
        }
    }
}

impl Sequence {
    pub(crate) fn bind(inputs: Inputs<'_>, context: &AnimationContext) -> Result<Self> {
        if context.updates_per_second == 0 {
            return Err(invalid("supply an explicit nonzero updates_per_second"));
        }
        if !(1..=MAX_FRAMES).contains(&context.cells.len()) {
            return Err(invalid("provide one binding per traced cell"));
        }
        let (document, program_end) = inputs.program(context)?;
        let (resource, bank) = inputs.bank();
        let program = animation::decode(bank, context.program_offset, program_end)?;
        let trace = program.trace(context.start_step, context.mode)?;
        if trace.frames.len() > MAX_FRAMES {
            return Err(invalid("playback exceeds the frame limit"));
        }
        let mut remaining = trace
            .frames
            .iter()
            .map(|frame| frame.cell_offset)
            .collect::<BTreeSet<_>>();
        let mut cells = BTreeMap::new();
        let mut pixel_budget = MAX_FRAME_PIXELS;
        let mut sample_budget = MAX_FRAME_PIXELS;
        for binding in &context.cells {
            let offset = match binding {
                FrameContext::SpriteBank(c) => c.cell_offset,
                FrameContext::Resident(c) => c.cell_offset,
            };
            if !remaining.remove(&offset) {
                return Err(invalid(&format!(
                    "unexpected or duplicate binding for cell {offset}"
                )));
            }
            let cell = match (&document, inputs, binding) {
                (Document::Sprite(doc), Inputs::Sprite { .. }, FrameContext::SpriteBank(c)) => {
                    let image = doc.roots[c.root]
                        .images
                        .get(c.image)
                        .ok_or_else(|| invalid("missing sprite image"))?;
                    preview::sprite_parts(resource, bank, doc, c, |parts| {
                        MappedCell::build(
                            offset,
                            Some(image.offset),
                            parts,
                            &mut pixel_budget,
                            &mut sample_budget,
                        )
                    })?
                }
                (
                    Document::Resident(doc),
                    Inputs::Resident {
                        texture, palette, ..
                    },
                    FrameContext::Resident(c),
                ) => {
                    if texture.0.id != c.texture_resource
                        || palette.0.id != c.palette_resource
                        || texture.0.upload.is_none()
                        || palette.0.palette_upload.is_none()
                    {
                        return Err(invalid(
                            "resident bindings require the named texture and palette uploads",
                        ));
                    }
                    let texture_argument = texture
                        .0
                        .load_argument
                        .ok_or_else(|| invalid("missing texture load argument"))?;
                    let palette_argument = palette
                        .0
                        .load_argument
                        .ok_or_else(|| invalid("missing palette load argument"))?;
                    preview::resident_parts(
                        doc,
                        c,
                        (texture_argument, texture.1),
                        (palette_argument, palette.1),
                        |parts| {
                            MappedCell::build(
                                offset,
                                None,
                                parts,
                                &mut pixel_budget,
                                &mut sample_budget,
                            )
                        },
                    )?
                }
                _ => return Err(invalid("cannot mix sprite and resident bindings")),
            };
            cells.insert(offset, cell);
        }
        if !remaining.is_empty() {
            return Err(invalid(&format!(
                "missing bindings for cells {remaining:?}"
            )));
        }
        let canvas = Canvas::fit(&cells, trace.frames.len())?;
        if trace
            .frames
            .iter()
            .map(|frame| cells[&frame.cell_offset].samples.len())
            .sum::<usize>()
            > MAX_FRAME_PIXELS
        {
            return Err(invalid(
                "repeated cells exceed the total source sample limit",
            ));
        }
        Ok(Self {
            document,
            program,
            program_end,
            trace,
            canvas,
            cells,
        })
    }

    pub(crate) fn metadata(&self, context: &AnimationContext) -> AnimationMetadata {
        AnimationMetadata {
            origin: self.canvas.origin,
            width: self.canvas.width,
            height: self.canvas.height,
            updates_per_second: context.updates_per_second,
            program_offset: context.program_offset,
            program_end: self.program_end,
            steps: self.program.steps().to_vec(),
            trace: self.trace.clone(),
            cells: self
                .cells
                .values()
                .map(|cell| cell.metadata.clone())
                .collect(),
        }
    }

    fn render(&self) -> Vec<WordImage> {
        self.trace
            .frames
            .iter()
            .map(|frame| self.cells[&frame.cell_offset].render(self.canvas))
            .collect()
    }

    fn plays(&self) -> u32 {
        u32::from(self.trace.repeat_from != Some(0))
    }
}
