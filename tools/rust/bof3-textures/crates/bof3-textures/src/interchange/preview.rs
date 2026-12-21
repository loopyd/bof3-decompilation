//! Source derivatives from explicit sprite bindings or conditional atlas palettes.

use serde::{Deserialize, Serialize};

use crate::{
    Error, Result,
    catalog::{Index, Resource},
    codecs::{
        bank_image, formats,
        palette::Palette,
        png::{IndexedImage, WordImage},
    },
    interchange::composition::{
        self, DrawContext, SampleState, SourceFrame, SourcePart, WordRegion,
    },
    readers::combat::{battle, sprite_bank},
    readers::display::interface,
};

/// Explicit source families, with no format guessing or capture fallback.
#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(tag = "schema")]
pub enum FrameContext {
    #[serde(rename = "bof3.sprite-frame-context/v1")]
    SpriteBank(SpriteFrameContext),
    #[serde(rename = "bof3.resident-frame-context/v1")]
    Resident(ResidentFrameContext),
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct SpriteFrameContext {
    pub root: usize,
    pub image: usize,
    pub palette: usize,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub palette_stage: Option<PaletteStage>,
    pub cell_offset: usize,
    pub entity: Vec<u8>,
    pub graph_type: u8,
    pub texture_origin: [usize; 2],
    pub palette_origin: [usize; 2],
    pub draw_mode: u32,
    pub texture_window: u32,
    pub part_order: Vec<usize>,
}

impl SpriteFrameContext {
    pub(crate) fn same_binding(&self, other: &Self) -> bool {
        self.root == other.root
            && self.palette_stage == other.palette_stage
            && (self.palette_stage.is_none()
                || (self.image == other.image
                    && self.palette == other.palette
                    && self.entity.get(5) == other.entity.get(5)
                    && self.entity.get(0x4b) == other.entity.get(0x4b)))
    }
}

#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(rename_all = "kebab-case")]
pub enum PaletteStage {
    BattleStp,
    /// Start of a party draw, before later palette or status changes.
    Party(super::party::PartyOrder),
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct ResidentFrameContext {
    pub texture_resource: String,
    pub palette_resource: String,
    pub cell_offset: usize,
    pub entity: Vec<u8>,
    pub graph_type: u8,
    pub draw_mode: u32,
    pub texture_window: u32,
    pub part_order: Vec<usize>,
}

struct CellContext<'a> {
    entity: &'a [u8],
    graph_type: u8,
    draw_mode: u32,
    texture_window: u32,
    part_order: &'a [usize],
}

impl CellContext<'_> {
    fn with_parts<T>(
        &self,
        cell: &crate::readers::combat::cell::Cell,
        texture: &[WordRegion<'_>],
        palette: &[WordRegion<'_>],
        render: impl FnOnce(&[SourcePart<'_>]) -> Result<T>,
    ) -> Result<T> {
        let invalid = |reason: &str| Error::Invalid(format!("source-frame context: {reason}"));
        if !(0x60..=0x98).contains(&self.entity.len()) {
            return Err(invalid("entity must contain 96 through 152 bytes"));
        }
        if self.part_order.len() != cell.parts.len() {
            return Err(invalid(
                "part order must include every cell part exactly once",
            ));
        }
        let mut seen = vec![false; cell.parts.len()];
        for &index in self.part_order {
            let slot = seen
                .get_mut(index)
                .ok_or_else(|| invalid("part order index exceeds cell parts"))?;
            if std::mem::replace(slot, true) {
                return Err(invalid("part order repeats a cell part"));
            }
        }
        let state = SampleState::from_commands(self.draw_mode, self.texture_window)?;
        let geometry = composition::compose(
            cell,
            DrawContext::from_entity(self.entity, self.graph_type)?,
        )?;
        let parts: Vec<_> = self
            .part_order
            .iter()
            .map(|&index| SourcePart {
                geometry: &geometry[index],
                state,
                texture,
                palette,
            })
            .collect();
        render(&parts)
    }
}

/// Sample caller-selected records, without inferring an active entity or upload.
pub fn sprite_frame(
    resource: &Resource,
    source: &[u8],
    context: &SpriteFrameContext,
) -> Result<SourceFrame> {
    let document = sprite_bank::decode(source)?;
    sprite_parts(resource, source, &document, context, composition::assemble)
}

pub(crate) fn sprite_parts<T>(
    resource: &Resource,
    source: &[u8],
    document: &sprite_bank::Document,
    context: &SpriteFrameContext,
    render: impl FnOnce(&[SourcePart<'_>]) -> Result<T>,
) -> Result<T> {
    let invalid = |reason: &str| Error::Invalid(format!("source-frame context: {reason}"));
    let root = document
        .roots
        .get(context.root)
        .ok_or_else(|| invalid("missing root"))?;
    let palette = root
        .palettes
        .get(context.palette)
        .ok_or_else(|| invalid("missing palette"))?;
    let words = match context.palette_stage {
        None => palette.words.to_vec(),
        Some(PaletteStage::Party(order)) => {
            let staged = order.bind(resource, document, context.root, context.image)?;
            if context.palette != 0 {
                return Err(invalid("initial party colors require palette zero"));
            }
            super::party::validate_frame(resource, source, root, context, staged.slot)?;
            staged.words
        }
        Some(PaletteStage::BattleStp) if battle::whelp(resource) => {
            let e = &context.entity;
            if context.root != 2
                || context.palette != 0
                || context.palette_origin != [0, 495]
                || e.len() < 0x60
                || e[0] & 1 == 0
                || e[5] != 0
                || e[0x24] & 4 != 0
                || e[0x27] != 120
                || e[0x28] != 2
                || e[0x4c..0x50] != 0x8007_a80cu32.to_le_bytes()
            {
                return Err(invalid(
                    "battle STP requires active Whelp root 2, slot 0 and CLUT 0x7BC0",
                ));
            }
            battle::DisplayPalette::project(document)?.words.to_vec()
        }
        Some(PaletteStage::BattleStp) => {
            let actor = &context.entity;
            if actor.len() < 0x82 || actor[0x80] & 0x80 != 0 {
                return Err(invalid(
                    "battle STP needs the actor status at +0x80 with bit 7 clear",
                ));
            }
            let slot = actor[5];
            if document.roots.len() != 1
                || !resource
                    .battle_request
                    .as_ref()
                    .is_some_and(|request| request.staged_form(slot, context.palette))
            {
                return Err(invalid(
                    "unsupported transformation bank, palette or actor slot for battle STP",
                ));
            }
            super::party::validate_frame(resource, source, root, context, slot)?;
            let mut words = palette.words;
            battle::mark_palette_high_bits(&mut words);
            words.to_vec()
        }
    };
    sprite_cell_parts(source, root, context, words, render)
}

fn sprite_cell_parts<T>(
    source: &[u8],
    root: &sprite_bank::Root,
    context: &SpriteFrameContext,
    words: Vec<u16>,
    render: impl FnOnce(&[SourcePart<'_>]) -> Result<T>,
) -> Result<T> {
    let invalid = |reason: &str| Error::Invalid(format!("source-frame context: {reason}"));
    let image = root
        .images
        .get(context.image)
        .ok_or_else(|| invalid("missing image"))?;
    let cell = root
        .cells
        .iter()
        .find(|cell| cell.offset == context.cell_offset)
        .ok_or_else(|| invalid("cell offset is not a declared cell in this root"))?;
    let decoded = bank_image::decode(source, image.offset, image.end)?;
    let texture = WordImage {
        width: usize::from(image.width_words),
        height: usize::from(image.height),
        words: decoded
            .bytes
            .as_chunks::<2>()
            .0
            .iter()
            .map(|bytes| u16::from_le_bytes(*bytes))
            .collect(),
    };
    let palette = WordImage {
        width: words.len(),
        height: 1,
        words,
    };
    let texture = [WordRegion::new(
        context.texture_origin[0],
        context.texture_origin[1],
        &texture,
    )?];
    let palette = [WordRegion::new(
        context.palette_origin[0],
        context.palette_origin[1],
        &palette,
    )?];
    CellContext {
        entity: &context.entity,
        graph_type: context.graph_type,
        draw_mode: context.draw_mode,
        texture_window: context.texture_window,
        part_order: &context.part_order,
    }
    .with_parts(cell, &texture, &palette, render)
}

/// Sample a declared resident cell from separate original upload sources.
/// Descriptor coordinates identify candidate words, not completed GPU transfers.
pub fn resident_frame(
    source: &[u8],
    context: &ResidentFrameContext,
    texture: (u32, &[u8]),
    palette: (u32, &[u8]),
) -> Result<SourceFrame> {
    let document = crate::readers::combat::resident::decode(source)?;
    resident_parts(&document, context, texture, palette, composition::assemble)
}

pub(crate) fn resident_parts<T>(
    document: &crate::readers::combat::resident::Document,
    context: &ResidentFrameContext,
    texture: (u32, &[u8]),
    palette: (u32, &[u8]),
    render: impl FnOnce(&[SourcePart<'_>]) -> Result<T>,
) -> Result<T> {
    let invalid = |reason: &str| Error::Invalid(format!("resident source frame: {reason}"));
    let cell = document
        .cells
        .iter()
        .find(|cell| cell.offset == context.cell_offset)
        .ok_or_else(|| invalid("cell offset is not a declared resident cell"))?;
    let (argument, bytes) = texture;
    if bytes.len() > 1024 * 1024 {
        return Err(invalid("texture upload exceeds VRAM capacity"));
    }
    let upload = formats::Upload::from_argument(argument, bytes.len())?;
    let chunks: Vec<_> = bytes
        .as_chunks::<{ formats::CHUNK_BYTES }>()
        .0
        .iter()
        .enumerate()
        .filter(|(index, _)| !upload.skipped_chunks.contains(index))
        .map(|(index, bytes)| {
            (
                index * formats::CHUNK_BYTES,
                upload.position(index),
                WordImage {
                    width: 32,
                    height: 32,
                    words: bytes
                        .as_chunks::<2>()
                        .0
                        .iter()
                        .map(|b| u16::from_le_bytes(*b))
                        .collect(),
                },
            )
        })
        .collect();
    let texture = chunks
        .iter()
        .map(|(offset, (x, y), image)| Ok(WordRegion::new(*x, *y, image)?.at_offset(*offset)))
        .collect::<Result<Vec<_>>>()?;
    let (address, bytes) = palette;
    let upload = crate::codecs::palette::PaletteUpload::from_argument(address, bytes.len())
        .ok_or_else(|| invalid("palette outside staging buffer"))?;
    let words = upload.decode_words(bytes)?;
    let mut column = upload.vram_x_words;
    let mut row = upload.vram_y;
    let mut rows = Vec::new();
    let mut remaining = words.as_slice();
    while !remaining.is_empty() {
        let count = remaining.len().min(256 - column);
        rows.push((
            column,
            row,
            WordImage {
                width: count,
                height: 1,
                words: remaining[..count].to_vec(),
            },
        ));
        remaining = &remaining[count..];
        column = 0;
        row += 1;
    }
    let palette = rows
        .iter()
        .map(|(x, y, image)| WordRegion::new(*x, *y, image))
        .collect::<Result<Vec<_>>>()?;
    CellContext {
        entity: &context.entity,
        graph_type: context.graph_type,
        draw_mode: context.draw_mode,
        texture_window: context.texture_window,
        part_order: &context.part_order,
    }
    .with_parts(cell, &texture, &palette, render)
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Info {
    pub member: String,
    pub palette_resource: String,
    pub bits: u8,
    pub first_word: usize,
}

pub(crate) fn exports(index: &Index, resource: &Resource, directory: &str) -> Result<Vec<Info>> {
    interface::preview_bindings(resource)
        .into_iter()
        .enumerate()
        .map(|(number, (entry, bits, first_word))| {
            let palette = index
                .resources
                .iter()
                .find(|other| other.source == resource.source && other.entry == Some(entry))
                .ok_or_else(|| {
                    Error::Invalid(format!("{}: missing preview palette", resource.id))
                })?;
            Ok(Info {
                member: format!("{directory}/preview-{number}.png"),
                palette_resource: palette.id.clone(),
                bits,
                first_word,
            })
        })
        .collect()
}

pub(crate) fn image(
    index: &Index,
    resource: &Resource,
    view: &Info,
    snapshot: &[u8],
) -> Result<IndexedImage> {
    if !matches!(view.bits, 4 | 8) {
        return Err(Error::Invalid(
            "preview requires 4-bit or 8-bit indices".into(),
        ));
    }
    let palette_resource = index
        .resources
        .iter()
        .find(|other| other.id == view.palette_resource && other.source == resource.source)
        .ok_or_else(|| Error::Invalid("preview palette is outside its source snapshot".into()))?;
    let payload = |item: &Resource| {
        let end = item
            .offset
            .checked_add(item.size)
            .and_then(|end| usize::try_from(end).ok());
        usize::try_from(item.offset)
            .ok()
            .zip(end)
            .and_then(|(start, end)| snapshot.get(start..end))
            .ok_or_else(|| Error::Invalid(format!("{} exceeds preview snapshot", item.id)))
    };
    let words = palette_resource
        .palette_upload
        .as_ref()
        .ok_or_else(|| Error::Invalid("preview palette has no qualified word layout".into()))?
        .decode_words(payload(palette_resource)?)?;
    let end = view
        .first_word
        .checked_add(1usize << view.bits)
        .ok_or_else(|| Error::Invalid("preview palette range overflow".into()))?;
    let palette = Palette {
        words: words
            .get(view.first_word..end)
            .ok_or_else(|| Error::Invalid("preview palette exceeds its source words".into()))?
            .to_vec(),
    };
    let upload = resource
        .upload
        .as_ref()
        .ok_or_else(|| Error::Invalid("preview atlas has no qualified word layout".into()))?;
    palette.image(
        upload.width_words() * usize::from(16 / view.bits),
        upload.height(),
        formats::indices(&upload.linear_words(payload(resource)?)?, view.bits)?,
    )
}
