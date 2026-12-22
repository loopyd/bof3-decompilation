use crate::{Error, Result, catalog::Resource};
use bof3_geometry as object;
use serde::{Deserialize, Serialize};

const SCHEMA: &str = "bof3.graphics/v7";

#[derive(Clone, Copy, Debug, Serialize, Deserialize, PartialEq, Eq)]
#[serde(rename_all = "kebab-case")]
pub enum Field {
    ActorProgram,
    ActorDirection,
    ActorMirror,
    ControllerSprite,
    ControllerMesh,
    SpriteLookup,
    LookupProgram,
    LookupMirror,
    AttachmentProgram,
    EffectProgram,
    EffectPaletteX,
    MaskRed,
    MaskGreen,
    MaskBlue,
    TileU,
    TileV,
    CopyX,
    CopyY,
    StripLight,
    FanLight,
    GhostLight,
    SceneClut,
    SceneU,
    SceneLight,
    PanelLight,
    ParticleCursor,
    ParticlePose,
    StripFrame,
    CopyFrame,
    ControllerClut,
    SurfaceIndex,
    BandY,
    BadgeU,
    BadgeV,
    EncounterSprite,
    EnemyProgram,
    EnemyMirror,
    PartProgram,
    PartX,
    PartY,
    RingU,
    RingV,
    HudU,
    HudV,
    HudWidth,
    HudHeight,
    HudSide,
    HudAdvance,
    HudLabel,
    IconPalette,
    CommandIcon,
    DragonIcon,
    DragonWidth,
    DragonHeight,
    PortraitU,
    PortraitV,
    PortraitPalette,
    PortraitRow,
    PanelU,
    PanelV,
    PanelWidth,
    PanelHeight,
    PanelPalette,
    PanelRow,
    PanelTile,
    MenuX,
    MenuY,
    MenuSprite,
    RowIcon,
    ScreenX,
    ScreenY,
    ScreenWidth,
    ScreenHeight,
    ScreenRow,
    EndingAdvance,
    EndingClut,
    FishingWidth,
    FishingHeight,
    FishingRow,
    FishingPage,
}

impl Field {
    fn encoding(self) -> (usize, u16, u32) {
        match self {
            Self::ActorProgram | Self::ActorDirection | Self::SceneClut => (1, 15, 0),
            Self::ActorMirror => (1, 16, 4),
            Self::EnemyProgram => (1, 127, 0),
            Self::EnemyMirror => (1, 128, 7),
            Self::PortraitPalette | Self::PanelPalette => (1, 0xf0, 4),
            Self::PanelTile => (1, 31, 0),
            Self::IconPalette => (1, 0x3f, 0),
            Self::PartX
            | Self::PartY
            | Self::ScreenX
            | Self::ScreenY
            | Self::ScreenWidth
            | Self::ScreenHeight
            | Self::ScreenRow
            | Self::EndingClut
            | Self::FishingWidth
            | Self::FishingHeight
            | Self::FishingRow
            | Self::FishingPage => (2, u16::MAX, 0),
            Self::MaskRed => (2, 31, 0),
            Self::MaskGreen => (2, 31 << 5, 5),
            Self::MaskBlue => (2, 31 << 10, 10),
            Self::SpriteLookup | Self::EncounterSprite | Self::CopyFrame | Self::ControllerClut => {
                (2, u16::MAX, 0)
            }
            _ => (1, 255, 0),
        }
    }
}

#[derive(Clone, Debug, Serialize, Deserialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Choice {
    pub offset: usize,
    pub field: Field,
    pub allowed: Vec<u16>,
}

#[derive(Clone, Copy, Debug, Serialize, Deserialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Selection {
    pub offset: usize,
    pub field: Field,
    pub value: u16,
}

impl Choice {
    fn read(&self, bytes: &[u8]) -> Result<Selection> {
        let (width, mask, shift) = self.field.encoding();
        let b = crate::readers::exploration::area::bytes(bytes, self.offset, width)?;
        let value =
            (u16::from_le_bytes([b[0], b.get(1).copied().unwrap_or_default()]) & mask) >> shift;
        if !self.allowed.contains(&value) {
            return Err(Error::Invalid(format!(
                "unqualified {:?} value {value} at byte {}",
                self.field, self.offset
            )));
        }
        Ok(Selection {
            offset: self.offset,
            field: self.field,
            value,
        })
    }
    fn write(&self, bytes: &mut [u8], edit: Selection) -> Result<()> {
        let old = self.read(bytes)?;
        let (width, mask, shift) = self.field.encoding();
        if edit.offset != old.offset
            || edit.field != old.field
            || !self.allowed.contains(&edit.value)
            || edit.value > mask >> shift
        {
            return Err(Error::Invalid(format!(
                "preserve the {:?} location and choose a listed value at byte {}",
                self.field, self.offset
            )));
        }
        let delta = ((old.value ^ edit.value) << shift).to_le_bytes();
        for i in 0..width {
            bytes[self.offset + i] ^= delta[i];
        }
        Ok(())
    }
}

#[derive(Clone, Debug, Default, Serialize, Deserialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Layout {
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub choices: Vec<Choice>,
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
    pub party_controller: Option<crate::readers::exploration::party::Controller>,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub party_lists: Vec<usize>,
}

impl Layout {
    pub(crate) fn choice(
        &mut self,
        offset: usize,
        field: Field,
        allowed: impl IntoIterator<Item = u16>,
    ) {
        let mut allowed: Vec<_> = allowed.into_iter().collect();
        allowed.sort_unstable();
        allowed.dedup();
        if allowed.len() > 1 {
            self.choices.push(Choice {
                offset,
                field,
                allowed,
            });
        }
    }

    pub fn is_empty(&self) -> bool {
        self.choices.is_empty()
            && self.placements.is_empty()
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
    pub selections: Vec<Selection>,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub placements: Vec<object::Placement>,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub meshes: Vec<object::Mesh>,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub quads: Vec<object::Quad>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub fade_table: Option<[[i8; 3]; 16]>,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub markers: Vec<crate::readers::exploration::world::Marker>,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub party_calls: Vec<crate::readers::exploration::party::FixedCall>,
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub party_actions: Vec<crate::readers::exploration::party::Action>,
}

pub fn decode(resource: &Resource, bytes: &[u8]) -> Result<Document> {
    crate::readers::exploration::embedded::validate(resource, bytes)?;
    crate::readers::display::hud::validate(resource, bytes)?;
    crate::readers::display::facility::validate(resource, bytes)?;
    crate::readers::display::casino::validate(resource, bytes)?;
    crate::readers::display::menu::validate(resource, bytes)?;
    crate::readers::display::title::validate(resource, bytes)?;
    crate::readers::display::loss::validate(resource, bytes)?;
    crate::readers::display::ending::validate(resource, bytes)?;
    crate::readers::display::fishing::validate(resource, bytes)?;
    let layout = &resource.graphics;
    Ok(Document {
        schema: SCHEMA.into(),
        selections: layout
            .choices
            .iter()
            .map(|c| c.read(bytes))
            .collect::<Result<_>>()?,
        party_actions: crate::readers::exploration::party::actions(&layout.party_lists, bytes)?,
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
            .collect::<std::result::Result<_, _>>()?,
        meshes: layout
            .meshes
            .iter()
            .map(|&p| object::Mesh::read(bytes, p))
            .collect::<std::result::Result<_, _>>()?,
        quads: object::quads(&layout.quads, bytes)?,
        markers: crate::readers::exploration::world::decode(bytes, layout.marker_table)?,
        fade_table: layout
            .fade_table
            .map(|offset| {
                let b = crate::readers::exploration::area::bytes(bytes, offset, 48)?;
                Ok::<_, Error>(std::array::from_fn(|i| {
                    std::array::from_fn(|j| b[3 * i + j] as i8)
                }))
            })
            .transpose()?,
    })
}

pub fn encode(resource: &Resource, original: &[u8], document: &Document) -> Result<Vec<u8>> {
    let mut bytes = original.to_vec();
    if resource.graphics.choices.len() != document.selections.len() {
        return Err(Error::Invalid("preserve selection count".into()));
    }
    for (choice, edit) in resource.graphics.choices.iter().zip(&document.selections) {
        choice.write(&mut bytes, *edit)?;
    }
    crate::readers::display::loss::synchronize(resource, &mut bytes)?;
    crate::readers::display::ending::synchronize(resource, &mut bytes)?;
    if resource.kind == "battle-logic" {
        for i in 0..9 {
            crate::readers::combat::effect_packet::badge(&bytes, i, 8)?;
        }
    }
    crate::readers::exploration::party::write_actions(
        &resource.graphics.party_lists,
        original,
        &document.party_actions,
        &mut bytes,
    )?;
    if let Some(c) = &resource.graphics.party_controller {
        c.write(&mut bytes, &document.party_calls)?;
    }
    object::write(
        object::Layout {
            meshes: &resource.graphics.meshes,
            placements: &resource.graphics.placements,
            quads: &resource.graphics.quads,
        },
        original,
        object::Edits {
            meshes: &document.meshes,
            placements: &document.placements,
            quads: &document.quads,
        },
        &mut bytes,
    )?;
    crate::readers::exploration::world::write(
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
