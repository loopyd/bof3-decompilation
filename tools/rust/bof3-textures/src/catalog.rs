use std::{
    collections::{BTreeMap, BTreeSet},
    path::{Path, PathBuf},
};

use emi_ex_v2::image::ArchiveImage;
use serde::{Deserialize, Serialize};

use crate::{
    Error, Result, area, bank,
    digest::sha256_hex,
    formats::Upload,
    palette::PaletteUpload,
    record::{self, CoordinateSpace, Record},
    resident, save_icon,
    sources::{self, Input, SourceFile},
    sprite_bank, sprite_definition, stream_family,
};

pub const SCHEMA: &str = "bof3.textures-index/v18";
pub const MAX_INDEX_BYTES: u64 = 768 * 1024 * 1024;

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Category {
    pub id: String,
    pub description: String,
}

pub fn categories() -> Vec<Category> {
    [
        (
            "field-character",
            "Field party figures, ages, actions, and directions",
        ),
        ("npc", "Non-player figures, masters, and fairies"),
        (
            "battle-character",
            "Party battle figures and personal transformations",
        ),
        ("enemy", "Regular enemy figures"),
        ("boss", "Boss and multipart figures"),
        ("dragon", "Dragon forms and shared transformations"),
        (
            "area-terrain",
            "Area and battle-arena terrain and mesh surfaces",
        ),
        ("world-map", "World terrain, overlays, and location markers"),
        ("object-decoration", "Props and sprite or mesh decorations"),
        (
            "field-control",
            "AREA initialization, entity dispatch and field state changes",
        ),
        (
            "animated-environment",
            "Environment uploads, scrolling, and palette changes",
        ),
        (
            "textured-effect",
            "Textured battle, spell, and field effects",
        ),
        ("font", "Glyphs, digits, and symbols"),
        (
            "procedural-effect",
            "Untextured effect primitives produced by game code",
        ),
        (
            "interface",
            "Windows, icons, cursors, labels, and HUD graphics",
        ),
        ("portrait", "Portraits and their selection tables"),
        (
            "minigame",
            "Fishing, fairy-village, casino, and other minigame graphics",
        ),
        (
            "system-screen",
            "Title, warning, game-over, attract, and ending imagery",
        ),
        ("save-icon", "Memory-card icon frames and palettes"),
        (
            "area-test",
            "Map test IDs, coordinate pairs and fixed-width labels",
        ),
        (
            "unclassified-graphics",
            "Graphics whose game role is unresolved",
        ),
    ]
    .into_iter()
    .map(|(id, description)| Category {
        id: id.into(),
        description: description.into(),
    })
    .collect()
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Dependency {
    pub kind: String,
    pub target: Option<String>,
    pub status: String,
    pub reason: String,
}

impl Dependency {
    pub(crate) fn external_owner(&self, owner: &str) -> bool {
        matches!(
            (owner, self.kind.as_str(), self.target.as_deref()),
            (
                "text-owned-bank",
                "text-owner",
                Some("tools/rust/bof3-text")
            ) | (
                "audio-owned-stream" | "media-owned-stream",
                "audio-owner",
                Some("tools/rust/bof3-audio/src/xa/extraction.rs")
            ) | (
                "media-owned-stream",
                "video-owner",
                Some("tools/python/harness/media/str_media.py")
            )
        )
    }

    pub(crate) fn resolve(existing: &mut Vec<Self>, proven: Vec<Self>, owner: &str) -> Result<()> {
        for d in existing.iter().filter(|d| d.status != "verified") {
            if !proven.iter().any(|v| {
                v.status == "verified"
                    && v.target.is_some()
                    && d.kind == v.kind
                    && (d.target.is_none() || d.target == v.target)
            }) {
                return Err(Error::Invalid(format!(
                    "{owner} lacks a verified {} branch for {:?}",
                    d.kind, d.target
                )));
            }
        }
        existing.retain(|d| d.status == "verified");
        existing.extend(proven);
        existing
            .sort_by(|a, b| (&a.kind, &a.target, &a.reason).cmp(&(&b.kind, &b.target, &b.reason)));
        existing.dedup();
        Ok(())
    }

    pub(crate) fn verified(kind: &str, id: &str, reason: &str) -> Self {
        Self {
            kind: kind.into(),
            target: Some(id.into()),
            status: "verified".into(),
            reason: reason.into(),
        }
    }
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Resource {
    pub id: String,
    pub source: String,
    pub entry: Option<usize>,
    pub offset: u64,
    pub size: u64,
    pub sha256: String,
    pub emi_type: Option<u16>,
    pub load_argument: Option<u32>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub transfer: Option<crate::loader::Transfer>,
    #[serde(skip_serializing_if = "Vec::is_empty", default)]
    pub callbacks: Vec<crate::residency::Callback>,
    pub kind: String,
    pub categories: Vec<String>,
    pub storage: String,
    pub decode: String,
    pub pack: String,
    pub evidence_status: String,
    pub evidence: Vec<String>,
    pub dependencies: Vec<Dependency>,
    pub uses: Vec<String>,
    pub upload: Option<Upload>,
    pub palette_upload: Option<PaletteUpload>,
    pub bank: Option<bank::Info>,
    pub sprite_bank: Option<sprite_bank::Info>,
    pub stream_request: Option<stream_family::Request>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub stream: Option<crate::streams::Inventory>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub battle_request: Option<crate::battle::Request>,
    pub resident_animation: Option<resident::Info>,
    pub area_surface: Option<area::Info>,
    pub sprite_definitions: Option<sprite_definition::Info>,
    #[serde(default, skip_serializing_if = "crate::graphics::Layout::is_empty")]
    pub graphics: crate::graphics::Layout,
    pub save_icon: Option<save_icon::Info>,
    pub findings: Vec<String>,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(crate) enum Treatment {
    Editable,
    Fixed,
    Delegated,
    Stream,
}

impl Resource {
    pub(crate) fn treatment(&self) -> Option<Treatment> {
        let role = (self.kind.as_str(), self.decode.as_str(), self.pack.as_str());
        if self.evidence_status == "owner-qualified" {
            return match role {
                ("audio-owned-container", "delegated-to-audio", "preservation-only")
                | ("text-owned-bank", "delegated-to-text", "preservation-only") => {
                    Some(Treatment::Delegated)
                }
                ("disc-boot-record", "disc-metadata", "fixed-boot-record-verified") => {
                    Some(Treatment::Fixed)
                }
                (
                    "audio-owned-stream",
                    "xa-sectors-verified",
                    "owner-stream-preservation-verified",
                )
                | (
                    "media-owned-stream",
                    "mdec-and-xa-sectors-verified",
                    "owner-stream-preservation-verified",
                ) if self.stream.is_some() => Some(Treatment::Stream),
                _ => None,
            };
        }
        if self.upload.is_some()
            || self.palette_upload.is_some()
            || self.save_icon.is_some()
            || self.resident_animation.is_some()
            || self.area_surface.is_some()
            || !self.graphics.is_empty()
            || self.sprite_definitions.is_some()
            || self.sprite_bank.is_some()
            || self.bank.is_some()
        {
            return Some(Treatment::Editable);
        }
        match role {
            (
                "area-attributes",
                "gameplay-cell-attributes-verified",
                "fixed-gameplay-data-verified",
            )
            | ("effect-overlay", "effect-handler-verified", "linked-effect-inputs-verified")
            | (
                "encounter-table",
                "formation-and-sprite-keys-verified",
                "fixed-empty-encounter-verified" | "linked-appearance-verified",
            )
            | ("battle-bank-prefix", "zero-fill-verified", "fixed-bank-clear-verified")
            | (
                "village-logic",
                "village-facility-requests-verified",
                "fixed-facility-dispatch-verified",
            )
            | (
                "scenario-logic" | "field-effect-overlay",
                "scenario-dispatch-verified",
                "fixed-dispatch-verified",
            )
            | ("area-initializer", "actor-requests-verified", "fixed-operations-verified")
            | ("area-test-table", "area-table-verified", "fixed-map-test-metadata-verified")
            | ("minigame-logic", "facility-menu-verified", "fixed-label-dispatch-verified")
            | ("overlay-id", "id-word-verified", "fixed-map-test-metadata-verified")
            | ("screen-logic", "attract-controller-verified", "attract-routing-fixed-verified")
            | (
                "executable",
                "mdec-display-controller-verified",
                "fixed-video-code-and-tables-verified",
            ) => Some(Treatment::Fixed),
            _ => None,
        }
    }
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Index {
    pub schema: String,
    pub release: String,
    pub input: PathBuf,
    pub is_tree: bool,
    pub interpretation_sha256: String,
    pub inventory_sha256: String,
    graph_sha256: String,
    pub files: Vec<SourceFile>,
    pub categories: Vec<Category>,
    pub resources: Vec<Resource>,
    pub records: Vec<Record>,
}

pub fn interpretation_hash() -> String {
    sha256_hex(
        [
            SCHEMA,
            sources::QUALIFICATION,
            include_str!("catalog.rs"),
            include_str!("loader.rs"),
            include_str!("residency.rs"),
            include_str!("vram.rs"),
            include_str!("record.rs"),
            include_str!("formats.rs"),
            include_str!("graphics.rs"),
            include_str!("party.rs"),
            include_str!("actors.rs"),
            include_str!("masters.rs"),
            include_str!("package.rs"),
            include_str!("png.rs"),
            include_str!("preview.rs"),
            include_str!("composition.rs"),
            include_str!("sources.rs"),
            include_str!("palette.rs"),
            include_str!("packed.rs"),
            include_str!("lzss.rs"),
            include_str!("bank.rs"),
            include_str!("bank_image.rs"),
            include_str!("animation.rs"),
            include_str!("resident.rs"),
            include_str!("area.rs"),
            include_str!("decoration.rs"),
            include_str!("artwork.rs"),
            include_str!("cell.rs"),
            include_str!("sprite_bank.rs"),
            include_str!("sprite_definition.rs"),
            include_str!("stream_family.rs"),
            include_str!("aliases.rs"),
            include_str!("interface.rs"),
            include_str!("atlas.rs"),
            include_str!("minigame.rs"),
            include_str!("screen.rs"),
            include_str!("loss.rs"),
            include_str!("ending.rs"),
            include_str!("title.rs"),
            include_str!("hud.rs"),
            include_str!("command_icon.rs"),
            include_str!("portrait.rs"),
            include_str!("casino.rs"),
            include_str!("menu.rs"),
            include_str!("row_icon.rs"),
            include_str!("panel.rs"),
            include_str!("embedded.rs"),
            include_str!("fishing.rs"),
            include_str!("facility.rs"),
            include_str!("font.rs"),
            include_str!("particle.rs"),
            include_str!("controller_texture.rs"),
            include_str!("controller_surface.rs"),
            include_str!("controller_copy.rs"),
            include_str!("digest.rs"),
            include_str!("field.rs"),
            include_str!("scene.rs"),
            include_str!("object.rs"),
            include_str!("controller.rs"),
            include_str!("dispatch.rs"),
            include_str!("lookup.rs"),
            include_str!("encounter.rs"),
            include_str!("battle.rs"),
            include_str!("battle_load.rs"),
            include_str!("battle_resident.rs"),
            include_str!("boss.rs"),
            include_str!("boss_part.rs"),
            include_str!("enemy_pose.rs"),
            include_str!("effects.rs"),
            include_str!("effect_dispatch.rs"),
            include_str!("effect_packet.rs"),
            include_str!("generated.rs"),
            include_str!("scene_effect.rs"),
            include_str!("scene_packet.rs"),
            include_str!("scenario.rs"),
            include_str!("effect_links.rs"),
            include_str!("sampling.rs"),
            include_str!("effect_resident.rs"),
            include_str!("coverage.rs"),
            include_str!("runtime.rs"),
            include_str!("environment.rs"),
            include_str!("world.rs"),
            include_str!("media.rs"),
            include_str!("streams.rs"),
            include_str!("save_icon.rs"),
            include_str!("ranges/mod.rs"),
            include_str!("ranges/api.rs"),
            include_str!("ranges/compressed.rs"),
            include_str!("ranges/copies.rs"),
            include_str!("ranges/resident.rs"),
            include_str!("ranges/sprite.rs"),
            include_str!("verification.rs"),
        ]
        .join("\n")
        .as_bytes(),
    )
}

fn annotate_sprite(resource: &mut Resource, document: &sprite_bank::Document, storage: &str) {
    resource.kind = "sprite-bank".into();
    resource.categories = vec!["unclassified-graphics".into()];
    resource.storage = storage.into();
    resource.decode = "images-palettes-programs-and-cells-verified".into();
    resource.pack = "fixed-record-edits-verified".into();
    resource.sprite_bank = Some(document.info());
    resource.battle_request = crate::battle::request(resource, document);
    if document.roots.len() == 3 {
        resource
            .evidence
            .push("BIN/ETC/GAME.EMI#0@0x801C1254:three-root-selection".into());
    }
    resource.evidence.extend([
        "SLUS_004.22@0x8014DC08:bank-selection-consumer".into(),
        "SLUS_004.22@0x8014E6D0:image-records".into(),
        "SLUS_004.22@0x80166C48:32-word-palette-copy".into(),
        "SLUS_004.22@0x8014C6F8:five-byte-cell-parts".into(),
    ]);
    for (kind, reason) in [
        (
            "selection",
            "valid selection indices and skipped-upload states remain unresolved",
        ),
        (
            "palette",
            "32-word records do not establish complete draw CLUTs or neighboring colors",
        ),
        (
            "texture-page",
            "runtime page, resident uploads and consumer state remain unresolved",
        ),
        (
            "game-role",
            "filename families do not establish game categories",
        ),
    ] {
        resource.dependencies.push(Dependency {
            kind: kind.into(),
            target: None,
            status: "unresolved".into(),
            reason: reason.into(),
        });
    }
}

pub fn build(input: &Input) -> Result<Index> {
    build_from(input, |file| {
        sources::verify_source(&input.source_path(file), file)
    })
}

pub fn build_from(
    input: &Input,
    mut read: impl FnMut(&SourceFile) -> Result<Vec<u8>>,
) -> Result<Index> {
    let mut resources = Vec::new();
    let mut records = Vec::new();
    let mut definition_groups = BTreeMap::new();
    let mut resident_groups = BTreeMap::new();
    let mut party_dispatch = None;
    let mut form_table = None;
    let mut bosses = crate::boss::Overlays::default();
    let mut shared = crate::controller::Shared::default();
    let mut scenes = crate::scenario::Sources::default();
    let mut executable = None;
    let qualification = sources::qualification()?;
    if input.is_tree && input.files != qualification.files {
        return Err(Error::Invalid(
            "US tree must follow the qualified disc inventory".into(),
        ));
    }
    for file in &input.files {
        let bytes = read(file)?;
        if !qualification.files.contains(file)
            || bytes.len() as u64 != file.size
            || sha256_hex(&bytes) != file.sha256
        {
            return Err(Error::Invalid(format!(
                "{} is not an unchanged qualified original US source",
                file.path
            )));
        }
        if let Some(count) = file.emi_entries {
            let first_resource = resources.len();
            let first_record = records.len();
            let image = ArchiveImage::from_bytes(bytes)?;
            if image.version() != 1 || image.entries().len() != count {
                return Err(Error::Invalid(format!(
                    "{} disagrees with the original EMI inventory",
                    file.path
                )));
            }
            for (slot, entry) in image.entries().iter().enumerate() {
                let payload = image.entry(slot)?;
                let mut resource = Resource {
                    id: format!("{}:{}#entry-{slot:03}", sources::RELEASE, file.path),
                    source: file.path.clone(),
                    entry: Some(slot),
                    offset: entry.offset,
                    size: u64::from(entry.size),
                    sha256: sha256_hex(payload),
                    emi_type: Some(entry.file_type),
                    load_argument: Some(entry.ram_ptr),
                    transfer: None,
                    callbacks: if entry.file_type == 0 {
                        crate::residency::callbacks(entry.ram_ptr, payload)?
                    } else {
                        Vec::new()
                    },
                    kind: "unresolved-entry".into(),
                    categories: vec![],
                    storage: "opaque".into(),
                    decode: "unresolved".into(),
                    pack: "preservation-only".into(),
                    evidence_status: "source-qualified".into(),
                    evidence: vec!["qualified-us-disc".into()],
                    dependencies: vec![],
                    uses: vec![],
                    upload: None,
                    palette_upload: None,
                    bank: None,
                    sprite_bank: None,
                    stream_request: None,
                    stream: None,
                    battle_request: None,
                    resident_animation: None,
                    area_surface: None,
                    sprite_definitions: None,
                    graphics: Default::default(),
                    save_icon: None,
                    findings: Vec::new(),
                };
                if let Some(storage) = match entry.file_type {
                    6 => Some("vab-header"),
                    7 => Some("vab-body"),
                    8 => Some("audio-auxiliary-container"),
                    10 => Some("sep-sequence-container"),
                    _ => None,
                } {
                    resource.kind = "audio-owned-container".into();
                    resource.storage = storage.into();
                    resource.decode = "delegated-to-audio".into();
                    resource.evidence_status = "owner-qualified".into();
                    resource.evidence.push(
                        "tools/rust/bof3-audio/src/catalog/mod.rs:original-us-container-ownership"
                            .into(),
                    );
                    if entry.file_type == 8 {
                        resource
                            .evidence
                            .push("SLUS_004.22@0x801629F0:audio-auxiliary-destination".into());
                    }
                    resource.findings.clear();
                }
                if entry.file_type == 0 && entry.ram_ptr == 0x800e_3800 {
                    match sprite_definition::decode(payload) {
                        Ok(document) => {
                            if sprite_definition::encode(payload, &document)? != payload {
                                return Err(Error::Invalid(format!(
                                    "{} sprite-definition inverse differs",
                                    resource.id
                                )));
                            }
                            resource.kind = "sprite-definition-table".into();
                            resource.categories = vec!["unclassified-graphics".into()];
                            resource.storage = "us-counted-sprite-definitions".into();
                            resource.decode = "counted-draw-state-records-verified".into();
                            resource.pack = "fixed-draw-state-bytes-verified".into();
                            resource.evidence_status = "consumer-qualified".into();
                            resource.evidence.extend([
                                "SLUS_004.22@0x8014EBB8:resident-and-definition-base-initialization".into(),
                                "SLUS_004.22@0x8014DD3C:first-ID-draw-state-lookup".into(),
                                "SLUS_004.22@0x8014D878:conditional-resident-group-and-program".into(),
                            ]);
                            for (kind, reason) in [
                                (
                                    "texture-source",
                                    "page and V-base fields do not identify completed uploads or active texel sources",
                                ),
                                (
                                    "palette",
                                    "the CLUT selector byte does not bind physical palette words or their lifecycle",
                                ),
                                (
                                    "entity-selection",
                                    "ID membership does not prove a caller, direction, category or active entity",
                                ),
                                (
                                    "resident-base",
                                    "the group byte is conditional on active entity flags and the current resident base",
                                ),
                            ] {
                                resource.dependencies.push(Dependency {
                                    kind: kind.into(),
                                    target: None,
                                    status: "unresolved".into(),
                                    reason: reason.into(),
                                });
                            }
                            resource.findings = vec!["only CLUT selector, page, V-base and depth bytes are editable; IDs, groups, opaque bytes and allocation remain immutable".into()];
                            resource.sprite_definitions = Some(document.qualified_info(payload)?);
                            records
                                .extend(record::definition_records(&resource, payload, &document)?);
                            definition_groups.insert(
                                resource.id.clone(),
                                document
                                    .definitions
                                    .iter()
                                    .map(|row| (row.offset, row.group))
                                    .collect::<Vec<_>>(),
                            );
                        }
                        Err(error) => resource.findings.push(error.to_string()),
                    }
                }
                if entry.file_type == 0 && entry.ram_ptr == 0x8010_4000 {
                    let document = area::decode(payload)?;
                    if area::encode(payload, &document)? != payload {
                        return Err(Error::Invalid(format!(
                            "{} area inverse differs",
                            resource.id
                        )));
                    }
                    resource.kind = "area-surface-metadata".into();
                    resource.categories = vec!["area-terrain".into()];
                    resource.storage = "area-cell-packed-words".into();
                    resource.decode = "grid-and-feature-coordinate-fields-verified".into();
                    resource.pack = "selected-word-coordinate-timing-edits-verified".into();
                    resource.evidence_status = "consumer-qualified".into();
                    resource.evidence.extend([
                        "SLUS_004.22@0x80154294:conditional-cell-record-selection".into(),
                        "SLUS_004.22@0x80155560:coordinate-clut-page-fields".into(),
                        "SLUS_004.22@0x80154094:byte-grid-pointer".into(),
                    ]);
                    for (kind, reason) in [
                        (
                            "surface-texels",
                            "physical texture sources, upload context and active page residency remain unresolved",
                        ),
                        (
                            "surface-palette",
                            "CLUT field calculation does not bind original palette uploads or their lifecycle",
                        ),
                        (
                            "surface-consumers",
                            "wall allocation, feature visibility, other mesh paths and runtime uses remain conditional",
                        ),
                    ] {
                        resource.dependencies.push(Dependency {
                            kind: kind.into(),
                            target: None,
                            status: "unresolved".into(),
                            reason: reason.into(),
                        });
                    }
                    resource.findings = vec!["Edit floor, wall, feature and switch texture words, shared coordinates, compatible decorations, vertex colors, setup colors, fades, transfer sources and ticks. Preserve geometry, conditions, anchors and unclaimed bytes.".into()];
                    resource.area_surface = Some(document.info(payload)?);
                    records.extend(record::area_records(&resource, payload, &document)?);
                }
                if entry.file_type == 0
                    && let Some(info) =
                        save_icon::qualify(&file.path, slot, entry.ram_ptr, payload)?
                {
                    let images = save_icon::handoff(payload, &info)?;
                    if save_icon::encode(payload, &info, &images)? != payload {
                        return Err(Error::Invalid(format!(
                            "{} save-icon inverse mismatch",
                            resource.id
                        )));
                    }
                    resource.kind = "save-icon-source".into();
                    resource.categories = vec!["save-icon".into()];
                    resource.storage = "embedded-4bit-save-icons".into();
                    resource.decode = "three-index-planes-and-palette-verified".into();
                    resource.pack = "fixed-image-ranges-verified".into();
                    resource.evidence.extend([
                        format!("{}@0x801EF27C:save-header-producer", resource.id),
                        "BIN/ETC/SHOP.EMI#0@0x801D6A08:three-frame-mode-in-delay-slot".into(),
                        format!("{}@0x801EFE68:palette", resource.id),
                        format!("{}@0x801EFE94:frame-0", resource.id),
                        format!("{}@0x801EFF54:frame-1", resource.id),
                        format!("{}@0x801F0014:frame-2", resource.id),
                    ]);
                    resource.dependencies.push(Dependency {
                        kind: "palette".into(), target: Some(resource.id.clone()),
                        status: "verified".into(),
                        reason: "16 words at payload offset 0x1268 are copied to header +0x60; three 16x16 index planes are copied to +0x80/+0x100/+0x180".into(),
                    });
                    resource.dependencies.push(Dependency {
                        kind: "save-header-consumer".into(), target: None,
                        status: "unresolved".into(),
                        reason: "Check the supplying archive, header writer and card handoff against the US overlays.".into(),
                    });
                    resource.save_icon = Some(info);
                    if let Some(info) = resource.save_icon.as_ref() {
                        records.extend(record::save_icon_records(&resource, payload, info)?);
                    }
                }
                if entry.file_type == 0
                    && let Some(palette) =
                        PaletteUpload::from_argument(entry.ram_ptr, payload.len())
                {
                    let words = palette.decode_words(payload)?;
                    if palette.encode_words(&words, payload)? != payload {
                        return Err(Error::Invalid(format!(
                            "{} palette inverse mismatch",
                            resource.id
                        )));
                    }
                    resource.kind = "palette-bank".into();
                    resource.categories = vec!["unclassified-graphics".into()];
                    resource.storage = "psx-palette-words".into();
                    resource.decode = "palette-words-verified".into();
                    resource.pack = "palette-words-verified".into();
                    resource.evidence.extend([
                        "SLUS_004.22@0x80162BAC:entry-destination".into(),
                        "SLUS_004.22@0x801625E4:type0-sector-transfer".into(),
                        "SLUS_004.22@0x80177154:cdrom-dma-words".into(),
                        "SLUS_004.22@0x8014E284:palette-staging".into(),
                        "SLUS_004.22@0x8014E22C:palette-upload".into(),
                    ]);
                    resource.dependencies.push(Dependency {
                        kind: "consumer-selection".into(),
                        target: None,
                        status: "unresolved".into(),
                        reason: "draw CLUT selection and texture associations are unresolved"
                            .into(),
                    });
                    resource.palette_upload = Some(palette);
                }
                if resource.sha256 == crate::battle_resident::COMMON {
                    crate::battle_resident::check_tables(payload)?;
                }
                let battle_resident_consumer = if entry.file_type == 0
                    && entry.ram_ptr == 0x800f_0800
                    && resource.sha256 == crate::battle_resident::BANK
                {
                    image
                        .entries()
                        .iter()
                        .enumerate()
                        .find_map(|(slot, candidate)| {
                            (candidate.file_type == 0
                                && candidate.ram_ptr == 0x801d_0c00
                                && candidate.size == 118224
                                && image.entry(slot).is_ok_and(|bytes| {
                                    sha256_hex(bytes) == crate::battle_resident::COMMON
                                }))
                            .then(|| format!("{}:{}#entry-{slot:03}", sources::RELEASE, file.path))
                        })
                } else {
                    None
                };
                let effect_bank = crate::effects::is_bank(&resource);
                if entry.file_type == 0
                    && (entry.ram_ptr == 0x800d_3800
                        || battle_resident_consumer.is_some()
                        || effect_bank)
                {
                    match resident::decode(payload) {
                        Ok(document) => {
                            resource.kind = "resident-animation-bank".into();
                            resource.categories = vec!["unclassified-graphics".into()];
                            resource.storage = "us-resident-animation".into();
                            let info = document.info();
                            resource.decode = if info.unresolved_programs != 0 {
                                "partial-forward-programs-and-cell-records"
                            } else if info.menu_symbols != 0 {
                                "forward-programs-static-selectors-and-cells-verified"
                            } else {
                                "forward-programs-and-cell-records-verified"
                            }
                            .into();
                            resource.pack = if info.unresolved_programs != 0 {
                                "decoded-programs-and-cell-records-only"
                            } else if info.menu_symbols != 0 {
                                "playable-steps-and-menu-cells-verified"
                            } else {
                                "forward-steps-and-cell-records-verified"
                            }
                            .into();
                            resource.resident_animation = Some(info);
                            records
                                .extend(record::resident_records(&resource, payload, &document)?);
                            if entry.ram_ptr == 0x800d_3800 {
                                resident_groups.insert(
                                    resource.id.clone(),
                                    document
                                        .groups
                                        .iter()
                                        .map(|group| group.offset)
                                        .collect::<Vec<_>>(),
                                );
                            }
                            resource.evidence.extend([
                                "SLUS_004.22@0x8014D878:resident-program-selection".into(),
                                "SLUS_004.22@0x8014D910:program-initialization".into(),
                                "SLUS_004.22@0x8014D978:forward-loop-consumer".into(),
                                "SLUS_004.22@0x8014DAEC:forward-stop-consumer".into(),
                                "SLUS_004.22@0x8014C6F8:cell-part-count".into(),
                                "SLUS_004.22@0x8014C700:five-byte-cell-parts".into(),
                                "SLUS_004.22@0x8017F53C:cell-dimensions".into(),
                            ]);
                            if let Some(consumer) = battle_resident_consumer {
                                resource.evidence.push("0x801E6758,0x801E6CE4,0x800AD2A8,0x800AD6D8:install-0x800F0800".into());
                                resource.dependencies.push(Dependency { kind: "consumer-selection".into(), target: Some(consumer), status: "conditional".into(),
                                    reason: "The battle callbacks install this resident base and then write 0x800D3800. Group, animation and draw state depend on the selected callback.".into() });
                            } else if effect_bank {
                                crate::effects::bank(&mut resource);
                            } else {
                                resource.evidence.push(
                                    "SLUS_004.22@0x8014EBB8:resident-base-initialization".into(),
                                );
                            }
                            for program in document.groups.iter().flat_map(|group| &group.programs)
                            {
                                if let resident::Program::Unresolved {
                                    offset,
                                    end,
                                    reason,
                                } = program
                                {
                                    resource.dependencies.push(Dependency { kind: "animation-reference".into(), target: None, status: "unresolved".into(),
                                        reason: format!("program bytes {offset}..{end} are immutable and unresolved: {reason}") });
                                }
                            }
                            resource.evidence.push(
                                "SLUS_004.22@0x8014DA24,0x8014DB98:reverse-and-direct-read".into(),
                            );
                            let limits = document.reverse_limits(payload)?;
                            resource.dependencies.push(Dependency{
                                kind:"reverse-animation".into(),target:None,status:"conditional".into(),
                                reason:format!("No reverse caller identified. Direct reverse decrements by two, wraps from zero and treats high tokens as ordinary. {limits} sequences would read an undeclared cell. Reject these fetches.")
                            });
                            for kind in ["texture-source", "palette"] {
                                resource.dependencies.push(Dependency {
                                    kind: kind.into(),
                                    target: None,
                                    status: "unresolved".into(),
                                    reason: "Bind uploaded words and palette to the selected draw."
                                        .into(),
                                });
                            }
                        }
                        Err(error) => resource.findings.push(error.to_string()),
                    }
                }
                if entry.file_type == 1 && entry.ram_ptr == 0x8003_b800 {
                    let decoded = bank::decode(payload)?;
                    resource.kind = "compressed-bank".into();
                    resource.categories = vec!["unclassified-graphics".into()];
                    resource.storage = "us-disc-bank-lz".into();
                    resource.decode = "outer-bank-bytes-verified".into();
                    resource.bank = Some(decoded.info);
                    resource.evidence.extend([
                        "SLUS_004.22@0x80162618:type1-destination".into(),
                        "SLUS_004.22@0x80163238:bank-decoder-initialization".into(),
                        "SLUS_004.22@0x80164064:outer-bank-tokens".into(),
                        "SLUS_004.22@0x801642F4:forward-overlapping-copy".into(),
                    ]);
                    let document = sprite_bank::decode(&decoded.bytes).and_then(|document| {
                        if document.roots.len() == 3 {
                            Ok(document)
                        } else {
                            Err(Error::Codec(
                                "standalone compressed roots are not qualified".into(),
                            ))
                        }
                    });
                    match document {
                        Ok(document) => {
                            annotate_sprite(&mut resource, &document, "us-three-root-sprite-bank");
                            records.extend(record::sprite_records(
                                &resource,
                                &decoded.bytes,
                                CoordinateSpace::DecodedBank,
                                &document,
                            )?);
                        }
                        Err(error) => {
                            resource.dependencies.push(Dependency {
                                kind: "logical-layout".into(),
                                target: None,
                                status: "unresolved".into(),
                                reason: error.to_string(),
                            });
                            resource.findings.push(
                                "decoded bank bytes are read-only; internal variant is unresolved"
                                    .into(),
                            );
                        }
                    }
                }
                if file.path == "BIN/BPLCHAR/BPLU349.EMI"
                    && slot == 0
                    && entry.file_type == 0
                    && entry.ram_ptr == 0x8003_b800
                    && resource.sha256
                        == "3633597f03d7f2129ff7d7fc1ad0fe7c2e6a0affb2562e789c4a0b97b5d14b3e"
                {
                    let document = sprite_bank::decode(payload)?;
                    annotate_sprite(&mut resource, &document, "us-raw-three-root-sprite-bank");
                    records.extend(record::sprite_records(
                        &resource,
                        payload,
                        CoordinateSpace::EntryPayload,
                        &document,
                    )?);
                    resource.evidence.extend([
                        "SLUS_004.22@0x801622A8:type0-dispatch".into(),
                        "SLUS_004.22@0x801625E4:direct-sector-copy".into(),
                        "SLUS_004.22@0x80162C14:bounded-copy-destination".into(),
                    ]);
                }
                if file.path.starts_with("BIN/BPLCHAR/")
                    && slot == 3
                    && entry.file_type == 0
                    && matches!(
                        entry.ram_ptr,
                        0x8003_b80c | 0x8007_a80c | 0x8005_f80c | 0x8007_180c | 0x8005_680c
                    )
                    && payload.starts_with(&16u32.to_le_bytes())
                {
                    match sprite_bank::decode(payload) {
                        Ok(document) => {
                            annotate_sprite(
                                &mut resource,
                                &document,
                                "us-raw-standalone-sprite-root",
                            );
                            records.extend(record::sprite_records(
                                &resource,
                                payload,
                                CoordinateSpace::EntryPayload,
                                &document,
                            )?);
                            resource.dependencies.push(Dependency {
                                kind: "root-installation".into(),
                                target: None,
                                status: "unresolved".into(),
                                reason: "the original entry declares this RAM destination; the active root table, entity and complete loading path are not bound to this source".into(),
                            });
                            resource.evidence.extend([
                                "original-us-emi:type0-entry3-destination-and-root-header".into(),
                                "SLUS_004.22@0x8014DC14:entity-selected-root".into(),
                            ]);
                        }
                        Err(error) => resource.findings.push(error.to_string()),
                    }
                }
                if entry.file_type == 3 {
                    resource.kind = "texture-upload".into();
                    resource.categories = vec!["unclassified-graphics".into()];
                    resource.storage = "raw-vram-chunks".into();
                    resource
                        .evidence
                        .push("SLUS_004.22@0x80162698:packed-dispatch".into());
                    resource
                        .evidence
                        .push("SLUS_004.22@0x80163378:bounded-chunk-submission".into());
                    match Upload::from_argument(entry.ram_ptr, payload.len()) {
                        Ok(upload) => {
                            let words = upload.linear_words(payload)?;
                            if upload.encode_words(&words, payload)? != payload {
                                return Err(Error::Invalid(format!(
                                    "{} raw inverse mismatch",
                                    resource.id
                                )));
                            }
                            resource.upload = Some(upload);
                            resource.decode = "raw-words-verified".into();
                            resource.pack = "raw-words-verified".into();
                        }
                        Err(error) => resource.findings.push(error.to_string()),
                    }
                    for (kind, reason) in [
                        (
                            "palette",
                            "CLUT association and palette source are unresolved",
                        ),
                        (
                            "texture-page",
                            "draw-mode and texture-page consumers are unresolved",
                        ),
                        (
                            "resident-base",
                            "resident upload dependencies are unresolved",
                        ),
                        (
                            "upload-order",
                            "cross-entry loader ordering has not been qualified",
                        ),
                    ] {
                        resource.dependencies.push(Dependency {
                            kind: kind.into(),
                            target: None,
                            status: "unresolved".into(),
                            reason: reason.into(),
                        });
                    }
                }
                crate::media::text(&mut resource);
                records.extend(crate::media::map_tables(&mut resource, payload)?);
                records.extend(crate::effects::dispatch(&mut resource, payload)?);
                if resource.kind == "battle-logic" && form_table.is_none() {
                    form_table = Some(crate::battle_load::Forms::read(payload)?);
                }
                crate::effect_resident::inspect(&mut resource, payload)?;
                crate::effect_packet::inspect(&mut resource, payload)?;
                if resource.sha256 == crate::battle_resident::COMMON {
                    crate::effect_packet::check_dispatch(payload)?;
                }
                crate::effect_dispatch::check_boss(&resource, payload)?;
                records.extend(crate::effects::primitives(&mut resource, payload)?);
                records.extend(bosses.tables(&mut resource, payload)?);
                records.extend(crate::enemy_pose::records(&mut resource, payload)?);
                crate::party::read(&mut resource, payload, &mut party_dispatch)?;
                records.extend(crate::lookup::records(&mut resource, payload)?);
                records.extend(crate::atlas::records(&mut resource, payload)?);
                records.extend(crate::minigame::records(&mut resource, payload)?);
                records.extend(crate::screen::records(&mut resource, payload)?);
                records.extend(crate::menu::records(&mut resource, payload)?);
                records.extend(crate::row_icon::records(&mut resource, payload)?);
                records.extend(crate::panel::records(&resource, payload)?);
                if input.is_tree {
                    shared.read(&resource, payload)?;
                    scenes.read(&resource, payload);
                }
                resources.push(resource);
            }
            let added = crate::scene::annotate(
                &image,
                &mut resources[first_resource..],
                &mut records[first_record..],
            )?;
            records.extend(added);
        } else {
            let findings = vec![
                "embedded, generated, or media-owned graphics disposition is unresolved".into(),
            ];
            let mut resource = Resource {
                id: format!("{}:{}#file", sources::RELEASE, file.path),
                source: file.path.clone(),
                entry: None,
                offset: 0,
                size: file.size,
                sha256: file.sha256.clone(),
                emi_type: None,
                load_argument: None,
                transfer: None,
                callbacks: Vec::new(),
                kind: "unresolved-file".into(),
                categories: vec![],
                storage: "opaque".into(),
                decode: "unresolved".into(),
                pack: "preservation-only".into(),
                evidence_status: "source-qualified".into(),
                evidence: vec!["qualified-us-disc".into()],
                dependencies: vec![],
                uses: vec![],
                upload: None,
                palette_upload: None,
                bank: None,
                sprite_bank: None,
                stream_request: None,
                stream: None,
                battle_request: None,
                resident_animation: None,
                area_surface: None,
                sprite_definitions: None,
                graphics: Default::default(),
                save_icon: None,
                findings,
            };
            crate::streams::annotate(&mut resource, &bytes)?;
            records.extend(crate::lookup::party_actions(&mut resource, &bytes)?);
            records.extend(crate::command_icon::records(&mut resource, &bytes)?);
            records.extend(crate::embedded::pointers(&mut resource, &bytes)?);
            if input.is_tree && file.path == sources::RELEASE {
                executable = Some(bytes);
            }
            resources.push(resource);
        }
    }
    if let Some(executable) = executable {
        crate::loader::bind(&executable, &input.files, &mut resources)?;
        crate::streams::qualify(&mut resources, &executable)?;
        crate::font::validate(&executable)?;
    }
    crate::interface::annotate(&mut resources)?;
    crate::atlas::associate(&mut resources, &mut records)?;
    crate::minigame::associate(&mut resources, &mut records);
    crate::screen::associate(&mut resources, &mut records)?;
    stream_family::annotate(&mut resources, &mut records);
    crate::battle::annotate(&mut resources, &mut records);
    crate::effects::annotate(&mut resources, &mut records);
    bosses.associate(&mut resources, &mut records, input.is_tree)?;
    annotate_area_requests(&mut resources)?;
    annotate_definition_groups(
        &mut resources,
        &mut records,
        &definition_groups,
        &resident_groups,
    )?;
    crate::field::annotate(&mut resources, &mut records)?;
    if input.is_tree {
        crate::residency::associate(&mut resources, &mut records)?;
        crate::party::associate(&mut resources, &mut records, party_dispatch)?;
        crate::battle_load::associate(&mut resources, &mut records, form_table)?;
        crate::actors::associate(&mut resources, &mut records)?;
        crate::boss_part::associate(&mut records)?;
        crate::enemy_pose::associate(&mut resources, &mut records)?;
        shared.qualify(&mut resources, &mut records)?;
        crate::vram::associate(&mut resources)?;
        crate::hud::qualify(&mut resources, &mut records)?;
        crate::command_icon::qualify(&mut resources, &mut records)?;
        crate::battle_resident::associate(&mut resources, &mut records)?;
        crate::effect_dispatch::associate(&mut resources, &mut records)?;
        crate::effect_resident::associate(&mut resources, &mut records)?;
        crate::scene::qualify_surfaces(&mut resources, &mut records)?;
        crate::effect_links::associate(&mut resources, &mut records)?;
        crate::scene_effect::associate(&resources, &mut records)?;
        scenes.qualify(&mut resources, &mut records)?;
        crate::world::qualify(&mut resources)?;
        crate::font::qualify(&mut resources, &mut records)?;
        crate::portrait::qualify(&mut resources, &mut records)?;
        crate::facility::qualify(&mut resources, &mut records)?;
        crate::fishing::qualify(&mut resources, &mut records)?;
        crate::casino::qualify(&mut resources, &mut records)?;
        crate::title::qualify(&mut resources, &mut records)?;
        crate::loss::qualify(&mut resources, &mut records)?;
        crate::ending::qualify(&mut resources, &mut records)?;
        crate::font::lower_pages(&mut resources, &mut records)?;
        crate::menu::qualify(&mut resources, &mut records)?;
        crate::row_icon::qualify(&mut resources, &mut records)?;
        crate::panel::qualify(&mut resources, &mut records)?;
        crate::embedded::qualify(&mut resources, &mut records)?;
        crate::media::qualify_map_tables(&mut resources, &mut records)?;
        save_icon::associate(&mut resources, &mut records)?;
    }
    link_users(&mut resources, &mut records);
    Ok(Index {
        schema: SCHEMA.into(),
        release: sources::RELEASE.into(),
        input: input.path.clone(),
        is_tree: input.is_tree,
        interpretation_sha256: interpretation_hash(),
        inventory_sha256: sha256_hex(&serde_json::to_vec(&input.files)?),
        graph_sha256: graph_digest(&resources, &records)?,
        files: input.files.clone(),
        categories: categories(),
        resources,
        records,
    })
}

fn link_users(resources: &mut [Resource], records: &mut [Record]) {
    let mut users = BTreeMap::<String, Vec<String>>::new();
    for (id, edges) in resources
        .iter()
        .map(|r| (&r.id, &r.dependencies))
        .chain(records.iter().map(|r| (&r.id, &r.dependencies)))
    {
        for target in edges.iter().filter_map(|e| e.target.as_ref()) {
            if target != id {
                users.entry(target.clone()).or_default().push(id.clone());
            }
        }
    }
    for (id, uses) in resources
        .iter_mut()
        .map(|r| (&r.id, &mut r.uses))
        .chain(records.iter_mut().map(|r| (&r.id, &mut r.uses)))
    {
        if let Some(direct) = users.remove(id) {
            uses.extend(direct);
        }
        uses.sort_unstable();
        uses.dedup();
    }
}

fn graph_digest(resources: &[Resource], records: &[Record]) -> Result<String> {
    fn digest<T: Serialize>(items: &[T], data: &mut Vec<u8>) -> Result<()> {
        data.extend_from_slice(&(items.len() as u64).to_le_bytes());
        let mut buffer = Vec::new();
        for chunk in items.chunks(512) {
            buffer.clear();
            serde_json::to_writer(&mut buffer, chunk)?;
            data.extend_from_slice(&crate::digest::sha256(&buffer));
        }
        Ok(())
    }
    let mut data = Vec::new();
    digest(resources, &mut data)?;
    digest(records, &mut data)?;
    Ok(sha256_hex(&data))
}

fn annotate_draw_sources(records: &mut [Record], slots: &BTreeMap<String, usize>) {
    let mut sources = vec![BTreeSet::new(); records.len()];
    for (slot, r) in records.iter().enumerate() {
        let links: &[&str] = match r.binding.as_deref() {
            Some(record::Binding::SpriteDefinition {
                first_match: true, ..
            }) => &["resident-group"],
            Some(
                record::Binding::FieldSelection { .. } | record::Binding::BattleSelection { .. },
            ) => &["animation", "image"],
            Some(record::Binding::BattleResident { .. }) => {
                sources[slot].insert(slot);
                continue;
            }
            _ => continue,
        };
        for edge in &r.dependencies {
            if links.contains(&edge.kind.as_str())
                && let Some(index) = edge.target.as_ref().and_then(|id| slots.get(id))
            {
                sources[*index].insert(slot);
            }
        }
    }
    for kind in ["resident-group", "animation-program"] {
        for (slot, r) in records.iter().enumerate() {
            if r.kind != kind || sources[slot].is_empty() {
                continue;
            }
            let selectors = sources[slot].clone();
            for edge in &r.dependencies {
                if matches!(edge.kind.as_str(), "animation" | "cell" | "metadata-cell")
                    && let Some(index) = edge.target.as_ref().and_then(|id| slots.get(id))
                {
                    sources[*index].extend(&selectors);
                }
            }
        }
    }
    for (slot, selectors) in sources.into_iter().enumerate() {
        if selectors.is_empty() || selectors.contains(&slot) {
            continue;
        }
        let mut inputs = BTreeSet::new();
        for selector in selectors {
            for edge in &records[selector].dependencies {
                let kind = match edge.kind.as_str() {
                    "palette" => "palette",
                    "texture-source" | "image" => "texture-source",
                    _ => continue,
                };
                if let Some(id) = &edge.target
                    && id != &records[slot].id
                {
                    inputs.insert((kind, id.clone()));
                }
            }
        }
        let record = &mut records[slot];
        if record.size == 1
            && record
                .dependencies
                .iter()
                .any(|d| d.kind == "metadata-lookup")
        {
            continue;
        }
        for (kind, id) in inputs {
            record
                .dependencies
                .retain(|edge| edge.target.is_some() || edge.kind != kind);
            crate::scene::link(
                record,
                kind,
                Some(id),
                "Only under the linked draw selection and matching upload.".into(),
            );
        }
    }
}

fn annotate_definition_groups(
    resources: &mut [Resource],
    records: &mut [Record],
    definitions: &BTreeMap<String, Vec<(usize, u8)>>,
    residents: &BTreeMap<String, Vec<usize>>,
) -> Result<()> {
    let resource_slots: BTreeMap<_, _> = resources
        .iter()
        .enumerate()
        .map(|(slot, resource)| (resource.id.clone(), slot))
        .collect();
    let record_slots: BTreeMap<_, _> = records
        .iter()
        .enumerate()
        .map(|(slot, record)| (record.id.clone(), slot))
        .collect();
    for (parent, definitions) in definitions {
        let source = &resources[resource_slots[parent]].source;
        let candidates: Vec<_> = residents
            .iter()
            .filter(|(id, _)| resources[resource_slots[*id]].source == *source)
            .collect();
        for &(offset, group) in definitions {
            let definition = record::entry_id(parent, "sprite-definition", offset);
            let slot = record_slots[&definition];
            let selected = match candidates.as_slice() {
                [(resident, groups)] => groups.get(usize::from(group)).map(|offset| {
                    (
                        *resident,
                        record::entry_id(resident, "resident-group", *offset),
                    )
                }),
                _ => None,
            };
            let (target, status, reason) = if let Some((resident, target)) = selected {
                let target_slot = *record_slots.get(&target).ok_or_else(|| {
                    Error::Invalid(
                        "sprite definition selects a missing resident group record".into(),
                    )
                })?;
                records[target_slot].uses.push(definition.clone());
                if matches!(
                    records[slot].binding.as_deref(),
                    Some(record::Binding::SpriteDefinition {
                        first_match: true,
                        ..
                    })
                ) {
                    crate::scene::link(
                        &mut records[target_slot],
                        "sprite-definition",
                        Some(definition.clone()),
                        "This first-match definition addresses the group under the normal AREA base. Its page and reset CLUT are candidates for each referenced program and cell.".into(),
                    );
                }
                resources[resource_slots[resident]]
                    .uses
                    .push(definition.clone());
                (
                    Some(target),
                    "conditional",
                    format!(
                        "Group {group} selects this same-archive table only if the definition supplied the same entity's +0x2C, flag +0x24 bit zero is clear, these declared sources are loaded, and the active definition/resident pointers remain 0x800E3804/0x800D3800 with stable entity state. The final +0x4B byte independently selects a program; valid selectors, lookup execution and later overwrites remain unresolved."
                    ),
                )
            } else {
                (
                    None,
                    "unresolved",
                    format!(
                        "Group {group} lacks one unambiguous decoded same-archive 0x800D3800 group table; active bases, entity flags and loading require separate qualification."
                    ),
                )
            };
            records[slot].dependencies.push(Dependency {
                kind: "resident-group".into(),
                target,
                status: status.into(),
                reason,
            });
        }
    }
    let requests = crate::lookup::associate(records, &record_slots)?;
    crate::scene::propagate_requests(
        resources,
        records,
        &requests,
        &resource_slots,
        &record_slots,
    )?;
    let copies = crate::artwork::associate(resources, records, &resource_slots, &record_slots);
    crate::scene::propagate_requests(resources, records, &copies, &resource_slots, &record_slots)?;
    let local = crate::actors::classify(resources, records, &resource_slots);
    crate::scene::propagate_requests(resources, records, &local, &resource_slots, &record_slots)?;
    annotate_draw_sources(records, &record_slots);
    for resource in resources {
        resource.uses.sort();
        resource.uses.dedup();
    }
    for record in records {
        record.uses.sort();
        record.uses.dedup();
        record.dependencies.sort_by(|a, b| {
            (&a.kind, &a.target, &a.status, &a.reason)
                .cmp(&(&b.kind, &b.target, &b.status, &b.reason))
        });
        record.dependencies.dedup();
    }
    Ok(())
}

fn annotate_area_requests(resources: &mut [Resource]) -> Result<()> {
    let exe = format!("{}:SLUS_004.22#file", sources::RELEASE);
    let game = format!("{}:BIN/ETC/GAME.EMI#entry-000", sources::RELEASE);
    let has_exe = resources.iter().any(|resource| resource.id == exe);
    let has_game = resources.iter().any(|resource| resource.id == game);
    for archive in resources.chunk_by_mut(|a, b| a.source == b.source) {
        let Some(mut request) = area::source_request(&archive[0].source) else {
            continue;
        };
        if has_exe && has_game {
            crate::loader::area_stage(archive, &mut request)?;
        }
        let bound = request.staged_rows.is_some();
        let status = if bound { "verified" } else { "unresolved" };
        let resource = archive
            .iter_mut()
            .find(|r| r.area_surface.is_some())
            .ok_or_else(|| {
                Error::Invalid(format!("missing AREA surface at slot {}", request.slot))
            })?;
        if resource.load_argument != Some(0x8010_4000) || resource.emi_type != Some(0) {
            return Err(Error::Invalid(format!(
                "unexpected AREA surface destination for {}",
                resource.id
            )));
        };
        resource.evidence.extend([
            "BIN/ETC/GAME.EMI#0@0x8019FB80:conditional-area-slot-request".into(),
            "SLUS_004.22@0x80162160:slot-lba-lookup".into(),
            "SLUS_004.22@0x80182444:original-area-disc-extents".into(),
            "SLUS_004.22@0x80162D00:status-three-predicate".into(),
            "BIN/ETC/GAME.EMI#0@0x8019FBFC:palette-stage-call".into(),
            "SLUS_004.22@0x8014E284:clear-and-copy-palette-rows".into(),
        ]);
        resource.dependencies.push(Dependency {
            kind: "area-request".into(),
            target: Some(game.clone()),
            status: status.into(),
            reason: format!(
                "GAME saves a0 in s0. If (s0 & 0xffff) = {} differs from halfword 0x80143F00 and byte 0x80143BB0 is 5, GAME saves the new index and requests slot {}. Otherwise this call bypasses the request and stage.",
                request.index, request.slot,
            ),
        });
        resource.dependencies.push(Dependency {
            kind: "area-slot-lba".into(),
            target: Some(exe.clone()),
            status: status.into(),
            reason: format!(
                "Slot {} selects LBA {} at 0x80182444. Transfer addresses use consecutive whole sectors after the header and stay within the qualified archive.",
                request.slot, request.lba,
            ),
        });
        resource.dependencies.push(Dependency {
            kind: "area-palette-stage".into(),
            target: Some(exe.clone()),
            status: status.into(),
            reason: "GAME waits for status 3. SLUS 0x8014E284 clears rows 28..31 then copies 32 rows of 512 bytes from 0x80033800 to 0x80037800. Normal loads replace the indicated rows. Flag 0x20 leaves all first 28 rows incoming. Without completion there is no stage.".into(),
        });
        resource.area_surface.as_mut().unwrap().request = Some(request);
    }
    Ok(())
}

impl Index {
    pub(crate) fn graph_matches(&self) -> bool {
        self.schema == SCHEMA
            && self.interpretation_sha256 == interpretation_hash()
            && self.categories == categories()
            && graph_digest(&self.resources, &self.records)
                .is_ok_and(|hash| hash == self.graph_sha256)
    }

    pub fn load(path: &Path) -> Result<Self> {
        let index: Self = serde_json::from_slice(&sources::read_bounded(
            path,
            MAX_INDEX_BYTES,
        )?)
        .map_err(|error| {
            if error.is_data() {
                return Error::StaleIndex(format!(
                    "catalog fields do not match the supported schema: {error}; rebuild with textures index ORIGINAL_INPUT --output NEW_INDEX"
                ));
            }
            Error::from(error)
        })?;
        index.check_fresh()?;
        Ok(index)
    }

    pub fn check_fresh(&self) -> Result<()> {
        let stale = |reason| {
            Error::StaleIndex(format!(
                "{reason}; rebuild with textures index {} --output NEW_INDEX",
                self.input.display()
            ))
        };
        if self.schema != SCHEMA
            || self.release != sources::RELEASE
            || self.interpretation_sha256 != interpretation_hash()
        {
            return Err(stale(
                "index schema, policy, format, or mapping evidence changed",
            ));
        }
        let source = (!self.is_tree)
            .then(|| self.files.first().map(|file| file.path.as_str()))
            .flatten();
        let input = sources::qualify(&self.input, source)
            .map_err(|_| stale("source inventory or bytes changed"))?;
        let fresh = build(&input).map_err(|_| stale("source layout changed"))?;
        if self != &fresh {
            return Err(stale(
                "catalog content differs from captured sources and current interpretation",
            ));
        }
        Ok(())
    }
}

#[derive(Default)]
pub struct Filter<'a> {
    pub category: Option<&'a str>,
    pub source: Option<&'a str>,
    pub asset: Option<&'a str>,
    pub storage: Option<&'a str>,
    pub kind: Option<&'a str>,
    pub palette: Option<&'a str>,
    pub animation: Option<&'a str>,
    pub dependency: Option<&'a str>,
    pub evidence: Option<&'a str>,
}

pub struct QueryFields<'a> {
    pub(crate) id: &'a str,
    pub(crate) parent: Option<&'a str>,
    pub(crate) source: &'a str,
    pub(crate) categories: &'a [String],
    pub(crate) storage: &'a str,
    pub(crate) kind: &'a str,
    pub(crate) evidence_status: &'a str,
    pub(crate) dependencies: &'a [Dependency],
    pub(crate) is_palette: bool,
    pub(crate) is_animation: bool,
}

pub trait Queryable {
    fn query_fields(&self) -> QueryFields<'_>;
}

impl Queryable for Resource {
    fn query_fields(&self) -> QueryFields<'_> {
        QueryFields {
            id: &self.id,
            parent: None,
            source: &self.source,
            categories: &self.categories,
            storage: &self.storage,
            kind: &self.kind,
            evidence_status: &self.evidence_status,
            dependencies: &self.dependencies,
            is_palette: self.palette_upload.is_some(),
            is_animation: self.resident_animation.is_some()
                || self.sprite_bank.is_some()
                || self.save_icon.is_some(),
        }
    }
}

impl Filter<'_> {
    pub fn matches(&self, resource: &impl Queryable) -> bool {
        let resource = resource.query_fields();
        let has_reference = |kind: &str, target: &str| {
            resource
                .dependencies
                .iter()
                .any(|edge| edge.kind == kind && edge.target.as_deref() == Some(target))
        };
        self.category
            .is_none_or(|value| resource.categories.iter().any(|category| category == value))
            && self
                .source
                .is_none_or(|value| resource.source.contains(value))
            && self.asset.is_none_or(|value| resource.id == value)
            && self.storage.is_none_or(|value| resource.storage == value)
            && self.kind.is_none_or(|value| resource.kind == value)
            && self
                .evidence
                .is_none_or(|value| resource.evidence_status == value)
            && self.dependency.is_none_or(|value| {
                resource
                    .parent
                    .is_some_and(|parent| value == "source" || value == parent)
                    || resource
                        .dependencies
                        .iter()
                        .any(|edge| edge.kind == value || edge.target.as_deref() == Some(value))
            })
            && self.palette.is_none_or(|value| {
                (resource.is_palette && resource.id == value) || has_reference("palette", value)
            })
            && self.animation.is_none_or(|value| {
                (resource.is_animation && resource.id == value) || has_reference("animation", value)
            })
    }
}

pub use crate::coverage::coverage;
