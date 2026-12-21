use std::collections::{BTreeMap, BTreeSet};

use serde::{Deserialize, Serialize};

use crate::{
    Error, Result,
    catalog::record::{Binding, Record},
    catalog::{Dependency, Resource},
    readers::combat::{
        scene::tag,
        sprite_bank::{self, SelectionEdit},
        stream_family::{self, PartyRecord},
    },
    targets::sources,
};

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Request {
    pub slot: u16,
    pub lba: u32,
    pub route: Route,
    pub roots: Vec<std::ops::Range<u32>>,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(tag = "kind", rename_all = "kebab-case", deny_unknown_fields)]
pub enum Route {
    Party {
        hint: u8,
        side: u8,
        transformed: bool,
        roots: [PartyRecord; 3],
    },
    Rei {
        transformed: bool,
        side: u8,
        nonzero_root: bool,
    },
    Transformation {
        forms: Vec<u8>,
        sides: Vec<u8>,
        hints: Option<Vec<u8>>,
    },
}

const EXTRA_BANKS: [(&str, u32); 83] = [
    ("BRTD247", 0xd6cb),
    ("BRTD457", 0xd75b),
    ("BRTD467", 0xd7eb),
    ("BRTD478", 0xd868),
    ("BRTU247", 0xd8f4),
    ("BRTU457", 0xd980),
    ("BRTU467", 0xda0f),
    ("BRTU478", 0xda88),
    ("CRYUD00", 0xdb13),
    ("CRYUD01", 0xdb5d),
    ("CRYUU00", 0xdba8),
    ("CRYUU01", 0xdbf2),
    ("DRG00_00", 0xdc3d),
    ("DRG00_01", 0xdc67),
    ("DRG00_02", 0xdc91),
    ("DRG00_03", 0xdcbb),
    ("DRG00_04", 0xdce5),
    ("DRG01_00", 0xdd0f),
    ("DRG01_01", 0xdd36),
    ("DRG01_02", 0xdd5d),
    ("DRG01_03", 0xdd84),
    ("DRG01_04", 0xddab),
    ("DRG02_00", 0xddd2),
    ("DRG02_01", 0xde00),
    ("DRG02_02", 0xde2e),
    ("DRG02_03", 0xde5c),
    ("DRG02_04", 0xde8a),
    ("DRG03_00", 0xdeb8),
    ("DRG03_01", 0xdef2),
    ("DRG03_02", 0xdf2c),
    ("DRG03_03", 0xdf66),
    ("DRG03_04", 0xdfa0),
    ("DRG04_00", 0xdfda),
    ("DRG05_00", 0xe080),
    ("DRG05_01", 0xe0b6),
    ("DRG05_02", 0xe0ec),
    ("DRG05_03", 0xe122),
    ("DRG05_04", 0xe158),
    ("DRG06_00", 0xe18e),
    ("DRG07_00", 0xe211),
    ("DRG07_01", 0xe239),
    ("DRG07_02", 0xe261),
    ("DRG07_03", 0xe289),
    ("DRG07_04", 0xe2b1),
    ("DRG08_00", 0xe2d9),
    ("DRG08_01", 0xe30d),
    ("DRG08_02", 0xe341),
    ("DRG08_03", 0xe375),
    ("DRG08_04", 0xe3a9),
    ("PAPYD00", 0xe3dd),
    ("PAPYD01", 0xe3f3),
    ("PAPYD02", 0xe409),
    ("PAPYD03", 0xe41f),
    ("PAPYD04", 0xe435),
    ("PAPYU00", 0xe44b),
    ("PAPYU01", 0xe464),
    ("PAPYU02", 0xe47d),
    ("PAPYU03", 0xe496),
    ("PAPYU04", 0xe4af),
    ("REID00", 0xe4c8),
    ("REID01", 0xe511),
    ("REIU00", 0xe55a),
    ("REIU01", 0xe5a3),
    ("RTD00", 0xe5ec),
    ("RTD01", 0xe62f),
    ("RTU00", 0xe672),
    ("RTU01", 0xe6b5),
    ("RYUD00", 0xe6f8),
    ("RYUD01", 0xe742),
    ("RYUD02", 0xe78c),
    ("RYUD03", 0xe7d6),
    ("RYUD10", 0xe820),
    ("RYUD11", 0xe852),
    ("RYUD12", 0xe884),
    ("RYUD13", 0xe8b6),
    ("RYUU00", 0xe8e8),
    ("RYUU01", 0xe932),
    ("RYUU02", 0xe97c),
    ("RYUU03", 0xe9c6),
    ("RYUU10", 0xea10),
    ("RYUU11", 0xea41),
    ("RYUU12", 0xea72),
    ("RYUU13", 0xeaa3),
];

fn party(hint: u8, side: u8, transformed: bool) -> Route {
    let ids = stream_family::SELECTORS[usize::from(hint)];
    let roots = std::array::from_fn(|index| {
        let mut party = stream_family::party_record(index, ids);
        if party.selector_id == 4 && transformed {
            party.visual_variant = "transformed".into();
        }
        party
    });
    Route::Party {
        hint,
        side,
        transformed,
        roots,
    }
}

fn form_route(slot: u16) -> Option<(Route, u32)> {
    let (first, forms, sides): (u16, &[u8], &[u8]) = match slot {
        521..=522 => (521, &[25], &[0]),
        523..=524 => (523, &[25], &[1]),
        525..=529 => (525, &[1, 5], &[0, 1]),
        530..=534 => (530, &[14], &[0, 1]),
        535..=539 => (535, &[21, 22], &[0, 1]),
        540..=544 => (540, &[15, 16], &[0, 1]),
        545 => (545, &[11], &[0, 1]),
        546..=550 => (546, &[17, 18], &[0, 1]),
        551 => (551, &[3, 13], &[0, 1]),
        552..=556 => (552, &[2, 12], &[0, 1]),
        557..=561 => (557, &[23, 24], &[0, 1]),
        562..=566 => (562, &[0, 6, 9], &[0]),
        567..=571 => (567, &[0, 6, 9], &[1]),
        580..=583 => (580, &[25], &[0]),
        584..=587 => (584, &[4, 7, 8], &[0]),
        588..=591 => (588, &[25], &[1]),
        592..=595 => (592, &[4, 7, 8], &[1]),
        _ => return None,
    };
    let index = usize::from(slot - first);
    let hints: &[u8] = match first {
        545 | 551 => &[],
        521 | 523 => [&[0, 1, 2, 3, 4, 6][..], &[5]][index],
        580 | 588 => [&[7, 8, 9][..], &[10, 11], &[13, 14, 16], &[15, 17, 18]][index],
        584 | 592 => [
            &[0, 1, 2, 3, 4, 6, 7, 8, 9][..],
            &[5, 10, 11],
            &[13, 14, 16],
            &[15, 17, 18],
        ][index],
        _ => [
            &[0, 1, 2, 3, 4, 5, 6][..],
            &[7, 8, 9],
            &[10, 11],
            &[13, 14, 16],
            &[15, 17, 18],
        ][index],
    };
    let offset = match first {
        521 | 523 => 0x3b80c,
        580..=592 => [0x7a80c, 0x5f80c, 0x7180c, 0x5680c][index],
        _ => [0x3b80c, 0x7a80c, 0x5f80c, 0x7180c, 0x5680c][index],
    };
    Some((
        Route::Transformation {
            forms: forms.to_vec(),
            sides: sides.to_vec(),
            hints: (!hints.is_empty()).then(|| hints.to_vec()),
        },
        0x8000_0000 + offset,
    ))
}

pub(crate) fn request(resource: &Resource, document: &sprite_bank::Document) -> Option<Request> {
    let name = resource
        .source
        .strip_prefix("BIN/BPLCHAR/")?
        .strip_suffix(".EMI")?;
    let roots = document.roots.len();
    let base = resource.load_argument?;
    let ranges = document
        .roots
        .iter()
        .map(|r| base + r.offset as u32..base + r.end as u32)
        .collect();
    if let Some(req) = stream_family::request(&resource.source) {
        return (roots == 3 && resource.load_argument == Some(0x8003_b800)).then(|| Request {
            slot: req.slot,
            lba: req.lba,
            route: party(req.index, req.family - 1, false),
            roots: ranges,
        });
    }
    let index = EXTRA_BANKS.iter().position(|&(stem, _)| stem == name)?;
    let slot = 513 + index as u16;
    let (route, address) = match slot {
        513..=520 => (
            party([7, 13, 14, 15][index % 4], (index / 4) as u8, true),
            0x8003_b800,
        ),
        572..=579 => (
            Route::Rei {
                transformed: slot >= 576,
                side: ((slot - 572) % 4 / 2) as u8,
                nonzero_root: slot % 2 == 1,
            },
            if slot % 2 == 1 {
                0x8005_f80c
            } else {
                0x8003_b80c
            },
        ),
        _ => form_route(slot)?,
    };
    (resource.load_argument == Some(address) && roots == if slot <= 520 { 3 } else { 1 }).then_some(
        Request {
            slot,
            lba: EXTRA_BANKS[index].1,
            roots: ranges,
            route,
        },
    )
}

impl Request {
    pub(crate) fn palette_rule(&self) -> (&'static str, &'static str) {
        match self.slot {
            576..=579 => (
                "BIN/BMAGIC/MAGIC064.EMI#3@0x801EF4A0,0x801EF4E0",
                "MAGIC064 selects the facing byte and stages palette zero.",
            ),
            572..=575 => (
                "BIN/BATTLE/BATTLE.EMI#3@0x801E7698,0x801E76E4",
                "Rei restoration selects facing plus four and stages palette zero.",
            ),
            545 | 551 => (
                "BIN/BMAGIC/MAGIC151.EMI#3@0x801EF8A4,0x801EF8F8",
                "The form uses the first table word regardless of the party hint. Palette byte 0x801463B9 selects the slot and the selector is facing plus four.",
            ),
            525..=571 | 584..=587 | 592..=595 => (
                "BIN/BMAGIC/MAGIC151.EMI#3@0x801EF218,0x801EF268",
                "Form palette byte 0x801463B9 must select the indicated slot. MAGIC151 selects facing plus four.",
            ),
            _ => (
                "BIN/BATTLE/BATTLE.EMI#3@0x801E8414,0x801E8438,0x801E8C54,0x801E8C78",
                "Battle initialization selects facing plus four and stages palette zero.",
            ),
        }
    }

    pub(crate) fn staged_form(&self, actor: u8, palette: usize) -> bool {
        match self.slot {
            521..=524 | 530..=534 => actor < 3 && palette == 0,
            551 => actor == 0 && palette < 8,
            _ => false,
        }
    }

    pub(crate) fn form_palette(&self) -> bool {
        matches!(&self.route, Route::Transformation {forms,..} if forms != &[25])
    }

    pub(crate) fn casting_base(&self, root: usize) -> Option<u8> {
        match &self.route {
            Route::Party {
                roots, transformed, ..
            } => match roots.get(root)?.selector_id {
                0 | 7 => Some(60),
                4 if !transformed => Some(56),
                _ => None,
            },
            Route::Transformation { forms, .. } if forms == &[25] => Some(60),
            Route::Rei {
                transformed: false, ..
            } => Some(56),
            _ => None,
        }
    }
}

pub(crate) fn whelp(resource: &Resource) -> bool {
    resource.source == "BIN/BPLCHAR/BPLD27A.EMI" && resource.entry == Some(7)
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct DisplayPalette {
    pub offset: usize,
    pub clut: u16,
    pub words: [u16; 32],
}

fn stored(document: &sprite_bank::Document) -> Result<&sprite_bank::Palette> {
    document
        .roots
        .get(2)
        .and_then(|r| r.palettes.first())
        .filter(|p| p.offset == 0x412f0)
        .ok_or_else(|| Error::Invalid("missing Whelp root 2 palette 0".into()))
}

impl DisplayPalette {
    pub fn project(document: &sprite_bank::Document) -> Result<Self> {
        let p = stored(document)?;
        let mut words = p.words;
        let clut = whelp_clut(&mut words)?;
        Ok(Self {
            offset: p.offset,
            clut,
            words,
        })
    }

    pub fn merge(
        &self,
        baseline: &sprite_bank::Document,
        edited: &mut sprite_bank::Document,
    ) -> Result<()> {
        let before = Self::project(baseline)?;
        if self.offset != before.offset || self.clut != before.clut {
            return Err(Error::Invalid(
                "display palette source or CLUT differs".into(),
            ));
        }
        let original = &stored(baseline)?.words;
        let mut next = stored(edited)?.words;
        for (i, &word) in self.words.iter().enumerate() {
            if word == before.words[i] {
                continue;
            }
            let desired = if i == 0 {
                word
            } else {
                if word & 0x8000 == 0 {
                    return Err(Error::Invalid(format!(
                        "display palette word {i} must have STP set"
                    )));
                }
                (word & 0x7fff) | (original[i] & 0x8000)
            };
            if next[i] != original[i] && next[i] != desired {
                return Err(Error::Conflict(format!(
                    "root 2 palette 0 at decoded offset {:#x}, word {i}",
                    self.offset
                )));
            }
            next[i] = desired;
        }
        edited.roots[2].palettes[0].words = next;
        Ok(())
    }
}

fn whelp_clut(words: &mut [u16; 32]) -> Result<u16> {
    let clut = crate::codecs::palette::Clut::entity(2, 120, 0)?;
    mark_palette_high_bits(words);
    clut.address()
}

pub(crate) fn mark_palette_high_bits(words: &mut [u16; 32]) {
    for word in &mut words[1..] {
        *word = crate::codecs::palette::with_stp(*word, true);
    }
}

pub(crate) fn observe_palette(
    parent: &Resource,
    record: &mut Record,
    mut words: [u16; 32],
) -> Result<()> {
    if !whelp(parent) {
        return Ok(());
    }
    const DISPLAYED: &str = "a92165b5f02529449e941a1fd7c139e1300986aa6c522bb0a545c78c3be8e328";
    let clut = whelp_clut(&mut words)?;
    if record.offset != 0x412f0
        || record.sha256 != "2ab13047beebc3615b3d706706a669c73aeb8f69b3d543130ac1eebdbafdb92f"
        || crate::digest::sha256_hex(words.map(u16::to_le_bytes).as_flattened()) != DISPLAYED
    {
        return Err(Error::Invalid(
            "battle Whelp palette differs from its observed source".into(),
        ));
    }
    record.binding = Some(Box::new(Binding::CapturedPalette {
        mission: "US mine battle, frame 2300. Whelp at 0x80145E90, root 0x8007A80C, palette 0, packets at 0x80020C18 and 0x80029C18.".into(),
        state_sha256: "dad28c64cbaba8562debd1addeede0cc88e6bdb8d5fa9a9f37e3721239b6300e".into(),
        vram_sha256: "e8f74404a34e08a5d1d3a12f13e8b2c20285faa247ab0af98d06b40f18e7bbcf".into(),
        clut,
        words,
        words_sha256: DISPLAYED.into(),
    }));
    record
        .evidence
        .push("0x80035600:source-words,0x80039600:staged-words,VRAM(0,495):32-words".into());
    for (consumer, reason) in [
        (
            "BIN/BATTLE/BATTLE.EMI#entry-003",
            "0x801E76E4, 0x801E8438 and 0x801E8C78 copy palette zero before marking the active party CLUT. 0x801D1704 marks active records.",
        ),
        (
            "BIN/ETC/GAME.EMI#entry-000",
            "0x80196B9C uses mode 2, selector 120 and +0x24 mask 4 clear. It sets STP on words 1 through 31 of staged row 15. Word zero passes through.",
        ),
        (
            "SLUS_004.22#file",
            "0x80166C48 copies 32 words to 0x80035600 and 0x80039600 for slot zero. Dirty upload 0x8014E22C precedes DrawOTag. CLUT 0x7BC0 applies until another write.",
        ),
    ] {
        record.dependencies.push(Dependency {
            kind: "display-palette".into(),
            target: Some(format!("{}:{consumer}", sources::RELEASE)),
            status: "unresolved".into(),
            reason: reason.into(),
        });
    }
    Ok(())
}

pub(crate) fn selections(decoded: &[u8], request: &Request) -> Result<Vec<SelectionEdit>> {
    let document = sprite_bank::decode(decoded)?;
    if request.roots.len() != document.roots.len() {
        return Err(Error::Invalid("wrong battle root count".into()));
    }
    let mut edits = Vec::new();
    for (root, row) in document.roots.iter().enumerate() {
        let end = sprite_bank::selection_end(decoded, row)?;
        let size = end - row.selection_offset;
        if end == row.end && !matches!(size, 144 | 168 | 192)
            || end != row.end && decoded[end + 1..row.end].iter().any(|&b| b != 0)
        {
            return Err(Error::Invalid(format!(
                "invalid battle selector extent at slot {} root {root}",
                request.slot
            )));
        }
        for selector in 0..(size / 3) as u8 {
            let selected = sprite_bank::select_from(decoded, row, selector, false)?;
            if selected.mirror_flag > 1 {
                return Err(Error::Invalid("invalid battle selection mirror".into()));
            }
            edits.push(SelectionEdit {
                root,
                selector,
                skip_image: false,
                image_index: selected.image_index,
                program_index: selected.program_index,
                mirror_flag: selected.mirror_flag,
            });
        }
    }
    Ok(edits)
}

pub(crate) fn selection_source(
    request: &Request,
    root: usize,
    selector: u8,
) -> (&'static str, &'static str) {
    match (selector & !3, request.casting_base(root)) {
        (56 | 60, Some(56)) => (
            "MAGIC064 0x801EEDC4,0x801EFAF0,0x801EFCB0,0x801EFE28,0x801EFFD4,0x801F0CD0",
            "Rei and the four temporary entities use facing plus 56 or 60 before replacement. The copies use selectors 123, 124 and 125 for root palettes 0, 1 and the generated white mask.",
        ),
        (60, Some(60)) => (
            "MAGIC151 0x801EEEF0",
            "Ryu uses facing plus 60 before replacement.",
        ),
        (0, _) if matches!(request.slot, 576..=579) => (
            "MAGIC064 0x801EF4A0",
            "Rei uses the facing byte after the transfer completes.",
        ),
        (4, _) => (
            "BATTLE 0x801E8414,0x801E8C54 and MAGIC131 0x801EF508",
            "Initial pose or restore uses facing plus four.",
        ),
        (12, _) => ("BATTLE 0x801DF9E4", "Facing plus 12 when this action runs."),
        (16, _) => ("BATTLE 0x801DF3A0", "Facing plus 16 when this action runs."),
        (24, _) => ("MAGIC131 0x801EF544", "Restore with status mask 0x2080."),
        (28, _) => (
            "MAGIC131 0x801EF5B4 and BATL_OVR 0x801EECD8, 0x801EED70, 0x801EEE00",
            "Final restore override when 0x801DB524 returns nonzero or party defeat after the fade. Equal actions retain their current frame.",
        ),
        (36, _) => ("BATTLE 0x801E1D4C", "Facing plus 36 when this action runs."),
        (44, _) => ("BATTLE 0x801E182C", "Facing plus 44 when this action runs."),
        (48, _) => (
            "MAGIC131 0x801EF580",
            "Restore with status mask 0x0800 and an installed row covering this selector.",
        ),
        (56 | 60 | 64 | 68 | 80, _)
            if matches!(request.slot, 576..=579)
                || matches!(&request.route,Route::Party{transformed:true,roots,..} if roots[root].selector_id==4) =>
        {
            (
                "BATTLE 0x800A85D0,0x800A8644,0x800A8798,0x800A89D8,0x800A8CE4",
                "Facing plus the action block on the transformed root.",
            )
        }
        _ => (
            "BATTLE 0x800ADB24,0x800ADC5C,0x800AEFDC",
            "Stored triple. The action byte must select this row, directly or as base plus facing. A 255 action skips selection.",
        ),
    }
}
const STRIKE_PALETTES: [(&str, usize); 2] = [
    ("BIN/BATTLE/BATL_RET.EMI", 4),
    ("BIN/BATTLE/BATL_RE2.EMI", 1),
];

pub(crate) fn alternate_strike_palette(
    sheet: &Resource,
    local: &Resource,
    supplied: &Resource,
) -> bool {
    let matches = |resource: &Resource, (source, entry): (&str, usize)| {
        resource.source == source && resource.entry == Some(entry)
    };
    matches(sheet, (STRIKE_PALETTES[0].0, 3))
        && matches(local, STRIKE_PALETTES[0])
        && matches(supplied, STRIKE_PALETTES[1])
        && local.load_argument == supplied.load_argument
        && local.sha256 == supplied.sha256
}

fn resident_bindings(resources: &mut [Resource], records: &mut [Record]) {
    use crate::readers::combat::battle_resident::BANK;
    let mut owners = BTreeMap::new();
    for r in resources.iter_mut() {
        if r.sha256 == BANK {
            for role in ["textured-effect", "interface", "dragon"] {
                tag(&mut r.categories, role);
            }
            r.findings = vec!["Group 2 selectors 18 and 19 have a valid initial stone and a second operand beyond the declared cell table. The observed code path initializes and draws without ticking those programs. The out-of-range steps stay immutable.".into()];
        }
        if let (Some(entry), Some(address)) = (r.entry, r.load_argument) {
            owners.insert((r.source.clone(), entry), r.id.clone());
            if r.emi_type == Some(0) {
                match address {
                    0x80036e00
                        if r.sha256
                            == "37f812d1c20e62e4ab5c6750aedc05f6590ad47caef8d5adba49945007b19290" =>
                    {
                        tag(&mut r.categories, "textured-effect")
                    }
                    0x800357e0
                        if r.sha256
                            == "358a4951a9605be662c754e0dfff1d6392929e7b6d34d71c5251558c787c726d" =>
                    {
                        tag(&mut r.categories, "interface")
                    }
                    _ => (),
                }
            }
        }
    }
    let mut used = BTreeMap::<String, Vec<String>>::new();
    for r in records
        .iter_mut()
        .filter(|r| r.coordinate_source_sha256 == BANK)
    {
        let (group, page, v_base, bits, cluts, consumers, roles) = match r.offset {
            12..1792 => (
                0,
                0x1d,
                0,
                4,
                (0x7ec0..=0x7ec5).collect(),
                vec![0x801e67a4, 0x801e68cc],
                &["textured-effect"][..],
            ),
            1792..2736 => (
                1,
                5,
                240,
                4,
                vec![0x7bcf],
                vec![0x801e6e54, 0x801e717c],
                &["interface"][..],
            ),
            2736..3692 => (
                2,
                0x1e,
                0,
                8,
                vec![0x7ec0],
                vec![0x800ad300, 0x800ad730, 0x800ada64, 0x800add5c],
                &["interface", "dragon"][..],
            ),
            _ => continue,
        };
        for role in roles {
            tag(&mut r.categories, role);
        }
        if r.kind != "resident-group" {
            continue;
        }
        let Some(Binding::ResidentGroup { program_offsets }) = r.binding.as_deref_mut() else {
            continue;
        };
        let program_offsets = std::mem::take(program_offsets);
        r.binding = Some(Box::new(Binding::BattleResident {
            group,
            program_offsets,
            selectors: match group {
                0 => (0..9).collect(),
                1 => vec![3, 4, 5],
                _ => (0..20).collect(),
            },
            page,
            v_base,
            bits,
            cluts,
            consumers,
        }));
        r.dependencies.retain(|d| d.kind != "palette");
        let mut connect = |kind: &str, source: &str, entry: usize, reason: &str| {
            let id = owners.get(&(source.to_owned(), entry)).cloned();
            if let Some(id) = &id {
                used.entry(id.clone()).or_default().push(r.id.clone());
            }
            crate::readers::combat::scene::link(r, kind, id, reason.into());
        };
        match group {
            0 => {
                for (file, slot) in [
                    ("BIN/BATTLE/BATL_SE.EMI", 5),
                    ("BIN/BATTLE/BATL_RET.EMI", 4),
                ] {
                    connect(
                        "texture-source",
                        file,
                        3,
                        &format!(
                            "Slot {slot} stages the strike sheet at (832,256). Only the active upload supplies the page."
                        ),
                    );
                }
                for (file, slot) in STRIKE_PALETTES {
                    connect(
                        "palette",
                        file,
                        slot,
                        "Alternate row 507 supplier during reload. The RE2 texture itself loads at X=896.",
                    );
                }
            }
            1 => {
                for (file, entry) in [("BIN/ETC/FIRST.EMI", 7), ("BIN/ETC/START.EMI", 10)] {
                    connect(
                        "texture-source",
                        file,
                        entry,
                        "The symbol strip starts at (320,240). The last resident strip supplies the draw.",
                    );
                }
                connect(
                    "palette",
                    "BIN/BATTLE/BATL_RET.EMI",
                    5,
                    "Alternate supplier for the 16 words at (240,495).",
                );
            }
            _ => {
                connect(
                    "texture-source",
                    "BIN/BATTLE/BATL_DRA.EMI",
                    0,
                    "Slot 0 loads the eight-bit stone page at (896,256).",
                );
                connect(
                    "palette",
                    "BIN/BATTLE/BATL_DRA.EMI",
                    1,
                    "This full row 507 replaces the strike subpalettes while the menu is active.",
                );
            }
        }
        if group < 2 {
            let address = if group == 0 { 0x80036e00 } else { 0x800357e0 };
            let id = resources
                .iter()
                .find(|a| {
                    a.source == r.source
                        && a.load_argument == Some(address)
                        && a.palette_upload.is_some()
                })
                .map(|a| a.id.clone());
            if let Some(id) = &id {
                used.entry(id.clone()).or_default().push(r.id.clone());
            }
            crate::readers::combat::scene::link(r,"palette",id,"Local battle palette at the selected CLUT before any reload. The strike indices and subpalettes come from 0x801EB4B0 and 0x801EB4A4.".into());
        }
    }
    for r in resources {
        if let Some(consumers) = used.remove(&r.id) {
            r.uses.extend(consumers);
        }
    }
}

pub(crate) fn annotate(resources: &mut [Resource], records: &mut [Record]) {
    resident_bindings(resources, records);
    let available = resources
        .iter()
        .map(|r| r.id.clone())
        .collect::<BTreeSet<_>>();
    for record in records
        .iter_mut()
        .filter(|r| matches!(r.binding.as_deref(), Some(Binding::CapturedPalette { .. })))
    {
        let chain = record
            .dependencies
            .iter()
            .filter(|d| d.kind == "display-palette");
        if chain.clone().count() == 3
            && chain
                .clone()
                .all(|d| d.target.as_ref().is_some_and(|id| available.contains(id)))
        {
            for edge in record
                .dependencies
                .iter_mut()
                .filter(|d| d.kind == "display-palette")
            {
                edge.status = "verified".into();
            }
        }
    }
    let mut aliases = BTreeMap::<&str, BTreeSet<(&str, usize)>>::new();
    for record in records.iter() {
        if let Some(
            Binding::BattleSelection {
                root, root_sha256, ..
            }
            | Binding::FieldSelection {
                root, root_sha256, ..
            },
        ) = record.binding.as_deref()
        {
            aliases
                .entry(root_sha256)
                .or_default()
                .insert((&record.parent, *root));
        }
    }
    let mut peers = BTreeMap::<&str, Vec<String>>::new();
    for group in aliases.values().filter(|g| g.len() > 1) {
        for &(id, root) in group {
            for &(other, slot) in group {
                if (other, slot) != (id, root) {
                    peers
                        .entry(id)
                        .or_default()
                        .push(format!("root-{root}/identical-to/{other}/root-{slot}"));
                }
            }
        }
    }
    let mut parents = BTreeMap::new();
    for resource in resources {
        if let Some(mut group) = peers.remove(resource.id.as_str()) {
            group.sort();
            resource.uses.extend(group);
        }
        let Some(req) = &resource.battle_request else {
            continue;
        };
        let mut consumers = vec![("SLUS_004.22#file", "0x80162160,0x80182444:slot-and-lba")];
        let category = match &req.route {
            Route::Party { .. } => {
                consumers.push((
                    "BIN/BATTLE/BATTLE.EMI#entry-003",
                    "0x801E7970,0x801E7A9C,0x801E7AAC:hint-and-facing",
                ));
                "battle-character"
            }
            Route::Rei { transformed, .. } => {
                consumers.push(if *transformed {
                    (
                        "BIN/BMAGIC/MAGIC064.EMI#entry-003",
                        "0x801EF344,0x801EF38C:rei-change",
                    )
                } else {
                    (
                        "BIN/BATTLE/BATTLE.EMI#entry-003",
                        "0x801E75C0,0x801E7604:rei-return",
                    )
                });
                "battle-character"
            }
            Route::Transformation { forms, hints, .. } => {
                consumers.push((
                    "BIN/BATTLE/BATTLE.EMI#entry-015",
                    "0x800A6C00,0x800A6C08,0x800B499C:form-side-palette",
                ));
                if forms == &[25] {
                    consumers.push((
                        "BIN/BATTLE/BATTLE.EMI#entry-003",
                        "0x801E7ADC,0x801E7AF4:party-return",
                    ));
                    tag(&mut resource.categories, "battle-character");
                } else {
                    consumers.push((
                        "BIN/BMAGIC/MAGIC151.EMI#entry-003",
                        if hints.is_some() {
                            "0x801EF0CC,0x801EF0F4,0x801EF218:form-load"
                        } else {
                            "0x801EF420,0x801EF444,0x801EF44C,0x801EF8A4:single-form-load"
                        },
                    ));
                }
                "dragon"
            }
        };
        tag(&mut resource.categories, category);
        if let Some(bank) = &resource.sprite_bank {
            for base in (0..bank.roots).filter_map(|root| req.casting_base(root)) {
                consumers.push(if base == 56 {
                    (
                        "BIN/BMAGIC/MAGIC064.EMI#entry-003",
                        "0x801EEDC0,0x801EEDC4:pre-transformation-facing",
                    )
                } else {
                    (
                        "BIN/BMAGIC/MAGIC151.EMI#entry-003",
                        "0x801EEEDC,0x801EEEF0:pre-transformation-facing",
                    )
                });
            }
        }
        if !matches!(req.slot, 576..=579) {
            consumers.push((
                "BIN/BMAGIC/MAGIC131.EMI#entry-003",
                "0x801EF41C,0x801EF444,0x801EF508:form-restore-and-status",
            ));
        }
        resource
            .dependencies
            .retain(|d| !matches!(d.kind.as_str(), "game-role" | "selection" | "palette"));
        for (consumer, evidence) in consumers {
            resource.evidence.push(format!("{consumer}@{evidence}"));
            let id = format!("{}:{consumer}", sources::RELEASE);
            resource.dependencies.push(Dependency {
                kind: "battle-loader".into(),
                status: if available.contains(&id) { "conditional" } else { "unresolved" }.into(),
                target: Some(id),
                reason: format!(
                    "US slot {} at LBA {} requires matching battle state, live root offsets, unskipped transfers and unchanged RAM through draw.",
                    req.slot, req.lba
                ),
            });
        }
        resource.dependencies.push(Dependency {
            kind: "battle-state".into(),
            status: "unresolved".into(),
            target: None,
            reason: "Palette staging covers 32 words. Other selectors, clashes, adjacent colors and the active draw state require separate observations.".into(),
        });
        parents.insert(resource.id.clone(), (resource.categories.clone(), req));
    }
    for record in records {
        if let Some((categories, request)) = parents.get(&record.parent) {
            record.categories.clone_from(categories);
            if matches!(
                record.binding.as_deref(),
                Some(Binding::BattleSelection {
                    selector: 60..=63,root,
                    ..
                }) if request.casting_base(*root)==Some(60)
            ) {
                tag(&mut record.categories, "dragon");
            }
        }
    }
}
