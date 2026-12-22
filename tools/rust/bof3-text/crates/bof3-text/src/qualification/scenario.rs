mod area;
mod auxiliary;
mod credits;
mod data;
mod effects;
mod fields;
mod game;
mod layout;
mod market;
mod native;
mod scenes;

use std::ops::Range;

use bof3_textures::ranges::NontextRange;

use crate::models::Entry;

use self::layout::Owner;

const AREA: u32 = 0x801f_2c00;
const SCENARIO: u32 = 0x801f_6c00;
const EFFECT: u32 = 0x801e_ec00;
const GAME: u32 = crate::game::LOAD;

#[derive(Clone, Copy, PartialEq, Eq)]
enum Role {
    Unknown,
    Check,
    Code,
    Callback,
    Descriptor,
    EffectSlots,
    Directory,
    Event,
    Motion,
    Formation,
    Transition,
    Trigger,
    CrossScene,
    Mesh,
    Vector,
    Spawn,
    NameMetadata,
    Inventory,
    Growth,
    OverlayDispatch,
    ScriptWidths,
    Alignment,
    Numeric,
    StoredNumeric,
    Workspace,
    StoredMotion,
    StoredMesh,
    StoredExit,
    StoredConditions,
    CaptionLayout,
    Atlas,
    StoredLiteral,
    Protocol,
    TimHeader,
    CommunityDispatch,
    CommunityMetrics,
    StoredSelectors,
    ReservedTail,
    SceneGate,
    SceneActor,
    Credits,
    Market,
    MarketHud,
    CopiedPair,
    StoredActor,
    Projection,
    ActionGroups,
    TileGroups,
    FieldPattern,
    ActorSets,
    FieldSelectors,
    FieldTiles,
}

impl Role {
    fn evidence(self) -> &'static str {
        match self {
            Self::Unknown => "",
            Self::Check => {
                "US raw overlay check word, TOC +8 and first staged word compared by SLUS 0x801623D8..0x801623E8"
            }
            Self::Code => {
                "US overlay MIPS section, checked instruction forms, direct edges, indirect loads, switch targets, returns and delay words. See scenario.md for the per-image dispatch directories"
            }
            Self::Callback => {
                "US overlay local callback or switch table, aligned instruction targets in this image and indexed loader, dispatch or copied table reference"
            }
            Self::Descriptor => {
                "US area directory 0x8017F974 and selected 0x44-byte descriptor, local references and packed settings read by GAME 0x8019FBE8..0x8019FDB8 and field consumers"
            }
            Self::EffectSlots => {
                "US battle effect numeric work pool, checked local base, record stride, loop bound and zero initial state. BATTLE entry 15 loader 0x800AE220 and callback 0x800ADFF4"
            }
            Self::Directory => {
                "US area descriptor event, movement, formation or transition directory with checked local record pointers. GAME 0x801A1804, 0x801A1408, 0x801BE1E8, 0x801A0180"
            }
            Self::Event => {
                "US area actor records and conditional commands, GAME 0x801A3F3C and 0x801A4BF8, nibble widths at 0x801C8444, FF end and word alignment"
            }
            Self::Motion => {
                "US area motion commands, GAME 0x801A8D38 dispatch and 0x801AC8F0 label scan, local cursor advances and word alignment"
            }
            Self::Formation => {
                "US area group header, member selectors and optional action, GAME 0x801BE1E8..0x801BE510"
            }
            Self::Transition => {
                "US area transition gates, conditional targets and counts, GAME 0x801A007C..0x801A01B0, 12 and 10 byte records"
            }
            Self::Trigger => {
                "US area field triggers, GAME 0x801B5C6C, descriptor +0x2C records and +0x31 final index"
            }
            Self::Mesh => {
                "US area mesh directory and local quad spans. GAME 0x8019CC10..0x8019CC20, SLUS 0x8015ACD0 binds the pointer, 0x8015AF10..0x8015B23C reads palette, vertices, normal and UV pairs with stride 40"
            }
            Self::Vector => {
                "US area vectors selected by descriptor +0x0C. GAME 0x801AC26C..0x801AC2E0 scales by six and reads three halfwords into the projection input"
            }
            Self::Spawn => {
                "US area position pairs and weighted selectors. Local mask, indexed loads, and call to SLUS 0x8017E3D4"
            }
            Self::CrossScene => {
                "US AREA075 or AREA086 movement callbacks at descriptor +0x3C, GAME 0x801A9310 dispatch to SCENA10 0x801FD734 and 0x801FD814"
            }
            Self::NameMetadata => {
                "US GAME numeric attributes after the fixed 12-byte name, record stride selected by SLUS 0x80165D48 and the GAME name directories"
            }
            Self::Inventory => {
                "US GAME shop stock. SHOP entry 0 0x801D0FD4..0x801D0FF4 forms index times 23 plus 0x801CA28C. Count and eleven category and identifier pairs"
            }
            Self::Growth => {
                "US GAME level tables. Character index times 99 and level times eight in GAME 0x801ADDF0..0x801ADE50 and 0x801ADE88 onward"
            }
            Self::OverlayDispatch => {
                "US GAME area and overlay dispatch selectors and aligned callback or directory addresses. See scenario.md for indexed loads, delays and target sections"
            }
            Self::ScriptWidths => {
                "US GAME actor and motion instruction widths used at 0x801A4D34 and 0x801AC994"
            }
            Self::Alignment => {
                "US linker alignment or reserved end cell between verified overlay records, see scenario.md for field-specific bounds"
            }
            Self::Numeric => {
                "US indexed numeric records, validated MIPS base and field access, record width, count and bounds. See scenario.md for consumers and element formats"
            }
            Self::StoredNumeric => {
                "US stored numerical records with checked field patterns but no direct selector identified. See scenario.md for the per-image bounds"
            }
            Self::Workspace => {
                "US overlay numeric state accessed through the checked base, work object stride and indexed fields. See scenario.md"
            }
            Self::StoredMotion => {
                "US adjacent movement program or formation record in the same storage format as the referenced group, without a separate pointer"
            }
            Self::StoredMesh => {
                "US adjacent stored object quad with checked 40-byte layout matching a referenced record, outside the selected count"
            }
            Self::CaptionLayout => {
                "US MAGIC003 layout widths and ordinal padding for 13-byte glyph records read at 0x801F01EC and 0x801F023C"
            }
            Self::Atlas => {
                "US effect packet UV coordinates, 12-pixel grid and original texture selector. MAGIC060 0x801EFD54, MAGIC080 and MAGIC112 0x801EEDBC and 0x801EEF84"
            }
            Self::StoredLiteral => {
                "US MAGIC060 unused GET literal at 0x801F0B84. No pointer or instruction operand in this overlay, preceding POINT ends at its own NUL and the next glyph source is 0x801F0B88"
            }
            Self::Protocol => {
                "US memory card device, wildcard and product code constants copied or matched by the save overlay 0x801EF218, 0x801EFA98 and 0x801EFD54"
            }
            Self::TimHeader => {
                "US memory card icon TIM structure, CLUT and image bounds, 16-color shared palette and three 16 by 16 pixel frames at 0x801EFE94, 0x801EFF54 and 0x801F0014"
            }
            Self::CommunityDispatch => {
                "US COMMU00 task tables with local and external callbacks into COMMU01 through COMMU05. See scenario.md for the overlay-specific entries"
            }
            Self::CommunityMetrics => {
                "US COMMU00 four 0..5 attributes following five name bytes, stride nine. Indexed at 0x801EF194, 0x801F033C, 0x801EF5D8 and 0x801EF2B0"
            }
            Self::StoredSelectors => {
                "US COMMU00 stored bounded selector sequences beside the indexed numeric tables. No direct reference in the community overlays"
            }
            Self::ReservedTail => {
                "US SCENA05 unreferenced terminal storage, eighteen cleared words after the final five-slot directory at 0x801FD6A8. No active reader assigned"
            }
            Self::SceneGate => {
                "US scene five-byte gate records and alignment, GAME 0x801A7AD8, count in JAL delay slot and checked gate extents"
            }
            Self::SceneActor => {
                "US scene fixed actor records. Type and stride agree with the GAME 0x801C8444 widths and direct calls to 0x801A4D54, 0x801A65A0 or 0x801A7330"
            }
            Self::Credits => {
                "US SCENA17 credit formatting, row terminators, glyph widths and scroll directory. 0x801F927C..0x801F9348 reads commands, 0x801F938C..0x801F9470 scans sixteen slots"
            }
            Self::Market => {
                "US field trading tables. GAME 0x801C7F5C selects the area routines and location table, local halfword item searches and byte stock selectors bound each row"
            }
            Self::MarketHud => {
                "US trade display. Four indexed LBU operations fill width, height and UV fields of the packet from 22 tiles. Six one-bit input masks and tile indices follow"
            }
            Self::CopiedPair => {
                "US AREA041 two unreferenced bytes after the callback table. They repeat bytes one and two of the 0x801F42D0 record read at 0x801F2C88"
            }
            Self::StoredActor => {
                "US AREA052 stored pair of 17-byte class-zero actor records following the descriptor. Same GAME 0x801A4D54 format as the referenced group, no direct address operand"
            }
            Self::Projection => {
                "US AREA077 descriptor +0x38. GAME 0x8019FC68..0x8019FCC8 loads the fixed-point matrix through SLUS 0x80179038 and copies the two words at +32"
            }
            Self::ActionGroups => {
                "US three-group action directories. AREA075 pointer and count pairs at 0x801F4214 and 0x801F41CC or AREA174 pointers to sixteen-byte records at 0x801F48A8"
            }
            Self::TileGroups => {
                "US AREA086 and AREA112 tile commands. Checked start and stop byte pairs, indexed triples, eight-byte map and tile rows and address operands in each overlay"
            }
            Self::FieldPattern => {
                "US AREA085, AREA174 and AREA198 repeated local pointers to coordinate records with an FF terminator and count, registered by GAME 0x80196CF0"
            }
            Self::ActorSets => {
                "US AREA191 and AREA192 three-entry selector directory. Six 17-byte classes per group, GAME 0x801A4D54 and local loop and pointer checks"
            }
            Self::FieldSelectors => {
                "US field four-way byte selectors, parallel halfword identifiers passed to SLUS 0x80150224, checked JAL, delay word and loop bound"
            }
            Self::FieldTiles => {
                "US AREA173 map coordinates, four triples per entry and tile words in 20-byte rows. Three start and stop pairs checked against indexed loads"
            }
            Self::StoredExit => {
                "US stored area transition record adjoining the indexed gates, repeated in the original field files, outside the selected count"
            }
            Self::StoredConditions => {
                "US AREA000 inactive alternative transition records. No selected 0xFFFF gate. Their nominal condition counts exceed the two repeated 12-byte allocations"
            }
        }
    }
}

struct Image<'a> {
    data: &'a [u8],
    base: u32,
    code: Range<usize>,
    roles: Vec<Role>,
}

impl Image<'_> {
    fn word(&self, at: usize) -> Option<u32> {
        Some(u32::from_le_bytes(
            self.data.get(at..)?.first_chunk().copied()?,
        ))
    }

    fn relative(&self, address: u32) -> Option<usize> {
        let offset = address.checked_sub(self.base)? as usize;
        (offset < self.data.len()).then_some(offset)
    }

    fn pointer(&self, at: usize) -> Option<usize> {
        self.relative(self.word(at)?)
    }

    fn callback(&self, at: usize) -> Option<usize> {
        self.pointer(at)
            .filter(|target| target.is_multiple_of(4) && self.code.contains(target))
    }

    fn mark(&mut self, range: Range<usize>, role: Role) -> Option<()> {
        let cells = self.roles.get_mut(range)?;
        if cells
            .iter()
            .any(|&cell| cell != Role::Unknown && cell != role)
        {
            return None;
        }
        cells.fill(role);
        Some(())
    }

    fn ranges(self) -> Vec<NontextRange> {
        let mut offset = 0;
        let mut ranges = Vec::new();
        for cells in self.roles.chunk_by(|a, b| a == b) {
            let role = cells[0];
            if role != Role::Unknown {
                ranges.push(NontextRange {
                    offset,
                    length: cells.len(),
                    evidence: role.evidence(),
                });
            }
            offset += cells.len();
        }
        ranges
    }

    fn table(&mut self, start: usize) -> Option<()> {
        self.callback(start)?;
        let mut end = start + 4;
        while self.callback(end).is_some() {
            end += 4;
        }
        self.mark(start..end, Role::Callback)
    }
}

fn classify(entry: Entry, data: &[u8]) -> Option<Vec<NontextRange>> {
    if entry.transfer_mode != 0 || data.len() != entry.size as usize {
        return None;
    }
    if entry.ram_ptr == GAME {
        return game::classify(entry, data);
    }
    let layout = layout::lookup(entry)?;
    let mut image = Image {
        data,
        base: entry.ram_ptr,
        code: layout.code.clone(),
        roles: vec![Role::Unknown; data.len()],
    };
    if image.word(0)? != entry.check_word {
        return None;
    }
    image.mark(0..4, Role::Check)?;
    image.native()?;
    image.prefix_ends()?;
    match layout.owner {
        Owner::Area(descriptor) => {
            let number = (entry.check_word - 0x34) as usize;
            image.area(descriptor)?;
            if let Some(market) = market::market(number) {
                market.check(&mut image, number, descriptor)?;
            } else {
                image.field_tables(number)?;
            }
        }
        Owner::Scenario(tables) => {
            for &at in tables {
                image.table(at)?;
            }
            image.scene_data(entry.check_word - 0x105, *tables.first()?)?;
        }
        Owner::Battle { entries, pool } => {
            if !entries
                .iter()
                .all(|at| image.code.contains(at) && at.is_multiple_of(4))
            {
                return None;
            }
            if let Some(pool) = pool {
                image.effect_slots(pool)?;
            }
            image.effect_data(entry.check_word)?;
        }
        Owner::Auxiliary => image.auxiliary(entry.check_word)?,
    }
    Some(image.ranges())
}

pub(super) fn nontext(entry: Entry, data: &[u8]) -> Vec<NontextRange> {
    classify(entry, data).unwrap_or_default()
}

#[cfg(test)]
mod tests;
