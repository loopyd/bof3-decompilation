use std::collections::BTreeMap;

use crate::{
    Error, Result,
    codecs::{bank_image, png::WordImage},
    interchange::animation::Step,
    readers::combat::{resident, sprite_bank},
};

use super::{
    AnimationContext, Document, Edits, Inputs, MAX_FRAMES, Sequence, invalid, mapping::Sample,
};

#[derive(Clone, Copy, PartialEq, Eq, PartialOrd, Ord)]
struct Location {
    image: Option<usize>,
    byte: u32,
    shift: u8,
}

impl Location {
    fn display(self, inputs: Inputs<'_>) -> String {
        match (self.image, inputs) {
            (Some(image), _) => format!(
                "{} decoded image {image}, byte {} bit {}",
                inputs.bank().0.id,
                self.byte,
                self.shift
            ),
            (None, Inputs::Resident { texture, .. }) => format!(
                "{} file byte {} bit {}",
                texture.0.id,
                texture.0.offset + u64::from(self.byte),
                self.shift
            ),
            _ => unreachable!(),
        }
    }
}

struct Vote {
    requested: u8,
    changed: bool,
    conflict: bool,
    frames: [u64; MAX_FRAMES / 64],
}

impl Vote {
    fn new(requested: u8) -> Self {
        Self {
            requested,
            changed: false,
            conflict: false,
            frames: [0; MAX_FRAMES / 64],
        }
    }

    fn record(&mut self, frame: usize, replacement: u8, original: u8) {
        self.frames[frame / 64] |= 1 << (frame % 64);
        self.changed |= replacement != original;
        self.conflict |= self.requested != replacement;
    }

    fn frames(&self) -> Vec<usize> {
        (0..MAX_FRAMES)
            .filter(|&i| self.frames[i / 64] & (1 << (i % 64)) != 0)
            .collect()
    }
}

#[derive(Default)]
struct Changes(BTreeMap<Location, Vote>);

impl Changes {
    fn record(
        &mut self,
        image: Option<usize>,
        frame: usize,
        sample: Sample,
        replacement: Option<u16>,
    ) {
        for bit in (0..sample.bits).step_by(4) {
            let at = Location {
                image,
                byte: sample.offset + u32::from((sample.shift + bit) / 8),
                shift: (sample.shift + bit) % 8,
            };
            let original = ((sample.index >> bit) & 15) as u8;
            if let Some(value) = replacement {
                let nibble = ((value >> bit) & 15) as u8;
                self.0
                    .entry(at)
                    .or_insert_with(|| Vote::new(nibble))
                    .record(frame, nibble, original);
            } else if let Some(vote) = self.0.get_mut(&at) {
                vote.record(frame, original, original);
            }
        }
    }

    fn validate(&mut self, inputs: Inputs<'_>) -> Result<()> {
        self.0.retain(|_, vote| vote.changed);
        let conflicts = self
            .0
            .iter()
            .filter(|(_, vote)| vote.conflict)
            .map(|(at, vote)| format!("{}, frames {:?}", at.display(inputs), vote.frames()))
            .collect::<Vec<_>>();
        if !conflicts.is_empty() {
            return Err(Error::Conflict(format!(
                "conflicting APNG samples at {}",
                conflicts.join(", ")
            )));
        }
        Ok(())
    }

    fn write(&self, image: Option<usize>, bytes: &mut [u8]) {
        let start = Location {
            image,
            byte: 0,
            shift: 0,
        };
        let end = Location {
            image,
            byte: u32::MAX,
            shift: 4,
        };
        for (position, vote) in self.0.range(start..=end) {
            let value = &mut bytes[position.byte as usize];
            *value = (*value & !(15 << position.shift)) | (vote.requested << position.shift);
        }
    }

    fn report(&self, inputs: Inputs<'_>) -> Vec<String> {
        let mut grouped = BTreeMap::new();
        for (position, vote) in &self.0 {
            let entry = grouped
                .entry((position.image, vote.frames))
                .or_insert((position, vote, 0usize));
            entry.2 += 1;
        }
        grouped
            .into_values()
            .map(|(position, vote, count)| {
                format!(
                    "{}, frames {:?} ({count} changed nibbles)",
                    position.display(inputs),
                    vote.frames()
                )
            })
            .collect()
    }
}

fn check_order(original: &[WordImage], edited: &[WordImage]) -> Result<()> {
    let mut slots = BTreeMap::<&[u16], Vec<usize>>::new();
    for (index, (before, after)) in original.iter().zip(edited).enumerate() {
        if (before.width, before.height) != (after.width, after.height) {
            return Err(invalid(&format!(
                "frame {index} changes the canvas dimensions"
            )));
        }
        after.validate()?;
        if before != after {
            slots.entry(&before.words).or_default().push(index);
        }
    }
    let mut moved = BTreeMap::new();
    for &index in slots.values().flatten() {
        if let Some(sources) = slots.get(edited[index].words.as_slice()) {
            moved.insert(index, sources);
        }
    }
    while !moved.is_empty() {
        let active = moved
            .keys()
            .copied()
            .collect::<std::collections::BTreeSet<_>>();
        moved.retain(|_, sources| sources.iter().any(|source| active.contains(source)));
        if active.len() == moved.len() {
            return Err(invalid(&format!(
                "APNG frame permutation at slots {active:?}"
            )));
        }
    }
    Ok(())
}
impl Sequence {
    fn changes(&self, inputs: Inputs<'_>, frames: &[WordImage]) -> Result<Changes> {
        let original = self.render();
        check_order(&original, frames)?;
        let mut changes = Changes::default();
        for (frame, slot) in self.trace.frames.iter().enumerate() {
            let cell = &self.cells[&slot.cell_offset];
            cell.changes(
                self.canvas,
                frame,
                &original[frame],
                &frames[frame],
                |sample, index| {
                    changes.record(cell.metadata.image_offset, frame, sample, Some(index))
                },
            )?;
        }
        if changes.0.is_empty() {
            return Ok(changes);
        }
        for (frame, slot) in self.trace.frames.iter().enumerate() {
            let cell = &self.cells[&slot.cell_offset];
            for (sample_index, &sample) in cell.samples.iter().enumerate() {
                if !cell.edited(self.canvas, &frames[frame], sample_index) {
                    changes.record(cell.metadata.image_offset, frame, sample, None);
                }
            }
        }
        changes.validate(inputs)?;
        Ok(changes)
    }

    fn encode(
        &self,
        inputs: Inputs<'_>,
        context: &AnimationContext,
        steps: &[Step],
        changes: &Changes,
    ) -> Result<Edits> {
        let (resource, bank) = inputs.bank();
        let mut affected = changes.report(inputs);
        for (step, (original, edited)) in self.program.steps().iter().zip(steps).enumerate() {
            if original != edited {
                let frames = self
                    .trace
                    .frames
                    .iter()
                    .enumerate()
                    .filter_map(|(i, f)| (f.step == step).then_some(i))
                    .collect::<Vec<_>>();
                let byte = context.program_offset + 2 + step * 2;
                affected.push(format!(
                    "{} decoded program byte {byte}, frames {frames:?}",
                    resource.id
                ));
            }
        }
        match (&self.document, inputs) {
            (Document::Sprite(document), Inputs::Sprite { .. }) => {
                let mut edited = document.clone();
                let mut images = BTreeMap::new();
                for position in changes.0.keys() {
                    let Some(offset) = position.image else {
                        return Err(invalid("missing sprite image"));
                    };
                    if images.contains_key(&offset) {
                        continue;
                    }
                    let (root, image, record) = document
                        .roots
                        .iter()
                        .enumerate()
                        .find_map(|(root, r)| {
                            r.images
                                .iter()
                                .enumerate()
                                .find(|(_, record)| record.offset == offset)
                                .map(|(image, record)| (root, image, record))
                        })
                        .ok_or_else(|| invalid("missing sprite image extent"))?;
                    let mut bytes = bank_image::decode(bank, offset, record.end)?.bytes;
                    changes.write(Some(offset), &mut bytes);
                    images.insert(offset, (root, image, bytes));
                }
                for program in edited.roots.iter_mut().flat_map(|root| &mut root.programs) {
                    if program.offset == context.program_offset {
                        program.steps.clone_from_slice(steps);
                    }
                }
                let views = images
                    .values()
                    .map(|(root, image, bytes)| sprite_bank::ImageEdit {
                        root: *root,
                        image: *image,
                        bytes,
                    })
                    .collect::<Vec<_>>();
                let bank = sprite_bank::encode_images(bank, &edited, &views)?;
                Ok(Edits {
                    bank,
                    texture: None,
                    affected,
                })
            }
            (Document::Resident(document), Inputs::Resident { texture, .. }) => {
                let mut edited = document.clone();
                for program in edited
                    .groups
                    .iter_mut()
                    .flat_map(|group| &mut group.programs)
                {
                    if let resident::Program::Decoded(sequence) = program
                        && sequence.offset == context.program_offset
                    {
                        sequence.steps.clone_from_slice(steps);
                    }
                }
                let mut bytes = texture.1.to_vec();
                changes.write(None, &mut bytes);
                let bank = resident::encode(bank, &edited)?;
                Ok(Edits {
                    bank,
                    texture: Some(bytes),
                    affected,
                })
            }
            _ => Err(invalid("mismatched animation source")),
        }
    }

    pub(super) fn apply(
        &self,
        inputs: Inputs<'_>,
        context: &AnimationContext,
        frames: &[WordImage],
        ticks: &[u16],
        plays: u32,
    ) -> Result<Edits> {
        if frames.len() != self.trace.frames.len() {
            return Err(invalid("APNG frame count changed"));
        }
        if plays != self.plays() {
            return Err(invalid("APNG loop count changed"));
        }
        let timing = self.program.retime(&self.trace, ticks, &inputs.bank().0.id);
        let (steps, changes) = match (timing, self.changes(inputs, frames)) {
            (Err(Error::Conflict(delays)), Err(Error::Conflict(samples))) => {
                return Err(Error::Conflict(format!("{delays}, {samples}")));
            }
            (steps, changes) => (steps?, changes?),
        };
        let edits = self.encode(inputs, context, &steps, &changes)?;
        let reopened = match inputs {
            Inputs::Sprite { resource, .. } => Inputs::Sprite {
                resource,
                bank: &edits.bank,
            },
            Inputs::Resident {
                resource,
                texture,
                palette,
                ..
            } => Inputs::Resident {
                resource,
                bank: &edits.bank,
                palette,
                texture: (
                    texture.0,
                    edits
                        .texture
                        .as_deref()
                        .ok_or_else(|| invalid("missing reconstructed texture"))?,
                ),
            },
        };
        let actual = Sequence::bind(reopened, context)?;
        let mut expected = self.trace.clone();
        for (slot, &duration) in expected.frames.iter_mut().zip(ticks) {
            slot.ticks = duration;
        }
        if actual.trace != expected
            || actual.canvas.origin != self.canvas.origin
            || actual.program.steps() != steps
        {
            return Err(invalid(
                "reconstructed program changes the source trace or origin",
            ));
        }
        for (index, (actual, wanted)) in actual.render().iter().zip(frames).enumerate() {
            if actual != wanted {
                return Err(invalid(&format!(
                    "frame {index} cannot be reproduced without changing hidden parts"
                )));
            }
        }
        Ok(edits)
    }
}
