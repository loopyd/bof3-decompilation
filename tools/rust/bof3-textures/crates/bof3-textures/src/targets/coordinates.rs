use std::ops::Range;

use serde::{Deserialize, Serialize};

use crate::{
    Error, Result,
    catalog::{CoordinateSpace, Record, Resource},
};

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Extent {
    pub space: CoordinateSpace,
    pub offset: u64,
    pub length: u64,
}

impl Extent {
    pub(crate) fn file(offset: u64, length: u64) -> Self {
        Self {
            space: CoordinateSpace::File,
            offset,
            length,
        }
    }

    pub fn checked(&self, size: usize) -> Result<Range<usize>> {
        let valid = self
            .offset
            .checked_add(self.length)
            .filter(|&end| self.length != 0 && end <= size as u64)
            .and_then(|end| Some(usize::try_from(self.offset).ok()?..usize::try_from(end).ok()?));
        valid.ok_or_else(|| Error::Invalid(format!(
            "{} offset {} and length {} exceed the {size}-byte source or describe an empty range",
            self.space.label(), self.offset, self.length
        )))
    }
}

pub(super) fn check_changes<'a>(
    id: &str,
    file_offset: Option<u64>,
    edits: impl Iterator<Item = &'a Extent>,
    original: &[u8],
    edited: &[u8],
) -> Result<()> {
    if original.len() != edited.len() {
        return Err(Error::Verification(format!("{id} changed allocation")));
    }
    let mut allowed = vec![false; original.len()];
    for extent in edits {
        let offset = match (extent.space, file_offset) {
            (CoordinateSpace::File, Some(base)) => extent.offset.checked_sub(base),
            (CoordinateSpace::EntryPayload, Some(_)) | (CoordinateSpace::DecodedBank, None) => {
                Some(extent.offset)
            }
            _ => None,
        }
        .ok_or_else(|| Error::Verification(format!("{id} has inconsistent edit coordinates")))?;
        let local = Extent { offset, ..*extent };
        allowed[local.checked(original.len())?].fill(true);
    }
    if let Some(offset) = original
        .iter()
        .zip(edited)
        .zip(&allowed)
        .position(|((old, new), permitted)| old != new && !permitted)
    {
        let space = if file_offset.is_some() {
            "payload"
        } else {
            "decoded bank"
        };
        return Err(Error::Verification(format!(
            "{id} changed protected {space} byte {offset}"
        )));
    }
    Ok(())
}

impl Resource {
    pub fn extent(&self) -> Extent {
        Extent::file(self.offset, self.size)
    }

    pub fn payload<'a>(&self, file: &'a [u8]) -> Result<&'a [u8]> {
        Ok(&file[self.extent().checked(file.len())?])
    }
}

impl Record {
    pub(super) fn image_body(&self, bank_size: usize) -> Result<Extent> {
        let extent = self.extent();
        let range = extent.checked(bank_size)?;
        let offset = range.start + crate::codecs::bank_image::HEADER_BYTES;
        if self.kind != "bank-image" || offset >= range.end {
            return Err(Error::Invalid(format!(
                "{} has no bank image body",
                self.id
            )));
        }
        Ok(Extent {
            space: extent.space,
            offset: offset as u64,
            length: (range.end - offset) as u64,
        })
    }

    pub fn extent(&self) -> Extent {
        Extent {
            space: self.coordinate_space,
            offset: self.offset as u64,
            length: self.size as u64,
        }
    }

    pub fn file_extent(&self, parent: &Resource) -> Result<Option<Extent>> {
        if self.parent != parent.id || self.source != parent.source || self.entry != parent.entry {
            return Err(Error::Invalid(format!(
                "{} has a different physical parent",
                self.id
            )));
        }
        let extent = self.extent();
        let physical = match extent.space {
            CoordinateSpace::DecodedBank => return Ok(None),
            CoordinateSpace::EntryPayload => parent.offset.checked_add(extent.offset),
            CoordinateSpace::File => Some(extent.offset),
        };
        let offset = physical
            .filter(|&n| n >= parent.offset)
            .ok_or_else(|| Error::Invalid(format!("{} has an invalid physical offset", self.id)))?;
        parent.offset.checked_add(parent.size).ok_or_else(|| {
            Error::Invalid(format!("{} has an overflowing parent extent", self.id))
        })?;
        let size = usize::try_from(parent.size)
            .map_err(|_| Error::Invalid("oversized resource".into()))?;
        Extent::file(offset - parent.offset, extent.length).checked(size)?;
        Ok(Some(Extent::file(offset, extent.length)))
    }
}
