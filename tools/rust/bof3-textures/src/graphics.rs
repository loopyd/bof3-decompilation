use crate::{Error, Result, catalog::Resource, object};
use serde::{Deserialize, Serialize};

const SCHEMA: &str = "bof3.graphics/v2";

#[derive(Clone, Debug, Default, Serialize, Deserialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Layout {
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub placements: Vec<usize>,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub meshes: Vec<usize>,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub quads: Vec<usize>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub fade_table: Option<usize>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub marker_table: Option<usize>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub party_controller: Option<crate::party::Controller>,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub party_lists: Vec<usize>,
}

impl Layout {
    pub fn is_empty(&self) -> bool {
        self.placements.is_empty()
            && self.meshes.is_empty()
            && self.quads.is_empty()
            && self.fade_table.is_none()
            && self.marker_table.is_none()
            && self.party_controller.is_none()
            && self.party_lists.is_empty()
    }
}

#[derive(Debug, PartialEq, Eq, Serialize, Deserialize)]
#[serde(deny_unknown_fields)]
pub struct Document {
    pub schema: String,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub placements: Vec<object::Placement>,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub meshes: Vec<object::Mesh>,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub quads: Vec<object::Quad>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub fade_table: Option<[[i8; 3]; 16]>,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub markers: Vec<crate::world::Marker>,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub party_calls: Vec<crate::party::FixedCall>,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub party_actions: Vec<crate::party::Action>,
}

pub fn decode(resource: &Resource, bytes: &[u8]) -> Result<Document> {
    let layout = &resource.graphics;
    Ok(Document {
        schema: SCHEMA.into(),
        party_actions: crate::party::actions(&layout.party_lists, bytes)?,
        party_calls: layout
            .party_controller
            .as_ref()
            .map(|c| c.calls(bytes))
            .transpose()?
            .unwrap_or_default(),
        placements: layout
            .placements
            .iter()
            .map(|&p| object::Placement::read(bytes, p))
            .collect::<Result<_>>()?,
        meshes: layout
            .meshes
            .iter()
            .map(|&p| object::Mesh::read(bytes, p))
            .collect::<Result<_>>()?,
        quads: object::quads(resource, bytes)?,
        markers: crate::world::decode(bytes, layout.marker_table)?,
        fade_table: layout
            .fade_table
            .map(|offset| {
                let b = crate::area::bytes(bytes, offset, 48)?;
                Ok::<_, Error>(std::array::from_fn(|i| {
                    std::array::from_fn(|j| b[3 * i + j] as i8)
                }))
            })
            .transpose()?,
    })
}

pub fn encode(resource: &Resource, original: &[u8], document: &Document) -> Result<Vec<u8>> {
    let mut bytes = original.to_vec();
    crate::party::write_actions(
        &resource.graphics.party_lists,
        original,
        &document.party_actions,
        &mut bytes,
    )?;
    if let Some(c) = &resource.graphics.party_controller {
        c.write(&mut bytes, &document.party_calls)?;
    }
    object::write(resource, original, document, &mut bytes)?;
    crate::world::write(
        &mut bytes,
        resource.graphics.marker_table,
        &document.markers,
    )?;
    if let (Some(offset), Some(fades)) = (resource.graphics.fade_table, &document.fade_table) {
        for (dst, &src) in bytes
            .get_mut(offset..)
            .and_then(|b| b.get_mut(..48))
            .ok_or_else(|| Error::Invalid("fade table exceeds its source".into()))?
            .iter_mut()
            .zip(fades.as_flattened())
        {
            *dst = src as u8;
        }
    }
    if decode(resource, &bytes)? != *document {
        return Err(Error::Invalid(format!(
            "{}: graphics schema, locations or overlapping values disagree",
            resource.id
        )));
    }
    Ok(bytes)
}
