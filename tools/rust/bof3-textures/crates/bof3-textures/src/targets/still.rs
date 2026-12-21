use std::borrow::Cow;

use crate::{
    Error, Result,
    codecs::{bank, png::WordImage},
    readers::display::save_icon,
};

use super::{
    Resolved, Still, View,
    atlas::Atlas,
    pixels::Pixels,
    selection::{Inputs, Item, Selection},
    sprite::Sprite,
};

pub(super) enum Storage<'a> {
    Atlas(Atlas<'a>),
    Palette(Item<'a>),
    Sprite { item: Item<'a>, binding: Sprite },
    Frame { item: Item<'a>, frame: usize },
}

impl<'a> Item<'a> {
    pub fn decoded(&self) -> Result<Cow<'a, [u8]>> {
        if self.resource.bank.is_some() {
            Ok(Cow::Owned(bank::decode(self.bytes)?.bytes))
        } else {
            Ok(Cow::Borrowed(self.bytes))
        }
    }

    pub fn transport(&self, decoded: Vec<u8>) -> Result<Vec<u8>> {
        if self.resource.bank.is_none() {
            return Ok(decoded);
        }
        let encoded = bank::encode(&decoded, self.bytes)?;
        if bank::decode(&encoded)?.bytes != decoded {
            return Err(Error::Verification(format!(
                "{} compressed bytes do not reproduce edited bank",
                self.resource.id
            )));
        }
        Ok(encoded)
    }
}

impl<'a> Storage<'a> {
    pub fn bind(
        inputs: &'a Inputs<'_>,
        selection: &Selection<'a>,
        ctx: &Still,
    ) -> Result<(Self, Resolved)> {
        let item = selection.parent;
        let resource = item.resource;
        if (ctx.indices || ctx.sampled || ctx.party.is_some()) && resource.sprite_bank.is_none() {
            return Err(Error::Invalid(
                "party, sampled and indices require a classified bank image".into(),
            ));
        }
        if resource.upload.is_some() || selection.record.is_some_and(|r| r.kind == "command-icon") {
            let (atlas, resolved) = Atlas::bind(inputs, selection, ctx)?;
            return Ok((Self::Atlas(atlas), resolved));
        }
        if resource.palette_upload.is_some() {
            if *ctx != Still::default()
                && *ctx
                    != (Still {
                        bits: Some(16),
                        ..Still::default()
                    })
            {
                return Err(Error::Invalid(
                    "a palette uses its direct color words without image selectors".into(),
                ));
            }
            let mut resolved = Resolved::new(
                inputs,
                selection,
                View::Png(Still {
                    bits: Some(16),
                    ..Still::default()
                }),
                None,
            )?;
            resolved.writable(item, resource.extent());
            return Ok((Self::Palette(item), resolved));
        }
        if let Some(info) = &resource.save_icon {
            let from_record = selection
                .record
                .and_then(|r| info.frame_offsets.iter().position(|&n| n == r.offset));
            let frame = ctx.frame.or(from_record).ok_or_else(|| {
                Error::Invalid("select a save icon frame from 0 through 2".into())
            })?;
            if *ctx
                != (Still {
                    frame: ctx.frame,
                    ..Still::default()
                })
            {
                return Err(Error::Invalid(
                    "save icons accept only a frame selector".into(),
                ));
            }
            let offset = info
                .frame_offsets
                .get(frame)
                .ok_or_else(|| Error::Invalid("invalid save icon frame".into()))?;
            let record = inputs.record(item, "save-icon-frame", *offset)?;
            let mut resolved = Resolved::new(
                inputs,
                selection,
                View::Png(Still {
                    frame: Some(frame),
                    ..Still::default()
                }),
                Some(record),
            )?;
            resolved.writable(item, record.extent());
            return Ok((Self::Frame { item, frame }, resolved));
        }
        if resource.sprite_bank.is_some() {
            let (binding, resolved) = Sprite::bind(inputs, selection, ctx)?;
            return Ok((Self::Sprite { item, binding }, resolved));
        }
        Err(Error::Invalid(format!(
            "{} is not a classified editable image. Select a texture, palette, bank image, command icon or save frame",
            resource.id
        )))
    }

    pub fn item(&self) -> Item<'a> {
        match self {
            Self::Atlas(atlas) => atlas.item,
            Self::Sprite { item, .. } | Self::Frame { item, .. } | Self::Palette(item) => *item,
        }
    }

    pub fn pixels(&self, bytes: &[u8]) -> Result<Pixels> {
        let item = Item {
            resource: self.item().resource,
            bytes,
        };
        let missing = || Error::Invalid("image lost its original layout".into());
        match self {
            Self::Atlas(atlas) => atlas.pixels(bytes),
            Self::Palette(_) => {
                let layout = item.resource.palette_upload.as_ref().ok_or_else(missing)?;
                let words = layout.decode_words(bytes)?;
                let width = if words.len().is_multiple_of(256) {
                    256
                } else {
                    16
                };
                Ok(Pixels::Direct(WordImage {
                    width,
                    height: words.len() / width,
                    words,
                }))
            }
            Self::Frame { frame, .. } => {
                let info = item.resource.save_icon.as_ref().ok_or_else(missing)?;
                let images = save_icon::decode(bytes, info)?;
                Pixels::indexed(
                    info.width,
                    info.height,
                    images.frames[*frame].clone(),
                    &images.palette.words,
                )
            }
            Self::Sprite { binding, .. } => binding.pixels(item),
        }
    }

    pub fn replace(&self, original: &Pixels, image: &[u8]) -> Result<Vec<u8>> {
        let item = self.item();
        let edited = original.edited(image)?;
        if *original == edited {
            return Ok(item.bytes.to_vec());
        }
        let invalid = || Error::Invalid("edit does not match its original target layout".into());
        let payload = match (self, &edited) {
            (Self::Atlas(atlas), _) => atlas.encode(&edited)?,
            (Self::Palette(_), Pixels::Direct(colors)) => item
                .resource
                .palette_upload
                .as_ref()
                .ok_or_else(invalid)?
                .encode_words(&colors.words, item.bytes)?,
            (Self::Frame { frame, .. }, Pixels::Indexed { image, .. }) => {
                let info = item.resource.save_icon.as_ref().ok_or_else(invalid)?;
                let mut images = save_icon::decode(item.bytes, info)?;
                images.frames[*frame].clone_from(&image.indices);
                save_icon::encode(item.bytes, info, &images)?
            }
            (Self::Sprite { binding, .. }, Pixels::Indexed { image, .. }) => {
                binding.replace(item, image)?
            }
            _ => return Err(invalid()),
        };
        if self.pixels(&payload)? != edited {
            return Err(Error::Verification(format!(
                "{}: edited pixels differ on reopen",
                item.resource.id
            )));
        }
        Ok(payload)
    }
}
