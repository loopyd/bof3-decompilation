use crate::{
    Error, Result,
    catalog::record::{Binding, Builder, CoordinateSpace, Record},
    catalog::{Dependency, Resource},
    readers::display::{
        facility::{self, Tile},
        interface::{entry, executable},
        menu,
    },
    readers::exploration::vram::Pages,
};
use serde::{Deserialize, Serialize};
use std::collections::BTreeMap;

const FIRST: &str = "BIN/ETC/FIRST.EMI";
const GAME: &str = "BIN/ETC/GAME.EMI";
const FRAME: u32 = 0x801ae3f0;
const SCROLL: u32 = 0x801afa1c;
const CLUTS: [u16; 8] = [
    0x7840, 0x7841, 0x7842, 0x7843, 0x7844, 0x7845, 0x7846, 0x7847,
];

fn invalid() -> Error {
    Error::Invalid("invalid US panel source, palette bank or scroll list".into())
}

const THUMB: Tile = Tile {
    page: 0x1d,
    clut: Some(0x784b),
    uv: [88, 152],
    size: [8, 7],
    consumer: SCROLL,
};

#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(rename_all = "kebab-case", deny_unknown_fields)]
pub enum Style {
    Fixed(u8),
    PanelByte(u8),
    Argument,
    AddCorners,
    SetTopLeft,
    Equipment,
    CharacterBit,
}

#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Call {
    pub site: u32,
    pub style: Style,
    pub saved_bank: bool,
}

fn mask_offset(kind: u8, id: u8) -> Result<usize> {
    let &(base, stride, count, _) = crate::readers::display::row_icon::ITEMS
        .get(usize::from(kind))
        .ok_or_else(invalid)?;
    if kind == 0 || id >= count {
        return Err(invalid());
    }
    Ok(base - 0x80195800 + usize::from(id) * stride + 12)
}

fn masks(b: &mut Builder<'_>, data: &[u8]) -> Result<()> {
    for kind_index in 1..=3 {
        for id in 0..crate::readers::display::row_icon::ITEMS[usize::from(kind_index)].2 {
            let at = mask_offset(kind_index, id)?;
            let mask = *data.get(at).ok_or_else(invalid)?;
            let key = b.add(
                "equipment-mask",
                at,
                1,
                format!("kind-{kind_index}/id-{id}"),
            )?;
            let r = b.record_mut(&key);
            r.binding = Some(Box::new(Binding::EquipmentMask {
                kind_index,
                id,
                mask,
            }));
            r.pack = "fixed-gameplay-attribute-verified".into();
            r.categories = vec!["interface".into()];
        }
    }
    Ok(())
}

fn style(setup: &[[u8; 4]]) -> Result<Style> {
    let mut words = setup.iter().rev().copied().map(u32::from_le_bytes);
    let store = words
        .find(|w| w & 0xffe0ffff == 0xafa00010)
        .ok_or_else(invalid)?;
    let reg = (store >> 16) & 31;
    if reg == 0 {
        return Ok(Style::Fixed(0));
    }
    let has = |word: u32| setup.contains(&word.to_le_bytes());
    for word in words {
        let op = word >> 26;
        if op == 0 && (word >> 11) & 31 == reg || op == 3 && !(16..=23).contains(&reg) {
            break;
        }
        if (word >> 16) & 31 != reg || !(8..=15).contains(&op) && !(32..=38).contains(&op) {
            continue;
        }
        return match word {
            0x92220009 => Ok(Style::PanelByte(9)),
            0x9242000a => Ok(Style::PanelByte(10)),
            0x33d300ff => Ok(Style::Argument),
            0x304200ff if has(0x262200f0) => Ok(Style::AddCorners),
            0x304200ff if has(0x26820080) => Ok(Style::CharacterBit),
            0x306300ff if has(0x34c30080) => Ok(Style::SetTopLeft),
            0x93b00028 if has(0x0c0597b0) => Ok(Style::Equipment),
            _ if word >> 16 == (0x2400 | reg) => Ok(Style::Fixed(word as u8)),
            _ => Err(invalid()),
        };
    }
    Err(invalid())
}
pub(crate) fn records(parent: &Resource, data: &[u8]) -> Result<Vec<Record>> {
    if parent.source == FIRST && parent.entry == Some(3) {
        let mut b = Builder::new(parent, data, CoordinateSpace::EntryPayload);
        let id = b.add("panel-window", 0x7400, 2, "page-0f/window-0-240".into())?;
        let r = b.record_mut(&id);
        r.categories = vec!["interface".into()];
        r.evidence.push(
            "First 4-bit word of the 16 by 16 window. The transfer stores 32 by 32 word blocks."
                .into(),
        );
        r.binding = Some(Box::new(Binding::PanelWindow {
            page: 15,
            uv: [0, 240],
            size: [16, 16],
            cluts: CLUTS,
        }));
        return Ok(b.finish());
    }
    let Some(base @ 0x80000000..=0x801fffff) = parent.load_argument else {
        return Ok(Vec::new());
    };
    let words = data.as_chunks::<4>().0;
    let mut b = Builder::new(parent, data, CoordinateSpace::EntryPayload);
    if parent.sha256 == menu::GAME_SHA {
        masks(&mut b, data)?;
    }
    for (i, &word) in words.iter().enumerate() {
        let word = u32::from_le_bytes(word);
        if word >> 26 != 3 {
            continue;
        }
        let target = 0x80000000 | (word & 0x03ffffff) << 2;
        if target != FRAME && target != SCROLL {
            continue;
        }
        let at = 4 * i;
        let site = base + at as u32;
        let (kind, binding) = if target == FRAME {
            let setup = words.get(i.saturating_sub(40)..i + 2).ok_or_else(invalid)?;
            let bank = setup
                .iter()
                .rev()
                .copied()
                .map(u32::from_le_bytes)
                .find(|w| w & 0xffe0ffff == 0xafa00014)
                .ok_or_else(invalid)?;
            let saved_bank = parent.source != "BIN/ETC/SHOP.EMI" || site != 0x801d7e78;
            if !saved_bank && bank != 0xafb30014 {
                return Err(invalid());
            }
            (
                "panel-call",
                Binding::PanelCall {
                    call: Call {
                        site,
                        style: style(setup)?,
                        saved_bank,
                    },
                },
            )
        } else {
            (
                "scroll-call",
                Binding::ScrollCall {
                    site,
                    texture: THUMB,
                },
            )
        };
        let id = b.add(kind, at, 4, format!("0x{site:08X}/0x{target:08X}"))?;
        let r = b.record_mut(&id);
        r.binding = Some(Box::new(binding));
        r.categories = vec!["interface".into()];
        r.pack = "fixed-interface-call-verified".into();
    }
    Ok(b.finish())
}

const PIXELS: &str = "0x801AE3F0 sets a 16 by 16 texture window at (0,240) on page 0x0f before the first FT4. The right edge precedes the reset at 0x801AE93C.";
const SAVED: &str = "SLUS 0x8014EB60 initializes 0x80144952. START and STATUS 0x801E1D8C/1DAC select bank 0..3. Low style nibble 2 selects the upper sixteen colors of the pair.";
const ZERO: &str = "All eight callers of SHOP 0x801D7E1C pass zero in A3. The wrapper forwards this bank with style zero.";
const RETAINED: &str = "Only the last staged row 481 supplies the panel colors. Loading base colors or staging other rows leaves this selection intact.";
const LOCAL: &str = "The completed request stages row 481 before this panel. The saved bank selects 32 words. Style selects the first or second half.";
const CASINO: &str = "0x801F268C dispatches modes 0..2 to the first four panel sites in COMMU02. Only mode 3 reaches the five sites after 0x801D5D5C in COMMU02B.";

fn palette(resources: &[Resource], code: usize, rows: &[usize]) -> Result<Option<usize>> {
    let r = &resources[code];
    if r.sha256 == crate::readers::combat::battle_resident::MENU
        || matches!(
            r.source.as_str(),
            "BIN/ETC/SISYOU.EMI" | "BIN/WORLD02/AREA104.EMI" | "BIN/SCENARIO/SCENA10.EMI"
        )
    {
        return Ok(None);
    }
    let source = match r.source.as_str() {
        GAME => facility::LABEL,
        "BIN/ETC/START.EMI" => FIRST,
        source => source,
    };
    let i = rows
        .iter()
        .find(|&&i| resources[i].source == source)
        .ok_or_else(invalid)?;
    Ok(Some(*i))
}

pub(crate) fn qualify(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let slus = executable(resources)?;
    let game = entry(resources, GAME, 0)?;
    let sheet = entry(resources, FIRST, 3)?;
    let rows = menu::prior_rows(resources)?;
    let mut first = Pages::new(&[])?;
    facility::install(&mut first, resources, FIRST)?;
    if first.page(15) != Some(sheet) {
        return Err(invalid());
    }
    for &row in &rows {
        let mut pages = first.clone();
        facility::install(&mut pages, resources, &resources[row].source)?;
        if pages.page(15) != Some(sheet) || pages.active(0x7840, 128) != Some(row) {
            return Err(invalid());
        }
    }
    let owners: BTreeMap<_, _> = resources
        .iter()
        .enumerate()
        .map(|(i, r)| (r.id.clone(), i))
        .collect();
    let window = records
        .iter()
        .position(|r| r.kind == "panel-window" && r.parent == resources[sheet].id)
        .ok_or_else(invalid)?;
    let id = records[window].id.clone();
    let mut calls = Vec::new();
    let mut linked = BTreeMap::new();
    let mut inactive = 0;
    let mut scrolls = 0;
    let mut masks = Vec::new();
    let mut equipment = Vec::new();
    const MASK: &str = "SLUS 0x80165EC0 reads byte 12 in the equipment row. A clear character bit selects dim color. The other item classes use 0xff.";
    for r in records.iter_mut() {
        let call = match r.binding.as_deref() {
            Some(Binding::EquipmentMask { .. }) => {
                r.dependencies
                    .push(Dependency::verified("attribute-reader", &slus, MASK));
                r.evidence_status = "consumer-qualified".into();
                masks.push(r.id.clone());
                continue;
            }
            Some(Binding::ScrollCall { .. }) => {
                if !r
                    .dependencies
                    .iter()
                    .any(|d| d.kind == "texture-source" && d.status == "verified")
                {
                    return Err(invalid());
                }
                r.dependencies.push(Dependency::verified("interface-code",&resources[game].id,"0x801AFA1C submits red marks followed by the 8 by 7 source stretched over the thumb."));
                r.evidence_status = "consumer-qualified".into();
                scrolls += 1;
                continue;
            }
            Some(Binding::PanelCall { call }) => *call,
            _ => continue,
        };
        r.evidence_status = "consumer-qualified".into();
        if call.style == Style::Equipment {
            equipment.push(r.id.clone());
        }
        if matches!(r.source.as_str(), facility::CARDS | facility::ALTERNATE)
            && (call.site >= 0x801d5d5c) != (r.source == facility::ALTERNATE)
        {
            r.dependencies
                .push(Dependency::verified("inactive-copy", &r.parent, CASINO));
            inactive += 1;
            continue;
        }
        let code = *owners.get(&r.parent).ok_or_else(invalid)?;
        let row = if let Some(&value) = linked.get(&code) {
            value
        } else {
            let row = palette(resources, code, &rows)?;
            let mut links = vec![Dependency::verified(
                "texture-source",
                &resources[sheet].id,
                PIXELS,
            )];
            let (sources, why) = if row.is_some() {
                (row.as_slice(), LOCAL)
            } else {
                (rows.as_slice(), RETAINED)
            };
            for &i in sources {
                links.push(Dependency::verified("palette", &resources[i].id, why));
            }
            let program = &mut resources[code];
            Dependency::resolve(&mut program.dependencies, links, &program.id)?;
            linked.insert(code, row);
            row
        };
        let bank = if call.saved_bank {
            Dependency::verified("bank-selection", &slus, SAVED)
        } else {
            Dependency::verified("bank-selection", &r.parent, ZERO)
        };
        let color = match row {
            Some(i) => Dependency::verified("palette", &resources[i].id, LOCAL),
            None => Dependency::verified("palette-stage", &r.parent, RETAINED),
        };
        r.dependencies.extend([
            Dependency::verified("texture-window", &id, PIXELS),
            bank,
            color,
        ]);
        calls.push(r.id.clone());
    }
    if (calls.len(), inactive, linked.len(), scrolls) != (965, 9, 62, 225) {
        return Err(invalid());
    }
    if masks.len() != 203 || equipment.len() != 5 {
        return Err(invalid());
    }
    for r in records.iter_mut() {
        if r.kind == "equipment-mask" {
            r.uses.extend(equipment.iter().cloned());
        }
        if let Some(Binding::PanelCall { call }) = r.binding.as_deref()
            && call.style == Style::Equipment
        {
            r.dependencies.extend(
                masks
                    .iter()
                    .map(|id| Dependency::verified("selection-input", id, MASK)),
            );
        }
    }
    let r = &mut records[window];
    r.uses.extend(calls);
    r.evidence_status = "consumer-qualified".into();
    r.dependencies.extend([
        Dependency::verified("consumer-selection", &resources[game].id, PIXELS),
        Dependency::verified("texture-source", &resources[sheet].id, PIXELS),
    ]);
    Ok(())
}
