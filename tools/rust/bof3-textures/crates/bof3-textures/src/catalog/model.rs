use crate::{
    Error, Result,
    codecs::{bank, formats::Upload, palette::PaletteUpload},
    readers::combat::{resident, sprite_bank, sprite_definition, stream_family},
    readers::display::save_icon,
    readers::exploration::area,
};
use serde::{Deserialize, Serialize};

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
                Some("tools/rust/bof3-audio/crates/bof3-audio/src/xa/extraction.rs")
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
    pub(crate) transfer: Option<crate::readers::exploration::loader::Transfer>,
    #[serde(skip_serializing_if = "Vec::is_empty", default)]
    pub(crate) callbacks: Vec<crate::readers::exploration::residency::Callback>,
    pub kind: String,
    pub categories: Vec<String>,
    pub storage: String,
    pub decode: String,
    pub pack: String,
    pub evidence_status: String,
    pub evidence: Vec<String>,
    pub dependencies: Vec<Dependency>,
    pub uses: Vec<String>,
    pub(crate) upload: Option<Upload>,
    pub(crate) palette_upload: Option<PaletteUpload>,
    pub(crate) bank: Option<bank::Info>,
    pub(crate) sprite_bank: Option<sprite_bank::Info>,
    pub(crate) stream_request: Option<stream_family::Request>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub(crate) stream: Option<crate::readers::display::streams::Inventory>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub(crate) battle_request: Option<crate::readers::combat::battle::Request>,
    pub(crate) resident_animation: Option<resident::Info>,
    pub(crate) area_surface: Option<area::Info>,
    pub(crate) sprite_definitions: Option<sprite_definition::Info>,
    #[serde(
        default,
        skip_serializing_if = "crate::readers::combat::graphics::Layout::is_empty"
    )]
    pub(crate) graphics: crate::readers::combat::graphics::Layout,
    pub(crate) save_icon: Option<save_icon::Info>,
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

#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(rename_all = "kebab-case")]
pub enum CoordinateSpace {
    File,
    DecodedBank,
    EntryPayload,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(tag = "kind", rename_all = "kebab-case", deny_unknown_fields)]
pub enum PrimitiveSource {
    Untextured,
    SpellPage {
        position: [u16; 2],
        bits: u8,
        blend: Option<u8>,
        palette_row: u16,
        palette_x: Option<u16>,
    },
    ScenePage {
        position: Option<[u16; 2]>,
        bits: u8,
        blend: u8,
        clut: Option<u16>,
    },
    Resident {
        position: [u16; 2],
        bits: u8,
        palette_row: u16,
    },
    FramebufferCopy {
        destination: [u16; 2],
        bits: u8,
    },
    GeneratedPage {
        position: [u16; 2],
        bits: u8,
    },
    AreaSurface,
    FieldPage {
        page: u16,
        clut: u16,
        uv_bounds: [[u8; 2]; 2],
    },
    Unresolved,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct SurfaceRead {
    pub site: u32,
    pub constructor: Option<u32>,
    pub words: Vec<u32>,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(tag = "kind", rename_all = "kebab-case", deny_unknown_fields)]
pub enum Binding {
    TestArea {
        area: u16,
        position: [u8; 2],
        label: [u8; 10],
    },
    CapturedPalette {
        mission: String,
        state_sha256: String,
        vram_sha256: String,
        clut: u16,
        words: [u16; 32],
        words_sha256: String,
    },
    PartyAction {
        selector_id: u8,
        command: u8,
        sprite_id: u16,
        program: u8,
        mirror: bool,
        party_slots: Vec<[u8; 2]>,
    },
    ResidentGroup {
        program_offsets: Vec<usize>,
    },
    BossPart {
        part: u8,
        sprite_id: u16,
        programs: [u8; 10],
    },
    BossAnchor {
        part: u8,
        anchor: [i16; 2],
    },
    EnemyPose {
        archive: u8,
        row: u8,
        writers: Vec<u32>,
        table: Vec<u8>,
        program_limit: u8,
    },
    EffectResident {
        program_offsets: Vec<usize>,
        draws: Vec<crate::readers::combat::effect_resident::Draw>,
    },
    SpriteLookup {
        call: u32,
        sprite_id: u16,
        selectors: Vec<u8>,
        condition: String,
        #[serde(default, skip_serializing_if = "Vec::is_empty")]
        rows: Vec<LookupRow>,
        #[serde(default, skip_serializing_if = "Vec::is_empty")]
        no_match: Vec<u16>,
    },
    SpriteDefinition {
        definition: sprite_definition::Definition,
        reset_clut: u16,
        first_match: bool,
        artwork_sha256: Option<String>,
    },
    BattleResident {
        group: u8,
        program_offsets: Vec<usize>,
        selectors: Vec<u8>,
        page: u8,
        v_base: u8,
        bits: u8,
        cluts: Vec<u16>,
        consumers: Vec<u32>,
    },
    CommandIcon {
        selector: u8,
        uv: [u8; 2],
        size: u8,
        page: u16,
        clut: u16,
    },
    CommandSlot {
        slot: u8,
        selector: u8,
        position: Option<[u8; 2]>,
    },
    HudStrip {
        uv: [u8; 2],
        size: [u8; 2],
        selectors: u8,
        advance: u8,
        pitch: u8,
        #[serde(default, skip_serializing_if = "Vec::is_empty")]
        label_order: Vec<u8>,
        page: u16,
        palette_row: u16,
    },
    ObjectMesh {
        selector: u8,
        count: u8,
        flags: u8,
        page: u16,
        alternate_page: u16,
        first_quad: u32,
    },
    ObjectQuad {
        clut: u16,
        uv: [[u8; 2]; 4],
    },
    ObjectPlacement {
        selector: u8,
        handler: u8,
        slot: Option<u8>,
        direction: u8,
        position_q16: [u32; 2],
        guards: Vec<usize>,
    },
    EffectGlyph {
        site: u32,
        selector: u8,
        uv: [u8; 2],
        page: u16,
    },
    Kanji {
        escape: u8,
        code: u8,
        uv: [u8; 2],
        uv_end: [u8; 2],
    },
    EffectPrimitive {
        site: u32,
        constructor: u32,
        opcode: u8,
        source: PrimitiveSource,
    },
    EffectBadge {
        index: u8,
        uv: [u8; 2],
    },
    EndingLookahead {
        address: u32,
        selectors: Vec<u8>,
        advances: Vec<u8>,
        y: i16,
    },
    GameOverPose {
        count: u8,
        slot: u8,
        position: [u16; 2],
        selectors: [u8; 4],
    },
    ScreenRegion {
        selector: u8,
        uv: [u8; 2],
        size: [u16; 2],
        position: Option<[i16; 2]>,
        page: u16,
        cluts: Vec<u16>,
        advance: Option<u8>,
        consumer: u32,
    },
    InterfaceSprite {
        selector: Option<u8>,
        uv: [u8; 2],
        size: [u8; 2],
        page: u16,
        clut: u16,
        consumer: u32,
    },
    Glyph {
        reader: crate::readers::display::font::Reader,
        codes: Vec<u8>,
        uv: [u8; 2],
        size: [u8; 2],
        page: u16,
        row_offsets: Vec<usize>,
    },
    RowIcon {
        selector: u8,
        table: Option<crate::readers::display::row_icon::Table>,
        slot: Option<u8>,
        calls: Vec<u32>,
    },
    IconInput {
        request: crate::readers::display::row_icon::Request,
        slot: u8,
    },
    PanelWindow {
        page: u16,
        uv: [u8; 2],
        size: [u8; 2],
        cluts: [u16; 8],
    },
    AreaDirectory {
        directory: crate::readers::exploration::embedded::Directory,
    },
    AreaDirectoryPointer {
        area: u16,
        address: u32,
    },
    AreaCommandLengths {
        lengths: [u8; 15],
    },
    PanelCall {
        call: crate::readers::display::panel::Call,
    },
    EquipmentMask {
        kind_index: u8,
        id: u8,
        mask: u8,
    },
    ScrollCall {
        site: u32,
        texture: crate::readers::display::facility::Tile,
    },
    MenuRectangle {
        table: u8,
        selector: u8,
        uv: [u8; 2],
        size: [u8; 2],
    },
    MenuList {
        flags: Vec<u8>,
        calls: Vec<crate::readers::display::menu::Call>,
        pieces: Vec<crate::readers::display::menu::Piece>,
    },
    MenuDraw {
        site: u32,
        selector: u8,
        flags: u8,
        clut: u16,
    },
    MenuPiece {
        table: u8,
        offset: [i16; 2],
        sprite: u8,
    },
    MenuTile {
        selector: u8,
        tile: crate::readers::display::facility::Tile,
    },
    Portrait {
        selector: u8,
        uv: [u8; 2],
        size: [u8; 2],
        page: u16,
        clut: u16,
        consumer: u32,
        calls: Vec<u32>,
        wrapped_calls: Vec<u32>,
    },
    BossMode {
        mode: u8,
        area: u16,
        flags: u8,
        facing: u8,
        setup: u32,
        formation: u8,
        request_index: u8,
        slot: u16,
        archive: String,
    },
    BossCall {
        mode: u8,
        address: u32,
        selector: Option<u8>,
        state: u8,
        routine: u32,
        condition: String,
    },
    AreaController {
        area: u16,
        selector: u8,
        argument: u8,
        position_q16: [u32; 2],
        guards: Vec<usize>,
        handler: u32,
        callback: Option<u32>,
        #[serde(skip_serializing_if = "Option::is_none")]
        calls: Option<crate::readers::exploration::dispatch::Calls>,
        step_q16: Option<u32>,
        #[serde(default, skip_serializing_if = "Vec::is_empty")]
        surface_reads: Vec<SurfaceRead>,
        surfaces: Vec<(u32, area::View)>,
    },
    Effect {
        selector: u8,
        slot: Option<u16>,
        handler: u32,
        commands: Vec<u8>,
        grouped: Vec<u16>,
        disposition: String,
    },
    SaveHeader {
        mode: u8,
        header_offset: usize,
        frame: Option<u8>,
    },
    BattleSelection {
        root: usize,
        root_sha256: String,
        selector: u8,
        direction: u8,
        mirror_flag: u8,
        palette_slots: Vec<u8>,
    },
    Formation {
        area: u16,
        row: u8,
        templates: [Option<u8>; 8],
        weight: u8,
        normal_rolls: Option<[u8; 2]>,
        position_thresholds: [u8; 8],
    },
    Encounter {
        area: u16,
        slot: u8,
        enemy_id: u8,
        name: String,
        formations: Vec<[u8; 2]>,
        class_key: u16,
        sprite_id: Option<u16>,
        dispatch: u8,
        variant: u8,
        group: Option<u8>,
        clut: Option<u16>,
        page: Option<u8>,
        v_base: Option<u8>,
    },
    WorldMarker {
        area: u16,
        selector: u8,
        mask: Option<u16>,
        alternate_page: u16,
        page: u16,
        clut: u16,
        uv: [u8; 2],
        size: [u8; 2],
    },
    Environment {
        opcode: u8,
        #[serde(skip_serializing_if = "Option::is_none")]
        gradient: Option<crate::readers::exploration::environment::Gradient>,
        condition: Option<u16>,
        period: Option<u16>,
        transfers: Vec<crate::readers::exploration::environment::Transfer>,
    },
    AreaSetup {
        operation: crate::readers::exploration::environment::Initializer,
    },
    Decoration {
        opcode: u8,
        anchor: [u8; 2],
        draw: crate::readers::exploration::decoration::Draw,
    },
    AreaSwitch {
        operation: area::Switch,
    },
    EastWallRelease {
        cells: Vec<u16>,
    },
    Surface {
        placement: area::Placement,
        uv: [[u8; 2]; 4],
        page: u16,
        alternate_page: u16,
        clut: u16,
    },
    AreaParty {
        area: u16,
        identifier: u8,
        slot: u8,
        selector: u8,
        flags: u8,
        guards: Vec<usize>,
    },
    MasterInteraction {
        index: u8,
        name: String,
        interaction: u16,
        selector: u8,
        callback: u32,
    },
    AreaActor {
        area: u16,
        handler: u8,
        battle_position: Option<u8>,
        role: Option<String>,
        #[serde(skip_serializing_if = "Option::is_none")]
        startup: Option<crate::readers::combat::resident::Startup>,
        sprite_id: u16,
        argument: u8,
        flags: u8,
        selectors: Vec<u8>,
        mirror: Option<bool>,
        guards: Vec<usize>,
        clut: Option<u16>,
        page: Option<u8>,
        v_base: Option<u8>,
    },
    FieldSelection {
        root: usize,
        root_sha256: String,
        party_id: Option<u8>,
        selector: u8,
        action: String,
        directions: Vec<u8>,
        mirror_flag: u8,
    },
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct LookupRow {
    pub input: u16,
    pub offset: usize,
    pub program: u8,
    pub mirror: Option<bool>,
}

impl CoordinateSpace {
    pub(crate) fn label(self) -> &'static str {
        match self {
            Self::File => "file",
            Self::DecodedBank => "decoded-bank",
            Self::EntryPayload => "entry-payload",
        }
    }
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Record {
    pub id: String,
    pub parent: String,
    pub source: String,
    pub entry: Option<usize>,
    pub coordinate_space: CoordinateSpace,
    pub coordinate_source_sha256: String,
    pub offset: usize,
    pub size: usize,
    pub sha256: String,
    pub kind: String,
    pub categories: Vec<String>,
    pub storage: String,
    pub decode: String,
    pub pack: String,
    pub evidence_status: String,
    pub evidence: Vec<String>,
    pub dependencies: Vec<Dependency>,
    pub uses: Vec<String>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub(crate) binding: Option<Box<Binding>>,
}

impl Record {
    pub fn area_mesh_selector(&self) -> Option<u8> {
        match self.binding.as_deref()? {
            Binding::ObjectMesh { selector, .. } => Some(*selector),
            _ => None,
        }
    }
}
