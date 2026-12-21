use crate::{
    Error, Result,
    catalog::Record,
    codecs::{IndexedImage, bank_image},
    interchange::party::sampled_texels,
    readers::combat::{battle::Route, sprite_bank},
};

use super::{
    Resolved, Still, View,
    pixels::Pixels,
    selection::{Inputs, Item, Selection},
};

pub(super) struct Sprite {
    root: usize,
    image: usize,
    descriptor: bank_image::Info,
    colors: Colors,
}

enum Colors {
    Local(Vec<u16>),
    Sampled { words: Vec<u16>, samples: Vec<bool> },
    Indices,
}

fn selected_image(
    document: &sprite_bank::Document,
    request: &Still,
    record: Option<&Record>,
) -> Result<(usize, usize)> {
    if request.bits.is_some_and(|bits| bits != 8)
        || request.texture_resource.is_some()
        || request.palette_resource.is_some()
        || request.frame.is_some()
        || request.first_word.is_some()
    {
        return Err(Error::Invalid(
            "bank images require root, image and a palette, party order or indices=true".into(),
        ));
    }
    let mut selected = None;
    for (root_index, root) in document.roots.iter().enumerate() {
        if request.root.is_some_and(|i| i != root_index) {
            continue;
        }
        for (image_index, image) in root.images.iter().enumerate() {
            if request.image.is_some_and(|i| i != image_index)
                || record.is_some_and(|r| r.kind != "bank-image" || r.offset != image.offset)
            {
                continue;
            }
            if selected.replace((root_index, image_index)).is_some() {
                return Err(Error::Invalid(
                    "ambiguous bank image. Supply root and image".into(),
                ));
            }
        }
    }
    let (root_index, image) = selected.ok_or_else(|| {
        Error::Invalid("unclassified root or image, or inconsistent bank-image record".into())
    })?;
    Ok((root_index, image))
}

impl Sprite {
    pub fn bind(
        inputs: &Inputs<'_>,
        selection: &Selection<'_>,
        ctx: &Still,
    ) -> Result<(Self, Resolved)> {
        let item = selection.parent;
        let decoded = item.decoded()?;
        let document = sprite_bank::decode(&decoded)?;
        let (root, image) = selected_image(&document, ctx, selection.record)?;
        let row = &document.roots[root];
        let descriptor = row.images[image].clone();
        let record = inputs.record(item, "bank-image", descriptor.offset)?;
        let mut view = Still {
            root: Some(root),
            image: Some(image),
            indices: ctx.indices,
            sampled: ctx.sampled,
            party: ctx.party,
            bits: Some(8),
            ..Still::default()
        };
        let sampled = |slot, words: Vec<u16>| {
            if words.first() != Some(&0) {
                return Err(Error::Invalid(
                    "sampled sheets require transparent index zero".into(),
                ));
            }
            Ok(Colors::Sampled {
                samples: sampled_texels(slot, &decoded, row, image)?,
                words,
            })
        };
        let colors = match (ctx.indices, ctx.sampled, ctx.party, ctx.palette) {
            (true, false, None, None) => Colors::Indices,
            (false, false, Some(order), None) => {
                let party = order.bind(item.resource, &document, root, image)?;
                sampled(party.slot, party.words)?
            }
            (false, restrict, None, slot) => {
                let slot = match slot {
                    Some(index) if index < row.palettes.len() => index,
                    None if row.palettes.len() == 1 => 0,
                    _ => {
                        return Err(Error::Invalid(format!(
                            "select one of {} palette slots for root {root}",
                            row.palettes.len()
                        )));
                    }
                };
                view.palette = Some(slot);
                let words = row.palettes[slot].words.to_vec();
                if restrict {
                    if document.roots.len() != 1
                        || !item
                            .resource
                            .battle_request
                            .as_ref()
                            .is_some_and(|r| matches!(r.route, Route::Transformation { .. }))
                    {
                        return Err(Error::Invalid(
                            "sampled requires a single-root transformation and its palette".into(),
                        ));
                    }
                    sampled(0, words)?
                } else {
                    Colors::Local(words)
                }
            }
            _ => {
                return Err(Error::Invalid(
                    "choose a local palette (optionally sampled), party or indices=true".into(),
                ));
            }
        };
        let mut resolved = Resolved::new(inputs, selection, View::Png(view), Some(record))?;
        resolved.writable(item, record.image_body(decoded.len())?);
        Ok((
            Self {
                root,
                image,
                descriptor,
                colors,
            },
            resolved,
        ))
    }

    fn bytes(&self, decoded: &[u8]) -> Result<Vec<u8>> {
        Ok(bank_image::decode(decoded, self.descriptor.offset, self.descriptor.end)?.bytes)
    }

    pub fn pixels(&self, item: Item<'_>) -> Result<Pixels> {
        let width = usize::from(self.descriptor.width_words) * 2;
        let height = usize::from(self.descriptor.height);
        let mut values = self.bytes(&item.decoded()?)?;
        let palette = match &self.colors {
            Colors::Indices => return Pixels::indices(width, height, values),
            Colors::Local(words) => {
                if let Some(&index) = values.iter().find(|&&i| usize::from(i) >= words.len()) {
                    return Err(Error::Invalid(format!(
                        "bank image {} uses index {index} outside its local palette. Supply party slot order, sampled=true for a transformation or indices=true for stored bytes",
                        self.image
                    )));
                }
                words.as_slice()
            }
            Colors::Sampled { words, samples } => {
                for (pos, (index, &sampled)) in values.iter_mut().zip(samples).enumerate() {
                    if !sampled {
                        *index = 0;
                    } else if usize::from(*index) >= words.len() {
                        return Err(Error::Invalid(format!(
                            "pixel ({},{}) uses index {index} beyond the selected palette range",
                            pos % width,
                            pos / width
                        )));
                    }
                }
                words.as_slice()
            }
        };
        Pixels::indexed(width, height, values, palette)
    }

    pub fn replace(&self, item: Item<'_>, plane: &IndexedImage) -> Result<Vec<u8>> {
        let decoded = item.decoded()?;
        let document = sprite_bank::decode(&decoded)?;
        let mut bytes = self.bytes(&decoded)?;
        for (pos, (&index, byte)) in plane.indices.iter().zip(&mut bytes).enumerate() {
            if let Colors::Sampled { samples, .. } = &self.colors
                && !samples[pos]
            {
                if index != 0 {
                    return Err(Error::Invalid(format!(
                        "pixel ({},{}) is outside the selected sprite programs",
                        pos % plane.width,
                        pos / plane.width
                    )));
                }
                continue;
            }
            *byte = index;
        }
        let change = sprite_bank::ImageEdit {
            root: self.root,
            image: self.image,
            bytes: &bytes,
        };
        item.transport(sprite_bank::encode_images(&decoded, &document, &[change])?)
    }
}
