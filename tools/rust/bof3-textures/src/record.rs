//! Source-bound records inside validated sprite, resident and save-icon layouts.

use std::collections::BTreeMap;

use serde::{Deserialize, Serialize};

use crate::{
    Error, Result, animation, area,
    catalog::{Dependency, QueryFields, Queryable, Resource},
    cell,
    digest::sha256_hex,
    resident, save_icon, sprite_bank, sprite_definition,
};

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
        draws: Vec<crate::effect_resident::Draw>,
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
        reader: crate::font::Reader,
        codes: Vec<u8>,
        uv: [u8; 2],
        size: [u8; 2],
        page: u16,
        row_offsets: Vec<usize>,
    },
    RowIcon {
        selector: u8,
        table: Option<crate::row_icon::Table>,
        slot: Option<u8>,
        calls: Vec<u32>,
    },
    IconInput {
        request: crate::row_icon::Request,
        slot: u8,
    },
    PanelWindow {
        page: u16,
        uv: [u8; 2],
        size: [u8; 2],
        cluts: [u16; 8],
    },
    AreaDirectory {
        directory: crate::embedded::Directory,
    },
    AreaDirectoryPointer {
        area: u16,
        address: u32,
    },
    AreaCommandLengths {
        lengths: [u8; 15],
    },
    PanelCall {
        call: crate::panel::Call,
    },
    EquipmentMask {
        kind_index: u8,
        id: u8,
        mask: u8,
    },
    ScrollCall {
        site: u32,
        texture: crate::facility::Tile,
    },
    MenuRectangle {
        table: u8,
        selector: u8,
        uv: [u8; 2],
        size: [u8; 2],
    },
    MenuList {
        flags: Vec<u8>,
        calls: Vec<crate::menu::Call>,
        pieces: Vec<crate::menu::Piece>,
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
        tile: crate::facility::Tile,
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
        calls: Option<crate::dispatch::Calls>,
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
        gradient: Option<crate::environment::Gradient>,
        condition: Option<u16>,
        period: Option<u16>,
        transfers: Vec<crate::environment::Transfer>,
    },
    AreaSetup {
        operation: crate::environment::Initializer,
    },
    Decoration {
        opcode: u8,
        anchor: [u8; 2],
        draw: crate::decoration::Draw,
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
        startup: Option<crate::resident::Startup>,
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
    fn label(self) -> &'static str {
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
    pub binding: Option<Box<Binding>>,
}

impl Queryable for Record {
    fn query_fields(&self) -> QueryFields<'_> {
        QueryFields {
            id: &self.id,
            parent: Some(&self.parent),
            source: &self.source,
            categories: &self.categories,
            storage: &self.storage,
            kind: &self.kind,
            evidence_status: &self.evidence_status,
            dependencies: &self.dependencies,
            is_palette: self.kind == "palette-record",
            is_animation: matches!(
                self.kind.as_str(),
                "animation-program" | "animation-selection"
            ) || self
                .categories
                .iter()
                .any(|category| category == "animated-environment"),
        }
    }
}

pub(crate) struct Builder<'a> {
    parent: &'a Resource,
    source: &'a [u8],
    space: CoordinateSpace,
    source_sha256: String,
    records: BTreeMap<String, Record>,
}

pub(crate) fn entry_id(parent: &str, kind: &str, offset: usize) -> String {
    format!("{parent}/entry-payload/{kind}@{offset:08x}")
}

impl<'a> Builder<'a> {
    pub(crate) fn id(&self, kind: &str, offset: usize) -> String {
        format!(
            "{}/{}/{kind}@{offset:08x}",
            self.parent.id,
            self.space.label()
        )
    }

    pub(crate) fn add(
        &mut self,
        kind: &str,
        offset: usize,
        size: usize,
        usage: String,
    ) -> Result<String> {
        let end = offset
            .checked_add(size)
            .ok_or_else(|| Error::Invalid("bank record extent overflows its coordinates".into()))?;
        let bytes = self.source.get(offset..end).ok_or_else(|| {
            Error::Invalid("bank record extent exceeds its coordinate source".into())
        })?;
        let id = self.id(kind, offset);
        if let Some(record) = self.records.get_mut(&id) {
            if record.size != size {
                return Err(Error::Invalid(
                    "aliased bank record has conflicting extents".into(),
                ));
            }
            record.uses.push(usage);
            return Ok(id);
        }
        let consumer = match kind {
            "area-test-pair" | "area-test-label" => {
                "MTEST#0/RTEST#1@0x801D0C04,0x801D0D94:parallel-pairs-and-labels".into()
            }
            "object-mesh" => {
                "SLUS_004.22@0x8015AC8C,0x8015AD78,0x8015AE88:quad-list-and-page".into()
            }
            "object-quad" => "SLUS_004.22@0x8015AF08,0x8015B200:POLY_FT4-and-CLUT".into(),
            "object-placement" => {
                "BIN/ETC/GAME.EMI#0@0x801A68C0,0x801A6C98:mesh-selector-and-anchor".into()
            }
            "effect-dispatch" => {
                "BIN/BATTLE/BATTLE.EMI#15@0x800AE20C,0x800AE230,0x800AE31C:effect-slot".into()
            }
            "effect-primitive" => {
                "SLUS_004.22@0x8017A954..0x8017AB28:GPU-packet-constructors".into()
            }
            "effect-badge" => "0x800AEA2C,0x800AEBC8:paired-FT4".into(),
            "effect-glyph" => "0x801EFD54,0x801EEDBC,0x801EEF84:12px-FT4-symbol-table".into(),
            "kanji-cell" => "AREA#4@0x801D9850..0x801D9A2C:two-byte-glyph-selector".into(),
            "encounter-figure" => "BIN/BATTLE/BATTLE.EMI#15@0x800ABEB4:class-sprite-key".into(),
            "enemy-pose" => "BATTLE#3@0x801E2314:stateDeriveScriptFlag".into(),
            "boss-part" => "BOSS055@0x800C26D4,0x800C2708:work-state-to-part-handler".into(),
            "boss-anchor" => "BOSS055@0x800C3284,0x800C33D8:scaled-or-native-part-origin".into(),
            "encounter-formation" => {
                "BIN/ETC/GAME.EMI#0@0x801C6178,0x801C6A7C:weighted-selection".into()
            }
            "boss-mode" => "BIN/ETC/GAME.EMI#0@0x80197D88,0x801C7A54:mode-and-disc-request".into(),
            "boss-call" => "BIN/ETC/GAME.EMI#0@0x801C7A54:script-mode-argument".into(),
            "area-controller" => "BIN/ETC/GAME.EMI#0@0x8019615C,0x8019A12C:area-controller".into(),
            "sprite-lookup" => "SLUS_004.22@0x8014DD3C:first-keyed-definition".into(),
            "party-action" => {
                "SLUS_004.22@0x8014D6DC,0x8014D79C,0x8014D7C8:high-bit-party-request".into()
            }
            "portrait-selection" => "US-portrait-table:four-byte-UV-and-CLUT".into(),
            "hand-cursor" => "SLUS_004.22@0x80164838:hand-sprite".into(),
            "dialog-marker" => "SLUS_004.22@0x801526F4:flag-0x20".into(),
            "start-label" => "START#8@0x801E6E18:menu-label".into(),
            "dragon-icon" => "BATTLE#15@0x800B1DAC,0x800B6D68:icon-remap".into(),
            "command-icon" => "SLUS_004.22@0x801644D8,0x80149C78:command-palette".into(),
            "countdown-icon" => "BATTLE#3@0x801D7D10,0x801D0C64:countdown-palette".into(),
            "countdown-slot" => "BATTLE#3@0x801D7A40,0x801EAE94:anchor-offsets".into(),
            "command-slot" => "0x801E940C,0x801E94A0,0x801EC354:status-command-order".into(),
            "title-unused" => "GAME#1@0x801D1C6C:unselected-row".into(),
            "title-region" => "GAME#1@0x801D17D8:rectangle-table".into(),
            "attract-logo" => "GAME#1@0x801D12B4:selector-10-after-AREA004".into(),
            "game-over-region" => "BATL_OVR#0@0x801EF180,0x801EF3B4:retail-sprites".into(),
            "game-over-pose" => "BATL_OVR#0@0x801EEC7C,0x801EF60C:party-position".into(),
            "ending-glyph" => "SCENA17#0@0x801F91F0,0x801F97DC:credit-selector-and-advance".into(),
            "ending-logo" => "SCENA17#0@0x801F9160:credit-logo".into(),
            "ending-fin" => "SCENA17#0@0x801F8FAC:closing-label".into(),
            "ending-lookahead" => "SCENA17#0@0x801F93C8:offscreen-final-row".into(),
            "casino-card" | "casino-back" => "BIN/ETC/COMMU02.EMI#8@0x801D2CF8:card-sprite".into(),
            "casino-blank" => "COMMU02#0:unselected-sheet-border-at-96-40".into(),
            "casino-window" => "0x801D875C,0x801DAE88:alternate-window".into(),
            "casino-icon" => "0x801D8F8C,0x801DAEDC:record-portrait".into(),
            "casino-frame" => "0x801D91DC,0x801D9A9C:GAME-sprite-lists".into(),
            "menu-rectangle" => "0x801AF270:GAME-sprite-UV-and-extents".into(),
            "menu-list" => "0x801AF390:signed-eight-pixel-offsets-and-selector".into(),
            "menu-draw" => "0x801AF2A0,0x801AF270:direct-sprite-selection".into(),
            "panel-window" => "0x801AE3F0:repeating-frame-texture".into(),
            "panel-call" => "0x801AE3F0:frame-submission".into(),
            "area-directory" => "0x8019FD8C:area-initialization-directory".into(),
            "area-directory-pointer" => "0x8019FD84:resident-area-dispatch".into(),
            "area-command-lengths" => "0x801A43E4:area-command-advance".into(),
            "equipment-mask" => "0x80165EC0:panel-character-bit".into(),
            "scroll-call" => "0x801AFA1C:scroll-thumb".into(),
            "row-icon" => "0x801AEA80:FIRST-row-248".into(),
            "row-icon-slot" => "0x801AEA80:equipment-item-ability-icon".into(),
            "row-icon-call" => "0x801AEA80:direct-icon".into(),
            "row-icon-input" => "0x80165E04,0x801660DC:item-class-or-ability-mask".into(),
            "casino-panel" => "0x801D2EDC,0x801DAC60:casino-window-metrics".into(),
            "job-icon" => "COMMU01#7@0x801D3EFC:job-icon-and-palette".into(),
            "job-piece" => "COMMU01#7@0x801D4030:window-and-header".into(),
            "queue-border" | "queue-fill" => "COMMU05#7@0x801D1724:repeated-panel-pieces".into(),
            "queue-icon" => "COMMU05#7@0x801D0F50:queue-icon".into(),
            "music-bar" => "COMMU03#6@0x801D1614:stretched-meter".into(),
            "fishing-sprite" => "AREA#4@0x801E0C80,0x801E0DCC:page-and-sprite-tables".into(),
            "fishing-strip" => "AREA#4@0x801D799C:stretched-edge".into(),
            "fishing-cursor" => "AREA#4@0x801D1840,0x801D1898:four-step-cursor".into(),
            "glyph-8x8" => "SLUS_004.22@0x8015012C:8-by-8-character".into(),
            "glyph-plain-8x12" => "SLUS_004.22@0x8014FFB4:plain-8-by-12-character".into(),
            "glyph-compact" => "SLUS_004.22@0x8014FE0C:clipped-8-by-8-character".into(),
            "glyph-compact-extended" => "SLUS_004.22@0x8014FD84:compact-control-15-operand".into(),
            "hud-digit-small" => "0x801D94D4,0x801D95C8,0x801D9620:four-columns-or-sentinel".into(),
            "hud-digit-large" => "0x801D9684,0x801D9754,0x801D979C:three-columns".into(),
            "hud-label" => "0x801D9804,0x801D98CC,0x801E5E14:selectors-0-to-2".into(),
            "glyph-8x12" => "SLUS_004.22@0x8014FA58:ordinary-character".into(),
            "glyph-extended" => "SLUS_004.22@0x8014F84C:control-15-operand".into(),
            "master-interaction" => {
                "GAME#0@0x801A72E8,0x801A7878,0x801A86D4:master-menu-dispatch".into()
            }
            "area-actor" => "BIN/ETC/GAME.EMI#0@0x801A4BF8:area-initializer-dispatch".into(),
            "area-party" => "BIN/ETC/GAME.EMI#0@0x801A660C,0x801A6890:party-member-in-area".into(),
            "world-marker" => "SLUS_004.22@0x8014E5A0:marker-sprite-packet".into(),
            "area-setup" => "SLUS_004.22@0x80157F98:area-setup-dispatch".into(),
            "area-switch" => "SLUS_004.22@0x801576FC:condition-and-replacement".into(),
            "area-day-fade" => {
                "BIN/WORLD04/AREA189.EMI#13@0x801F3A68,0x801F3C4C,0x801F5600:day-cycle".into()
            }
            "surface-header-colors" => "SLUS_004.22@0x80156ED4,0x80156FF8:RGB555-overlay".into(),
            "area-decoration" => {
                "SLUS_004.22@0x80155CC4,0x80155D18,0x8017F668:feature-dispatch".into()
            }
            "environment-control" => "SLUS_004.22@0x801584CC:area-control-dispatch".into(),
            "bank-image" => "SLUS_004.22@0x8014E6D0:image-records".into(),
            "palette-record" if self.parent.save_icon.is_some() => {
                format!("{}@0x801EFE68:save-header-palette-source", self.parent.id)
            }
            "palette-record" => "SLUS_004.22@0x80166C48:32-word-palette-copy".into(),
            "save-icon-frame" => format!("{}@0x801EF27C:save-header-frame-source", self.parent.id),
            "animation-program" => "SLUS_004.22@0x8014D910:program-initialization".into(),
            "animation-selection" => "SLUS_004.22@0x8014DC08:selection-triple".into(),
            "resident-group" => "SLUS_004.22@0x8014D878:relative-program-table".into(),
            "sprite-cell" => "SLUS_004.22@0x8014C6F8:five-byte-cell-parts".into(),
            "surface-word" => "SLUS_004.22@0x80154294:nonzero-cell-packed-word".into(),
            "east-wall-release" => {
                "SLUS_004.22@0x801543BC,0x801543C4,0x80154404,0x8015440C:zero-releases-wall-slot"
                    .into()
            }
            "sprite-definition" => "SLUS_004.22@0x8014DD3C:counted-draw-state-record".into(),
            "surface-coordinate" | "surface-coordinate-pair" => {
                "SLUS_004.22@0x80155560:selected-coordinate-read".into()
            }
            _ => unreachable!(),
        };
        self.records.insert(
            id.clone(),
            Record {
                id: id.clone(),
                parent: self.parent.id.clone(),
                source: self.parent.source.clone(),
                entry: self.parent.entry,
                coordinate_space: self.space,
                coordinate_source_sha256: self.source_sha256.clone(),
                offset,
                size,
                sha256: sha256_hex(bytes),
                kind: kind.into(),
                categories: self.parent.categories.clone(),
                storage: format!("{}-record", self.parent.storage),
                decode: "record-layout-verified".into(),
                pack: "parent-package-controls-edits".into(),
                evidence_status: "source-qualified".into(),
                evidence: vec![consumer],
                uses: vec![usage],
                binding: None,
                dependencies: if matches!(
                    kind,
                    "animation-program" | "sprite-cell" | "resident-group" | "bank-image"
                ) {
                    vec![Dependency {
                        kind: "palette".into(),
                        target: None,
                        status: "unresolved".into(),
                        reason: "Draw CLUT and neighboring colors".into(),
                    }]
                } else {
                    Vec::new()
                },
            },
        );
        Ok(id)
    }

    pub(crate) fn record_mut(&mut self, id: &str) -> &mut Record {
        self.records.get_mut(id).unwrap()
    }

    pub(crate) fn new(parent: &'a Resource, source: &'a [u8], space: CoordinateSpace) -> Self {
        Self {
            parent,
            source,
            space,
            source_sha256: sha256_hex(source),
            records: BTreeMap::new(),
        }
    }

    fn cells(&mut self, cells: &[cell::Cell], usage: &str) -> Result<()> {
        for cell in cells {
            self.add(
                "sprite-cell",
                cell.offset,
                1 + 5 * cell.parts.len(),
                format!("{usage}/cell@{:08x}", cell.offset),
            )?;
        }
        Ok(())
    }

    fn program(&mut self, offset: usize, end: usize, usage: String) -> Result<()> {
        let decoded = animation::decode(self.source, offset, end)?;
        let cell_table = offset + 2 + decoded.steps().len() * 2;
        let program_id = self.add(
            "animation-program",
            offset,
            cell_table - offset + decoded.cell_offsets().len() * 2,
            usage,
        )?;
        for (slot, relative) in decoded.cell_offsets().iter().enumerate() {
            let offset = cell_table + usize::from(*relative);
            let cell_id = self.id("sprite-cell", offset);
            if !self.records.contains_key(&cell_id) {
                return Err(Error::Invalid(
                    "program refers to a cell missing from its validated source".into(),
                ));
            }
            self.edge(
                &program_id,
                "cell",
                cell_id.clone(),
                format!("Relative u16 cell slot {slot}"),
            );
            self.edge(
                &cell_id,
                "animation",
                program_id.clone(),
                "Stored cell reference".into(),
            );
        }
        for alias in decoded.metadata_cells() {
            let cell_id = self.id("sprite-cell", alias.cell_offset);
            let cell = self.records.get_mut(&cell_id).ok_or_else(|| {
                Error::Invalid("metadata alias selects a missing source-bound cell".into())
            })?;
            if cell.size != 1 || self.source.get(cell.offset) != Some(&0) {
                return Err(Error::Invalid("nonempty metadata cell".into()));
            }
            cell.pack = "fixed-metadata-cell-verified".into();
            for dep in cell.dependencies.iter_mut().filter(|d| d.kind == "palette") {
                *dep = Dependency::verified(
                    "palette",
                    &self.parent.id,
                    "Zero parts. The shared program byte contributes no indexed samples even if a CLUT was selected.",
                );
            }
            cell.evidence.push(format!(
                "SLUS_004.22@0x8014DBFC:u16 lookup at byte {} stores {}. Zero part count at byte {}. Setup at 0x8014C6FC precedes the zero-part branch.",
                alias.lookup_offset, alias.relative_offset, alias.cell_offset
            ));
            self.edge(
                &program_id,
                "metadata-cell",
                cell_id.clone(),
                format!("normal operand {} resolves a zero-part metadata cell without adding a declared offset", alias.operand),
            );
            self.edge(
                &cell_id,
                "animation-metadata",
                program_id.clone(),
                "The zero count overlaps immutable program data. The consumer emits no parts."
                    .into(),
            );
            self.edge(
                &cell_id,
                "metadata-lookup",
                self.parent.id.clone(),
                format!("Immutable {} lookup bytes {}..{} store relative offset {}. Alias-bearing program steps are read-only.", self.space.label(), alias.lookup_offset, alias.lookup_offset + 2, alias.relative_offset),
            );
        }
        Ok(())
    }

    pub(crate) fn finish(self) -> Vec<Record> {
        let mut records: Vec<_> = self.records.into_values().collect();
        for record in &mut records {
            record.uses.sort();
            record.uses.dedup();
            record.dependencies.sort_by(|a, b| {
                (&a.kind, &a.target, &a.status, &a.reason)
                    .cmp(&(&b.kind, &b.target, &b.status, &b.reason))
            });
            record.dependencies.dedup();
        }
        records
    }

    pub(crate) fn edge(&mut self, from: &str, kind: &str, to: String, reason: String) {
        self.records
            .get_mut(from)
            .unwrap()
            .dependencies
            .push(Dependency {
                kind: kind.into(),
                target: Some(to),
                status: "verified".into(),
                reason,
            });
    }
}

/// The caller supplies a document decoded from the same bounded coordinate source.
pub(crate) fn sprite_records(
    parent: &Resource,
    source: &[u8],
    space: CoordinateSpace,
    document: &sprite_bank::Document,
) -> Result<Vec<Record>> {
    let mut builder = Builder::new(parent, source, space);
    for (root_index, root) in document.roots.iter().enumerate() {
        for (slot, image) in root.images.iter().enumerate() {
            builder.add(
                "bank-image",
                image.offset,
                image.consumed_bytes,
                format!("root-{root_index}/image-slot-{slot}"),
            )?;
        }
        for (slot, palette) in root.palettes.iter().enumerate() {
            let id = builder.add(
                "palette-record",
                palette.offset,
                64,
                format!("root-{root_index}/palette-slot-{slot}"),
            )?;
            if root_index == 2 && slot == 0 {
                crate::battle::observe_palette(parent, builder.record_mut(&id), palette.words)?;
            }
        }
        builder.cells(&root.cells, &format!("root-{root_index}"))?;
        for (slot, program) in root.programs.iter().enumerate() {
            builder.program(
                program.offset,
                program.end,
                format!("root-{root_index}/program-slot-{slot}"),
            )?;
        }
    }
    let mut hashes = BTreeMap::new();
    for slot in crate::field::catalog_slots(parent, source)? {
        let root = document
            .roots
            .get(slot.root)
            .ok_or_else(|| Error::Invalid("selection refers to a missing root".into()))?;
        let selected = sprite_bank::select_from(source, root, slot.selector, slot.skip_image)?;
        let id = builder.add(
            "animation-selection",
            selected.triple_offset,
            3,
            format!("root-{}/selection-{}", slot.root, slot.selector),
        )?;
        builder.edge(
            &id,
            "animation",
            builder.id("animation-program", selected.program.offset),
            "The selected root and selector must reach 0x8014DC08.".into(),
        );
        if let Some(image) = selected.image {
            builder.edge(&id, "image", builder.id("bank-image", image.offset),
                "The image-enabled view validates this table reference. Entity byte zero bit 0x02 must be clear for the consumer to use it; no upload or rendering acceptance.".into());
        }
        let root_sha256 = hashes
            .entry(slot.root)
            .or_insert_with(|| sha256_hex(&source[root.offset..root.end]))
            .clone();
        if let Some(request) = &parent.battle_request {
            let (evidence, rule) = request.palette_rule();
            let copy =
                request.casting_base(slot.root) == Some(56) && matches!(slot.selector, 56..=63);
            let palette_slots = if request.form_palette() {
                root.palettes.len()
            } else if copy {
                2
            } else {
                1
            };
            if palette_slots > root.palettes.len() {
                return Err(Error::Invalid("battle palette index outside root".into()));
            }
            let record = builder.record_mut(&id);
            record.evidence_status = "conditional".into();
            record.binding = Some(Box::new(Binding::BattleSelection {
                root: slot.root,
                root_sha256,
                selector: slot.selector,
                direction: slot.selector % 4,
                mirror_flag: slot.mirror_flag,
                palette_slots: (0..palette_slots as u8).collect(),
            }));
            record.evidence.push(evidence.into());
            let (site, condition) =
                crate::battle::selection_source(request, slot.root, slot.selector);
            record.evidence.push(site.into());
            crate::scene::link(
                record,
                "selector-domain",
                Some(parent.id.clone()),
                format!(
                    "Slot {} with stable root, {condition}. Later status calls may override this request.",
                    request.slot
                ),
            );
            for palette in root.palettes.iter().take(palette_slots) {
                let target = builder.id("palette-record", palette.offset);
                crate::scene::link(
                    builder.record_mut(&id),
                    "palette",
                    Some(target),
                    if copy {
                        format!(
                            "MAGIC064 before replacement stages palette {} at selector {}. The two white silhouettes use generated words at selector 125.",
                            usize::from(palette.offset != root.palettes[0].offset),
                            123 + usize::from(palette.offset != root.palettes[0].offset)
                        )
                    } else {
                        rule.into()
                    },
                );
            }
        } else {
            let palette = root
                .palettes
                .first()
                .ok_or_else(|| Error::Invalid("missing field root palette".into()))?;
            let palette_id = builder.id("palette-record", palette.offset);
            let (action, evidence, reason, directions) =
                crate::field::selector_domain(parent, &slot);
            let party_id = if crate::field::naming(parent) {
                (slot.root == 0).then_some(0)
            } else {
                Some(
                    crate::stream_family::request(&parent.source)
                        .ok_or_else(|| Error::Invalid("missing field party selector".into()))?
                        .selector_ids[slot.root],
                )
            };
            let record = builder.records.get_mut(&id).unwrap();
            if action == "stored" {
                record.pack = "stored-triple-preservation-verified".into();
            }
            record.binding = Some(Box::new(Binding::FieldSelection {
                root: slot.root,
                root_sha256,
                party_id,
                selector: slot.selector,
                action,
                directions,
                mirror_flag: slot.mirror_flag,
            }));
            record.evidence.push(evidence);
            record.dependencies.push(Dependency {
                kind: "palette".into(),
                target: Some(palette_id),
                status: "conditional".into(),
                reason: "GAME 0x801C1254 initializes the selected root with palette zero. Covers the first 32 colors only while the upload remains resident.".into(),
            });
            record.dependencies.push(Dependency {
                kind: "selector-domain".into(),
                target: None,
                status: "conditional".into(),
                reason,
            });
            if crate::field::observed_selection(parent, &slot) {
                if source.len() != 310136
                    || selected.triple_offset != 310043
                    || slot.image_index != 0
                    || slot.program_index != 1
                {
                    return Err(Error::Invalid(
                        "PL27A original route binding differs".into(),
                    ));
                }
                record.evidence.push(
                    "SLUS_004.22@0x8014DC14:observed-incoming-selector-5-root-2-image-enabled"
                        .into(),
                );
            }
        }
        let record = builder.record_mut(&id);
        record.evidence.sort();
        record.evidence.dedup();
        let targets = record
            .dependencies
            .iter()
            .filter(|edge| matches!(edge.kind.as_str(), "image" | "animation" | "palette"))
            .filter_map(|edge| edge.target.clone())
            .collect::<Vec<_>>();
        for target in targets {
            builder
                .records
                .get_mut(&target)
                .ok_or_else(|| Error::Invalid("missing selection target".into()))?
                .uses
                .push(id.clone());
        }
    }
    Ok(builder.finish())
}

pub(crate) fn definition_records(
    parent: &Resource,
    source: &[u8],
    document: &sprite_definition::Document,
) -> Result<Vec<Record>> {
    let mut builder = Builder::new(parent, source, CoordinateSpace::EntryPayload);
    for (slot, definition) in document.definitions.iter().enumerate() {
        builder.add(
            "sprite-definition",
            definition.offset,
            8,
            format!(
                "definition-slot-{slot}/id-{}/group-{}",
                definition.id, definition.group
            ),
        )?;
    }
    Ok(builder.finish())
}

pub(crate) fn resident_records(
    parent: &Resource,
    source: &[u8],
    document: &resident::Document,
) -> Result<Vec<Record>> {
    let mut builder = Builder::new(parent, source, CoordinateSpace::EntryPayload);
    builder.cells(&document.cells, "resident")?;
    for (group_slot, group) in document.groups.iter().enumerate() {
        let group_id = builder.add(
            "resident-group",
            group.offset,
            2 * (group.programs.len() + usize::from(group.terminal_offset.is_some())),
            format!("group-slot-{group_slot}"),
        )?;
        let table = builder.record_mut(&group_id);
        table.binding = Some(Box::new(Binding::ResidentGroup {
            program_offsets: group
                .programs
                .iter()
                .map(resident::Program::offset)
                .collect(),
        }));
        for (program_slot, program) in group.programs.iter().enumerate() {
            let usage = format!("group-{group_slot}/program-slot-{program_slot}");
            match program {
                resident::Program::Decoded(sequence) => {
                    builder.program(sequence.offset, sequence.end, usage)?
                }
                resident::Program::MenuSymbol {
                    offset,
                    cell_offset,
                    ..
                } => {
                    let id =
                        builder.add("animation-program", *offset, cell_offset - offset, usage)?;
                    let record = builder.record_mut(&id);
                    record.decode = "menu-symbol-verified".into();
                    record.evidence.push("BATTLE#15@0x800AD7E8,0x800AD8E0,0x800AD8FC:initialize group 2 selectors 19 and 18. The queue calls at 0x800AD7F0 and 0x800AD8C0 do not advance the cursor. The preserved second pair would read outside the declared table.".into());
                    let cell_id = builder.id("sprite-cell", *cell_offset);
                    builder.edge(
                        &id,
                        "cell",
                        cell_id.clone(),
                        "Static confirmation symbol, relative u16 slot 0".into(),
                    );
                    builder.edge(
                        &cell_id,
                        "animation",
                        id,
                        "Only the initial cell is selected".into(),
                    );
                }
                resident::Program::Unresolved {
                    offset,
                    end,
                    reason,
                } => {
                    let id = builder.add("animation-program", *offset, end - offset, usage)?;
                    let record = builder.records.get_mut(&id).unwrap();
                    record.decode = "unresolved-program".into();
                    record.pack = "preservation-only".into();
                    record.dependencies.push(Dependency {
                        kind: "animation-reference".into(),
                        target: None,
                        status: "unresolved".into(),
                        reason: reason.clone(),
                    });
                }
            }
            let program_id = builder.id("animation-program", program.offset());
            builder.edge(
                &group_id,
                "animation",
                program_id.clone(),
                format!("program slot {program_slot} is a u16 offset relative to this group; membership does not establish a valid runtime selector"),
            );
            builder.edge(
                &program_id,
                "resident-group",
                group_id.clone(),
                "group selector resolves this offset before the first fetch".into(),
            );
        }
    }
    let partial = document.info().unresolved_programs != 0;
    for record in builder.records.values_mut() {
        record.dependencies.push(Dependency {
            kind: "resident-base".into(),
            target: None,
            status: "unresolved".into(),
            reason: "Draw page and active upload".into(),
        });
        if partial {
            record.dependencies.push(Dependency { kind: "shared-program-impact".into(), target: None,
                status: "unresolved".into(), reason: "unresolved programs can have external RAM dependencies; physical edit bounds do not prove complete runtime use relationships".into() });
        }
    }
    Ok(builder.finish())
}

pub(crate) fn coordinate_kind(span: &area::Span) -> &'static str {
    if span.size == 8 {
        "surface-coordinate-pair"
    } else {
        "surface-coordinate"
    }
}

pub(crate) fn area_records(
    parent: &Resource,
    source: &[u8],
    document: &area::Document,
) -> Result<Vec<Record>> {
    let mut builder = Builder::new(parent, source, CoordinateSpace::EntryPayload);
    for word in &document.records {
        let placement = &word.placement;
        let view = area::resolve(source, word.word)?;
        let id = builder.add(
            "surface-word",
            word.offset,
            4,
            if let Some(feature) = &placement.feature {
                format!("feature-{:02x}@{:08x}", feature.kind, feature.offset)
            } else {
                "conditional-grid-selection".into()
            },
        )?;
        let record = builder.records.get_mut(&id).unwrap();
        record.binding = Some(Box::new(Binding::Surface {
            placement: placement.clone(),
            uv: view.uv,
            page: view.normal_page,
            alternate_page: view.alternate_page,
            clut: view.clut,
        }));
        if let Some(replacement) = &placement.replacement {
            let branch = u8::from(replacement.alternate);
            let rule = if let Some(op) = &replacement.switch {
                record.evidence = vec![
                    "SLUS_004.22@0x801576FC,0x80157818,0x801578DC:grid-and-resident-packet".into(),
                    "SLUS_004.22@0x801551E4,0x80155384,0x8015447C:trigger-and-reset".into(),
                ];
                format!(
                    "switch {:04X} at +0x{:X}, branch {branch}, part {}",
                    op.condition, op.group, op.part
                )
            } else {
                record.evidence =
                    vec!["SLUS_004.22@0x80157F98,0x80158400:conditional-grid-write".into()];
                format!("0x8014933C = {branch} during setup")
            };
            record.uses = vec![format!("cell {} {rule}", replacement.cell)];
            if let Some(target) = replacement.target {
                let base = entry_id(&parent.id, "surface-word", target);
                builder.record_mut(&base).uses.push(id.clone());
                builder.edge(
                    &id,
                    "replacement-target",
                    base.clone(),
                    "Write this shared grid word before the resident packet lookup.".into(),
                );
                builder.edge(&base, "replacement-source", id.clone(), rule);
            }
        } else if let Some(feature) = &placement.feature {
            record.evidence = vec![
                match feature.kind {
                    0 => "SLUS_004.22@0x8015617C:feature-quad",
                    0x10 => "SLUS_004.22@0x80156D9C:timed-quad",
                    0x22 => "SLUS_004.22@0x801575CC:rotating-quad",
                    0x27 => "SLUS_004.22@0x80157C94:billboard",
                    _ => unreachable!(),
                }
                .into(),
            ];
            crate::scene::tag(&mut record.categories, "object-decoration");
            if feature.kind == 0x22 || feature.period.is_some_and(|period| period > 1) {
                crate::scene::tag(&mut record.categories, "animated-environment");
            }
        } else if !placement.south_walls.is_empty() || !placement.east_walls.is_empty() {
            record.evidence.push(
                "SLUS_004.22@0x801534B4,0x80154390,0x801543E4:signed-height-neighbors".into(),
            );
        }
        if let Some(span) = view.coordinate_read {
            let kind = coordinate_kind(&span);
            let coordinates = builder.add(kind, span.offset, span.size, id.clone())?;
            builder.edge(
                &id,
                "surface-coordinates",
                coordinates,
                "Shared coordinate span in surface.json".into(),
            );
        }
    }
    for (&offset, cells) in &document.east_wall_releases {
        let id = builder.add(
            "east-wall-release",
            offset,
            4,
            "zero skips east-wall draw".into(),
        )?;
        let surface = builder.id("surface-word", offset);
        let owner = if let Some(shared) = builder.records.get_mut(&surface) {
            shared.pack = "fixed-east-wall-release-verified".into();
            shared
                .evidence
                .push("SLUS_004.22@0x80154390,0x801543C4:shared-draw-and-east-wall-release".into());
            &surface
        } else {
            &parent.id
        };
        let release = builder.record_mut(&id);
        release.binding = Some(Box::new(Binding::EastWallRelease {
            cells: cells.clone(),
        }));
        release.pack = "fixed-east-wall-release-verified".into();
        release.dependencies.push(Dependency::verified("east-wall-release",owner,
            "After the floor and any south wall, a zero word calls 0x80154664 and clears +0x46. No east-wall packet reads the texture or CLUT. Preserve the zero even when another cell draws from this word."));
    }
    crate::environment::controls(&mut builder, source)?;
    crate::decoration::records(&mut builder, source, document)?;
    Ok(builder.finish())
}

pub(crate) fn save_icon_records(
    parent: &Resource,
    source: &[u8],
    info: &save_icon::Info,
) -> Result<Vec<Record>> {
    let mut builder = Builder::new(parent, source, CoordinateSpace::EntryPayload);
    let palette = builder.add(
        "palette-record",
        info.palette_offset,
        32,
        "save-header/palette".into(),
    )?;
    for (slot, offset) in info.frame_offsets.iter().copied().enumerate() {
        let frame = builder.add(
            "save-icon-frame",
            offset,
            128,
            format!("save-header/frame-{slot}"),
        )?;
        builder.edge(&frame, "palette", palette.clone(), "the original producer copies this index plane and the shared 16-word palette into the same SC header".into());
        builder.edge(
            &palette,
            "frame",
            frame.clone(),
            format!("original save-header frame {slot} uses this palette"),
        );
        builder
            .records
            .get_mut(&palette)
            .unwrap()
            .uses
            .push(format!("save-header/frame-{slot}"));
    }
    for record in builder.records.values_mut() {
        let frame = info
            .frame_offsets
            .iter()
            .position(|&offset| offset == record.offset);
        record.binding = Some(Box::new(Binding::SaveHeader {
            mode: 0x13,
            header_offset: frame.map_or(0x60, |slot| 0x80 + slot * 128),
            frame: frame.map(|i| i as u8),
        }));
        record
            .evidence
            .push("BIN/ETC/SHOP.EMI#0@0x801D69FC,0x801D6A08:block-count-1-mode-0x13".into());
        record.dependencies.push(Dependency {
            kind: "save-header-consumer".into(),
            target: None,
            status: "unresolved".into(),
            reason:
                "The US overlay and card owner determine whether this copy supplies the header."
                    .into(),
        });
    }
    Ok(builder.finish())
}
