use super::{
    Request, Resolved, View, companion,
    pixels::Pixels,
    program::Program,
    selection::{Inputs, Item},
    still::Storage,
};
use crate::{Error, Result, catalog::Resource, interchange::edits::ByteEdits};

pub(crate) struct Replacement<'a> {
    pub resource: &'a Resource,
    original: &'a [u8],
    pub payload: Vec<u8>,
}

impl Replacement<'_> {
    fn check_bounds(&self, target: &Resolved) -> Result<()> {
        use crate::codecs::bank;
        let id = &self.resource.id;
        let edits = target
            .editable
            .iter()
            .filter(|allowed| allowed.resource == *id)
            .map(|allowed| &allowed.extent);
        if self.resource.bank.is_none() {
            return super::coordinates::check_changes(
                id,
                Some(self.resource.offset),
                edits,
                self.original,
                &self.payload,
            );
        }
        let before = bank::decode(self.original)?;
        let after = bank::decode(&self.payload)?;
        let end = before.info.consumed_bytes;
        if before.info != after.info
            || self.original[..bank::HEADER] != self.payload[..bank::HEADER]
            || self.original[end..] != self.payload[end..]
        {
            return Err(Error::Verification(format!(
                "{id} changed outer-bank framing or padding"
            )));
        }
        super::coordinates::check_changes(id, None, edits, &before.bytes, &after.bytes)
    }
}

pub(crate) struct Changes<'a> {
    pub replacements: Vec<Replacement<'a>>,
    pub affected: Vec<String>,
}

impl<'a> Changes<'a> {
    pub fn new(affected: Vec<String>) -> Self {
        Self {
            replacements: Vec::new(),
            affected,
        }
    }

    pub fn add(&mut self, item: Item<'a>, payload: Vec<u8>) -> Result<()> {
        if item.bytes == payload {
            return Ok(());
        }
        if payload.len() != item.bytes.len() {
            return Err(Error::Invalid(format!(
                "{} edit exceeds its source allocation",
                item.resource.id
            )));
        }
        if let Some(other) = self
            .replacements
            .iter_mut()
            .find(|edit| edit.resource.id == item.resource.id)
        {
            let mut edits = ByteEdits::new(item.bytes);
            edits.add("first use", std::mem::take(&mut other.payload))?;
            edits.add(&item.resource.id, payload)?;
            other.payload = edits.finish()?;
        } else {
            self.replacements.push(Replacement {
                resource: item.resource,
                original: item.bytes,
                payload,
            });
        }
        Ok(())
    }
}

enum Image<'a> {
    Still(Storage<'a>, Pixels),
    Animation(Box<Program<'a>>),
}

pub(super) struct Plan<'a> {
    pub resolved: Resolved,
    image: Image<'a>,
}

impl<'a> Plan<'a> {
    pub fn bind(inputs: &'a Inputs<'_>, request: &Request) -> Result<Self> {
        let selected = inputs.select(&request.selector)?;
        let (image, mut resolved) = match &request.view {
            View::Png(still) => {
                let (storage, mut resolved) = Storage::bind(inputs, &selected, still)?;
                let pixels = storage.pixels(storage.item().bytes)?;
                (resolved.width, resolved.height) = pixels.dimensions();
                (Image::Still(storage, pixels), resolved)
            }
            View::Apng(context) => {
                let (program, resolved) = Program::bind(inputs, &selected, context)?;
                (Image::Animation(Box::new(program)), resolved)
            }
        };
        resolved
            .editable
            .sort_by(|a, b| (&a.resource, a.extent.offset).cmp(&(&b.resource, b.extent.offset)));
        resolved.editable.dedup();
        Ok(Self { resolved, image })
    }

    pub fn metadata(&self) -> Result<Vec<u8>> {
        let animation = match &self.image {
            Image::Still(..) => None,
            Image::Animation(program) => Some(&program.metadata),
        };
        companion::metadata(&self.resolved, animation)
    }

    pub fn encode(&self) -> Result<Vec<u8>> {
        match (&self.image, &self.resolved.request.view) {
            (Image::Still(_, pixels), View::Png(_)) => pixels.encode(),
            (Image::Animation(program), View::Apng(_)) => program.encode(),
            _ => Err(Error::Invalid(
                "target view and image format disagree".into(),
            )),
        }
    }

    pub fn changes(&self, image: &[u8]) -> Result<Changes<'a>> {
        let mut changes = match (&self.image, &self.resolved.request.view) {
            (Image::Still(storage, pixels), View::Png(_)) => {
                let mut changes = Changes::new(Vec::new());
                changes.add(storage.item(), storage.replace(pixels, image)?)?;
                changes
            }
            (Image::Animation(program), View::Apng(context)) => program.replace(context, image)?,
            _ => {
                return Err(Error::Invalid(
                    "target view and image format disagree".into(),
                ));
            }
        };
        if !changes.replacements.is_empty() {
            changes.affected.extend(self.resolved.uses.iter().cloned());
            for edit in &changes.replacements {
                edit.check_bounds(&self.resolved)?;
                changes.affected.extend(edit.resource.uses.iter().cloned());
            }
            changes.affected.sort();
            changes.affected.dedup();
        }
        Ok(changes)
    }
}
