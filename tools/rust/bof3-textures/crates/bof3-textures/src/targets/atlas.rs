use crate::{
    Error, Result,
    catalog::Resource,
    catalog::record::Binding,
    codecs::{
        formats::{self, Upload},
        png::WordImage,
    },
    readers::display::{command_icon, interface},
};

use super::{
    Extent, Resolved, Still, View,
    pixels::Pixels,
    selection::{Inputs, Item, Selection},
};

pub(super) struct Atlas<'a> {
    pub item: Item<'a>,
    layout: &'a Upload,
    bits: u8,
    palette: Vec<u16>,
    region: Region,
}

#[derive(Clone, Copy)]
struct Region {
    x: usize,
    y: usize,
    width: usize,
    height: usize,
}

impl Region {
    fn rows(self, stride: usize) -> impl Iterator<Item = std::ops::Range<usize>> {
        (self.y..self.y + self.height).map(move |y| {
            let start = y * stride + self.x;
            start..start + self.width
        })
    }
}

fn palette_words(palette: Item<'_>, first: usize, bits: u8) -> Result<Vec<u16>> {
    let layout = palette.resource.palette_upload.as_ref().ok_or_else(|| {
        Error::Invalid(format!(
            "{} is not a qualified palette",
            palette.resource.id
        ))
    })?;
    let words = layout.decode_words(palette.bytes)?;
    let count = 1usize << bits;
    if !first.is_multiple_of(16) || (layout.vram_x_words + first % 256) % 256 + count > 256 {
        return Err(Error::Invalid(
            "palette must start on a CLUT boundary and fit one row".into(),
        ));
    }
    let end = first
        .checked_add(count)
        .ok_or_else(|| Error::Invalid("palette offset overflow".into()))?;
    words.get(first..end).map(<[u16]>::to_vec).ok_or_else(|| {
        Error::Invalid(format!(
            "palette word range {first}..{end} exceeds {}",
            palette.resource.id
        ))
    })
}

fn matches_choice(provided: &Still, choice: &Still) -> bool {
    provided.bits.is_none_or(|bits| Some(bits) == choice.bits)
        && provided
            .first_word
            .is_none_or(|word| Some(word) == choice.first_word)
        && provided
            .palette_resource
            .as_ref()
            .is_none_or(|id| Some(id) == choice.palette_resource.as_ref())
}

fn indexed_choice<'a>(
    inputs: &'a Inputs<'_>,
    resource: &Resource,
    context: &Still,
) -> Result<(Item<'a>, u8, usize)> {
    let candidates = interface::preview_bindings(resource);
    if !candidates.is_empty() {
        let requested = context
            .palette_resource
            .as_deref()
            .map(|id| inputs.item(id))
            .transpose()?;
        let mut matches = Vec::new();
        for (entry, bits, first) in candidates {
            let local = inputs.entry(&resource.source, entry)?;
            let palette = requested
                .filter(|p| {
                    crate::readers::combat::battle::alternate_strike_palette(
                        resource,
                        local.resource,
                        p.resource,
                    )
                })
                .unwrap_or(local);
            let choice = Still {
                bits: Some(bits),
                first_word: Some(first),
                palette_resource: Some(palette.resource.id.clone()),
                ..Still::default()
            };
            if matches_choice(context, &choice) {
                matches.push((palette, bits, first));
            }
        }
        return match matches.as_slice() {
            [only] => Ok(*only),
            [] => Err(Error::Invalid(
                "palette selection is not a qualified preview for this texture".into(),
            )),
            _ => Err(Error::Invalid(
                "ambiguous palette. Supply bits, palette_resource and first_word".into(),
            )),
        };
    }
    let Some(bits @ (4 | 8)) = context.bits else {
        return Err(Error::Invalid("select bits 16 for direct words or 4 or 8 with a qualified palette_resource and first_word".into()));
    };
    let Some(id) = context.palette_resource.as_deref() else {
        return Err(Error::MissingSource(
            "supply palette_resource for this indexed upload".into(),
        ));
    };
    let palette = inputs.item(id)?;
    let size = palette
        .resource
        .palette_upload
        .as_ref()
        .map(|p| p.word_count);
    let first = match context.first_word {
        Some(first) => first,
        None if size == Some(1usize << bits) => 0,
        None => {
            return Err(Error::Invalid(
                "specify first_word to select a single palette".into(),
            ));
        }
    };
    Ok((palette, bits, first))
}

impl<'a> Atlas<'a> {
    pub fn bind(
        inputs: &'a Inputs<'_>,
        selection: &Selection<'a>,
        context: &Still,
    ) -> Result<(Self, Resolved)> {
        if let Some(record) = selection.record
            && record.kind == "command-icon"
        {
            return Self::icon(inputs, selection, context);
        }
        let item = selection.parent;
        let layout = item
            .resource
            .upload
            .as_ref()
            .ok_or_else(|| Error::Invalid("no raw upload".into()))?;
        if selection.record.is_some()
            || context.root.is_some()
            || context.image.is_some()
            || context.palette.is_some()
            || context.frame.is_some()
            || context.texture_resource.is_some()
        {
            return Err(Error::Invalid(
                "raw upload accepts only bits, palette_resource and first_word".into(),
            ));
        }
        let (resolved, bits, palette) = if context.bits == Some(16) {
            if context.first_word.is_some() || context.palette_resource.is_some() {
                return Err(Error::Invalid("direct color cannot select a CLUT".into()));
            }
            (
                Resolved::new(inputs, selection, View::Png(context.clone()), None)?,
                16,
                Vec::new(),
            )
        } else {
            let (colors, bits, first) = indexed_choice(inputs, item.resource, context)?;
            let view = Still {
                bits: Some(bits),
                first_word: Some(first),
                palette_resource: Some(colors.resource.id.clone()),
                ..Still::default()
            };
            let mut resolved = Resolved::new(inputs, selection, View::Png(view), None)?;
            resolved.depends(colors);
            (resolved, bits, palette_words(colors, first, bits)?)
        };
        let region = Region {
            x: 0,
            y: 0,
            width: layout.width_words() * usize::from(16 / bits),
            height: layout.height(),
        };
        let mut result = resolved;
        result.writable(item, item.resource.extent());
        Ok((
            Self {
                item,
                layout,
                bits,
                palette,
                region,
            },
            result,
        ))
    }

    fn icon(
        inputs: &'a Inputs<'_>,
        selection: &Selection<'a>,
        context: &Still,
    ) -> Result<(Self, Resolved)> {
        let record = selection
            .record
            .ok_or_else(|| Error::Invalid("select an executable command icon".into()))?;
        let Some(Binding::CommandIcon {
            selector,
            uv,
            size,
            page,
            clut,
        }) = record.binding.as_deref()
        else {
            return Err(Error::Invalid("missing command-icon binding".into()));
        };
        let item = match context.texture_resource.as_deref() {
            Some(id) => inputs.item(id)?,
            None if *selector < 12 => inputs.entry(command_icon::FIRST, 3)?,
            None => {
                return Err(Error::Invalid(
                    "several menu sheets supply this icon, specify texture_resource".into(),
                ));
            }
        };
        if !command_icon::icon_sheet(*selector, item.resource) {
            return Err(Error::Invalid(format!(
                "{} does not supply command icon {selector}",
                item.resource.id
            )));
        }
        let colors = inputs.entry(command_icon::FIRST, 8)?;
        let clut_layout = colors
            .resource
            .palette_upload
            .as_ref()
            .ok_or_else(|| Error::Invalid("missing command palette".into()))?;
        let first = (usize::from(*clut >> 6) * 256 + usize::from(*clut & 63) * 16)
            .checked_sub(clut_layout.vram_y * 256 + clut_layout.vram_x_words)
            .ok_or_else(|| Error::Invalid("command palette location exceeds the bank".into()))?;
        let layout = item
            .resource
            .upload
            .as_ref()
            .ok_or_else(|| Error::Invalid("missing command texture".into()))?;
        let invalid = || Error::Invalid("command icon exceeds the selected page".into());
        let x = (usize::from(*page & 15) * 256 + usize::from(uv[0]))
            .checked_sub(layout.x_words * 4)
            .ok_or_else(invalid)?;
        let y = (usize::from((*page >> 4) & 1) * 256 + usize::from(uv[1]))
            .checked_sub(layout.y)
            .ok_or_else(invalid)?;
        let side = usize::from(*size);
        let region = Region {
            x,
            y,
            width: side,
            height: side,
        };
        if x + side > layout.width_words() * 4 || y + side > layout.height() {
            return Err(invalid());
        }
        let choice = Still {
            bits: Some(4),
            texture_resource: Some(item.resource.id.clone()),
            palette_resource: Some(colors.resource.id.clone()),
            first_word: Some(first),
            ..Still::default()
        };
        if !matches_choice(context, &choice)
            || context.root.is_some()
            || context.image.is_some()
            || context.palette.is_some()
            || context.frame.is_some()
        {
            return Err(Error::Invalid(
                "command icon context conflicts with the executable".into(),
            ));
        }
        let mut resolved = Resolved::new(inputs, selection, View::Png(choice), Some(record))?;
        resolved.depends(colors);
        for row in y..y + side {
            for word in x / 4..(x + side).div_ceil(4) {
                let chunk = row / 32 * layout.chunks_per_row + word / 32;
                if chunk >= layout.chunks || layout.skipped_chunks.contains(&chunk) {
                    return Err(invalid());
                }
                let offset = chunk * formats::CHUNK_BYTES + (row % 32 * 32 + word % 32) * 2;
                resolved.writable(item, Extent::file(item.resource.offset + offset as u64, 2));
            }
        }
        Ok((
            Self {
                item,
                layout,
                bits: 4,
                palette: palette_words(colors, first, 4)?,
                region,
            },
            resolved,
        ))
    }

    pub fn pixels(&self, bytes: &[u8]) -> Result<Pixels> {
        let words = self.layout.linear_words(bytes)?;
        let Region { width, height, .. } = self.region;
        if self.bits == 16 {
            return Ok(Pixels::Direct(WordImage {
                width,
                height,
                words,
            }));
        }
        let full = formats::indices(&words, self.bits)?;
        let stride = self.layout.width_words() * usize::from(16 / self.bits);
        let indices = self
            .region
            .rows(stride)
            .flat_map(|row| full[row].iter().copied())
            .collect();
        Pixels::indexed(width, height, indices, &self.palette)
    }

    pub fn encode(&self, pixels: &Pixels) -> Result<Vec<u8>> {
        match pixels {
            Pixels::Direct(image) => self.layout.encode_words(&image.words, self.item.bytes),
            Pixels::Indexed { image, .. } => {
                let words = self.layout.linear_words(self.item.bytes)?;
                let mut full = formats::indices(&words, self.bits)?;
                let stride = self.layout.width_words() * usize::from(16 / self.bits);
                for (range, row) in self
                    .region
                    .rows(stride)
                    .zip(image.indices.chunks_exact(image.width))
                {
                    full[range].copy_from_slice(row);
                }
                self.layout.encode_words(
                    &formats::words_from_indices(&full, self.bits)?,
                    self.item.bytes,
                )
            }
        }
    }
}
