use std::collections::BTreeSet;

use serde::{Deserialize, Serialize};

use crate::{Error, Result, catalog::Resource, readers::combat::sprite_bank};

use super::{
    animation::{self, PlaybackMode},
    composition::{self, DrawContext, SampleState},
    preview::SpriteFrameContext,
};

/// Root ordinals in physical party slot order, immediately after the three
/// palette-zero copies. A later palette write requires a different binding.
#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(transparent)]
pub struct PartyOrder(pub [u8; 3]);

pub(crate) struct PartyPalette {
    pub slot: u8,
    pub words: Vec<u16>,
}

impl PartyOrder {
    pub(crate) fn bind(
        self,
        resource: &Resource,
        bank: &sprite_bank::Document,
        root: usize,
        image: usize,
    ) -> Result<PartyPalette> {
        let mut sorted = self.0;
        sorted.sort_unstable();
        if sorted != [0, 1, 2] {
            return Err(Error::Invalid(
                "party must list roots 0, 1 and 2 once each in slot order".into(),
            ));
        }
        if bank.roots.len() != 3
            || !(resource.battle_request.is_some()
                || resource
                    .stream_request
                    .as_ref()
                    .is_some_and(|s| s.party_records.is_some()))
        {
            return Err(Error::Invalid(
                "party colors require a classified three-root party bank".into(),
            ));
        }
        let slot = self
            .0
            .iter()
            .position(|&id| usize::from(id) == root)
            .ok_or_else(|| Error::Invalid("selected root is absent from party".into()))?;
        // GAME 0x801C13DC calls SLUS 0x80166C48 once per actor. The GPU
        // continues into the next slot at index 32, with no five-bit mask.
        let row = &bank.roots[root];
        let descriptor = row
            .images
            .get(image)
            .ok_or_else(|| Error::Invalid("missing party image".into()))?;
        let count = if descriptor.mode == 1 { 1 } else { 3 - slot };
        let mut words = Vec::with_capacity(32 * count);
        for &id in &self.0[slot..slot + count] {
            let palette = bank.roots[usize::from(id)]
                .palettes
                .first()
                .ok_or_else(|| Error::Invalid(format!("root {id} has no party palette zero")))?;
            words.extend_from_slice(&palette.words);
        }
        Ok(PartyPalette {
            slot: slot as u8,
            words,
        })
    }
}

fn origin(slot: u8) -> [usize; 2] {
    [320, usize::from(slot) * 80]
}

fn draw_fields(slot: u8) -> [u8; 4] {
    [5, slot * 80, 120 + slot, 2]
}

pub(crate) fn validate_frame(
    resource: &Resource,
    source: &[u8],
    root: &sprite_bank::Root,
    context: &SpriteFrameContext,
    slot: u8,
) -> Result<()> {
    let root_address = resource
        .load_argument
        .and_then(|base| base.checked_add(root.offset as u32))
        .ok_or_else(|| Error::Invalid("missing actor root address".into()))?;
    let actor = &context.entity;
    if context.texture_origin != origin(slot)
        || context.palette_origin != [usize::from(slot) * 32, 495]
        || actor.len() < 0x60
        || actor[0] & 0x43 != 1
        || actor[5] != slot
        || actor[0x24] & 5 != 1
        || actor[0x25..=0x28] != draw_fields(slot)
    {
        return Err(Error::Invalid(format!(
            "party slot {} requires a visible active actor with upload enabled, page 5, V={}, selector {} and CLUT ({},495)",
            slot,
            slot * 80,
            120 + slot,
            slot * 32
        )));
    }
    if actor[0x4c..0x50] != root_address.to_le_bytes() {
        return Err(Error::Invalid(format!(
            "actor root address must be {:#010x}",
            root_address
        )));
    }
    let selected = sprite_bank::select_from(source, root, actor[0x4b], false)?;
    if usize::from(selected.image_index) != context.image
        || selected.mirror_flag != actor[0x2a]
        || !(selected.program.offset..selected.program.end).contains(&context.cell_offset)
    {
        return Err(Error::Invalid(format!(
            "actor selector {} disagrees with image {}, mirror or cell at {}",
            actor[0x4b], context.image, context.cell_offset
        )));
    }
    Ok(())
}

/// Source texels read by forward playback of each selection on an unscaled
/// actor. A transformation sheet uses the first slot as its local origin.
pub(crate) fn sampled_texels(
    slot: u8,
    decoded: &[u8],
    root: &sprite_bank::Root,
    image: usize,
) -> Result<Vec<bool>> {
    let descriptor = &root.images[image];
    let width = usize::from(descriptor.width_words) * 2;
    let height = usize::from(descriptor.height);
    let mut samples = vec![false; width * height];
    let [left, top] = origin(slot);
    let mut actor = [0; 0x60];
    actor[0x25..=0x28].copy_from_slice(&draw_fields(slot));
    let state = SampleState::from_commands(0xe100_0085, 0xe200_0000)?;
    let end = sprite_bank::selection_end(decoded, root)?;
    let mut visited = BTreeSet::new();
    for selector in 0..(end - root.selection_offset) / 3 {
        let selection = sprite_bank::select_from(decoded, root, selector as u8, false)?;
        if usize::from(selection.image_index) != image {
            continue;
        }
        actor[0x2a] = selection.mirror_flag;
        let draw = DrawContext::from_entity(&actor, 0)?;
        let program = selection.program;
        let program = animation::decode(decoded, program.offset, program.end)?;
        for frame in program.trace(0, PlaybackMode::ForwardStop)?.frames {
            if !visited.insert((frame.cell_offset, selection.mirror_flag)) {
                continue;
            }
            let cell = root
                .cells
                .iter()
                .find(|cell| cell.offset == frame.cell_offset)
                .ok_or_else(|| Error::Invalid("selected sprite cell is absent".into()))?;
            for part in composition::compose(cell, draw)? {
                part.visit(state, |_, texel, _| {
                    let [word, row] = texel.position;
                    if (left..left + width / 2).contains(&word)
                        && (top..top + height).contains(&row)
                    {
                        let x = (word - left) * 2 + usize::from(texel.shift() / 8);
                        samples[(row - top) * width + x] = true;
                    }
                    Ok(())
                })?;
            }
        }
    }
    if !samples.contains(&true) {
        return Err(Error::Invalid(
            "sprite programs do not sample this image".into(),
        ));
    }
    Ok(samples)
}
