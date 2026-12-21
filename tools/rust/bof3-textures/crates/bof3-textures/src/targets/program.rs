use crate::{
    Error, Result,
    interchange::animated::{self, AnimationMetadata},
};

use super::{
    AnimationContext, Extent, FrameContext, Resolved, View,
    selection::{Inputs, Item, Selection},
};

#[derive(Clone, Copy)]
enum Draw<'a> {
    Sprite,
    Resident {
        texture: Item<'a>,
        palette: Item<'a>,
    },
}

pub(super) struct Program<'a> {
    item: Item<'a>,
    bank: std::borrow::Cow<'a, [u8]>,
    sequence: animated::Sequence,
    draw: Draw<'a>,
    pub metadata: AnimationMetadata,
}

impl<'a> Draw<'a> {
    fn inputs<'b>(self, item: Item<'a>, bank: &'b [u8]) -> animated::Inputs<'b>
    where
        'a: 'b,
    {
        let resource = item.resource;
        match self {
            Self::Sprite => animated::Inputs::Sprite { resource, bank },
            Self::Resident { texture, palette } => animated::Inputs::Resident {
                resource,
                bank,
                texture: (texture.resource, texture.bytes),
                palette: (palette.resource, palette.bytes),
            },
        }
    }
}

impl<'a> Program<'a> {
    pub fn bind(
        inputs: &'a Inputs<'_>,
        selected: &Selection<'a>,
        context: &AnimationContext,
    ) -> Result<(Self, Resolved)> {
        let item = selected.parent;
        let r = item.resource;
        let record = inputs.record(item, "animation-program", context.program_offset)?;
        let mut resolved =
            Resolved::new(inputs, selected, View::Apng(context.clone()), Some(record))?;
        let draw = match context.cells.first() {
            Some(FrameContext::SpriteBank(_)) if r.sprite_bank.is_some() => Draw::Sprite,
            Some(FrameContext::Resident(cell)) if r.resident_animation.is_some() => {
                let texture = inputs.item(&cell.texture_resource)?;
                let palette = inputs.item(&cell.palette_resource)?;
                resolved.depends(texture);
                resolved.depends(palette);
                Draw::Resident { texture, palette }
            }
            _ => {
                return Err(Error::Invalid(format!(
                    "{} requires matching sprite or resident frame bindings",
                    r.id
                )));
            }
        };
        let bank = item.decoded()?;
        let sequence = animated::Sequence::bind(draw.inputs(item, &bank), context)?;
        let metadata = sequence.metadata(context);
        resolved.width = metadata.width;
        resolved.height = metadata.height;
        resolved.frames = metadata.trace.frames.len();
        for offset in sequence.duration_offsets() {
            resolved.writable(
                item,
                Extent {
                    space: record.coordinate_space,
                    offset: (metadata.program_offset + offset) as u64,
                    length: 1,
                },
            );
        }
        match draw {
            Draw::Sprite => {
                for offset in sequence.image_offsets() {
                    let record = inputs.record(item, "bank-image", offset)?;
                    resolved.writable(item, record.image_body(bank.len())?);
                }
            }
            Draw::Resident { texture, .. } => {
                let mut sampled = vec![false; texture.bytes.len()];
                for offset in sequence.texture_bytes() {
                    *sampled.get_mut(offset).ok_or_else(|| {
                        Error::Invalid("animation sample outside upload".into())
                    })? = true;
                }
                let mut start = texture.resource.offset;
                for run in sampled.chunk_by(|a, b| a == b) {
                    if run[0] {
                        resolved.writable(texture, Extent::file(start, run.len() as u64));
                    }
                    start += run.len() as u64;
                }
            }
        }
        Ok((
            Self {
                item,
                draw,
                metadata,
                sequence,
                bank,
            },
            resolved,
        ))
    }

    pub fn encode(&self) -> Result<Vec<u8>> {
        self.sequence.encode_apng(self.metadata.updates_per_second)
    }

    pub fn replace(&self, context: &AnimationContext, image: &[u8]) -> Result<super::Changes<'a>> {
        let edit = self.sequence.repack(
            self.draw.inputs(self.item, &self.bank),
            context,
            &self.metadata,
            image,
        )?;
        let mut changes = super::Changes::new(edit.affected);
        changes.add(self.item, self.item.transport(edit.bank)?)?;
        match (self.draw, edit.texture) {
            (Draw::Resident { texture, .. }, Some(data)) => changes.add(texture, data)?,
            (_, None) => (),
            _ => {
                return Err(Error::Invalid(
                    "animation supplied an unbound upload".into(),
                ));
            }
        }
        Ok(changes)
    }
}
