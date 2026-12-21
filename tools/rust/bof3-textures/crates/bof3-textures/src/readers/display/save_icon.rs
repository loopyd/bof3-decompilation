//! Embedded original-US icon data copied into the game's memory-card header.

use serde::{Deserialize, Serialize};

use crate::{
    Error, Result,
    catalog::record::{Binding, Record},
    catalog::{Dependency, Resource},
    codecs::{formats, palette::Palette},
    digest::sha256_hex,
    readers::display::interface::{entry, executable},
    readers::exploration::residency::{Load, Ram},
};

const PAYLOAD_SHA256: &str = "6e7b93d4fd75586413b5ab3a6785d7b2492d8d1b566a3a6d79941bb656131a4d";
const PAYLOAD_BYTES: usize = 5268;
const SHOP: &str = "BIN/ETC/SHOP.EMI";
const START: &str = "BIN/ETC/START.EMI";
const BASE: u32 = 0x801eec00;
const HANDOFF: &str = "SHOP states 10 and 14 build the SC header at 0x800C1800. With a successful open they request mode 2 at offset zero for 0x12B0 bytes. The card routine rounds up to 0x1300 and calls SLUS 0x8017EE6C (B0:35). A failed open skips the write.";
const READ: &str = "START uses the card routines for reads. It loads the same producer but has no call to the header writer. A later complete SHOP load replaces this copy.";

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Info {
    pub width: usize,
    pub height: usize,
    pub palette_offset: usize,
    pub frame_offsets: [usize; 3],
}

impl Info {
    fn layout() -> Self {
        Self {
            width: 16,
            height: 16,
            palette_offset: 0x1268,
            frame_offsets: [0x1294, 0x1354, 0x1414],
        }
    }

    fn validate(&self, bytes: &[u8]) -> Result<()> {
        if self != &Self::layout() || bytes.len() != PAYLOAD_BYTES {
            return Err(Error::Invalid(
                "save-icon layout differs from its original source allocation".into(),
            ));
        }
        Ok(())
    }
}

/// Match a physical original source without merging identical archive entries.
pub fn qualify(source: &str, entry: usize, argument: u32, bytes: &[u8]) -> Result<Option<Info>> {
    if !matches!((source, entry), (SHOP, 8) | (START, 9)) {
        return Ok(None);
    }
    if argument != BASE || sha256_hex(bytes) != PAYLOAD_SHA256 {
        return Err(Error::Invalid(format!(
            "{source}#{entry} differs from its qualified save-icon producer"
        )));
    }
    let info = Info::layout();
    info.validate(bytes)?;
    Ok(Some(info))
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Images {
    pub palette: Palette,
    pub frames: [Vec<u8>; 3],
}

/// Read original or edited image ranges. This does not qualify their provenance.
pub fn decode(bytes: &[u8], info: &Info) -> Result<Images> {
    info.validate(bytes)?;
    let palette = Palette::from_bytes(&bytes[info.palette_offset..info.palette_offset + 32])?;
    let mut frames = [Vec::new(), Vec::new(), Vec::new()];
    for (frame, offset) in frames.iter_mut().zip(info.frame_offsets) {
        let words: Vec<u16> = bytes[offset..offset + 128]
            .as_chunks::<2>()
            .0
            .iter()
            .map(|word| u16::from_le_bytes(*word))
            .collect();
        *frame = formats::indices(&words, 4)?;
    }
    Ok(Images { palette, frames })
}

/// Change only the palette and copied frame bytes; code and frame gaps stay exact.
pub fn encode(original: &[u8], info: &Info, images: &Images) -> Result<Vec<u8>> {
    info.validate(original)?;
    if sha256_hex(original) != PAYLOAD_SHA256 {
        return Err(Error::Invalid(
            "save-icon edits require the qualified original producer snapshot".into(),
        ));
    }
    if images.palette.words.len() != 16 {
        return Err(Error::Invalid(
            "save icons require exactly 16 original PSX palette words".into(),
        ));
    }
    let mut output = original.to_vec();
    output[info.palette_offset..info.palette_offset + 32]
        .copy_from_slice(&images.palette.encode()?);
    for (frame, offset) in images.frames.iter().zip(info.frame_offsets) {
        if frame.len() != 256 {
            return Err(Error::Invalid(
                "save-icon frames must keep their 16 by 16 index planes".into(),
            ));
        }
        let words = formats::words_from_indices(frame, 4)?;
        let bytes: Vec<u8> = words.iter().flat_map(|word| word.to_le_bytes()).collect();
        output[offset..offset + 128].copy_from_slice(&bytes);
    }
    Ok(output)
}

pub fn validate_edit(original: &[u8], edited: &[u8], info: &Info) -> Result<()> {
    if encode(original, info, &decode(edited, info)?)? != edited {
        return Err(Error::Invalid(
            "save-icon edits must preserve producer code, frame gaps and unrelated bytes".into(),
        ));
    }
    Ok(())
}

pub fn copy_icons(bytes: &[u8], info: &Info, header: &mut [u8]) -> Result<()> {
    info.validate(bytes)?;
    if header.len() != 0x200 || !header.starts_with(b"SC\x13\x01") {
        return Err(Error::Invalid(
            "expected the US one-block, three-frame SC header".into(),
        ));
    }
    header[0x60..0x80].copy_from_slice(&bytes[info.palette_offset..info.palette_offset + 32]);
    for (dest, offset) in header[0x80..]
        .as_chunks_mut::<128>()
        .0
        .iter_mut()
        .zip(info.frame_offsets)
    {
        dest.copy_from_slice(&bytes[offset..offset + 128]);
    }
    Ok(())
}

pub(crate) fn handoff(bytes: &[u8], info: &Info) -> Result<Images> {
    let mut header = [0; 0x200];
    header[..4].copy_from_slice(b"SC\x13\x01");
    copy_icons(bytes, info, &mut header)?;
    let palette = Palette::from_bytes(&header[0x60..0x80])?;
    let frames = std::array::from_fn(|i| {
        let at = 0x80 + i * 128;
        header[at..at + 128]
            .iter()
            .flat_map(|x| [x & 15, x >> 4])
            .collect()
    });
    let images = Images { palette, frames };
    if images != decode(bytes, info)? {
        return Err(Error::Invalid(
            "save header and source planes disagree".into(),
        ));
    }
    Ok(images)
}

fn invalid() -> Error {
    Error::Invalid("US memory card overlay, save writer or header links disagree".into())
}

fn qualify_records(
    records: &mut [Record],
    resource: &Resource,
    links: &[Dependency],
) -> Result<()> {
    let info = resource.save_icon.as_ref().ok_or_else(invalid)?;
    let mut found = [false; 4];
    for r in records.iter_mut().filter(|r| r.parent == resource.id) {
        let Some(Binding::SaveHeader {
            mode: 0x13,
            header_offset,
            frame,
        }) = r.binding.as_deref()
        else {
            return Err(invalid());
        };
        let (i, kind, offset, size, header) = match frame {
            None => (0, "palette-record", info.palette_offset, 32, 0x60),
            Some(n @ 0..=2) => {
                let i = usize::from(*n);
                (
                    i + 1,
                    "save-icon-frame",
                    info.frame_offsets[i],
                    128,
                    0x80 + 128 * i,
                )
            }
            _ => return Err(invalid()),
        };
        let linked = |edge: &str, name: &str, at| {
            let id = crate::catalog::record::entry_id(&resource.id, name, at);
            r.dependencies
                .iter()
                .any(|d| d.kind == edge && d.status == "verified" && d.target.as_ref() == Some(&id))
        };
        let complete = if frame.is_some() {
            linked("palette", "palette-record", info.palette_offset)
        } else {
            info.frame_offsets
                .iter()
                .all(|&at| linked("frame", "save-icon-frame", at))
        };
        if std::mem::replace(&mut found[i], true)
            || r.kind != kind
            || r.offset != offset
            || r.size != size
            || *header_offset != header
            || !complete
        {
            return Err(invalid());
        }
        Dependency::resolve(&mut r.dependencies, links.to_vec(), &r.id)?;
    }
    if found != [true; 4] {
        return Err(invalid());
    }
    Ok(())
}

pub(crate) fn associate(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let slus = executable(resources)?;
    let game = resources[entry(resources, "BIN/ETC/GAME.EMI", 0)?]
        .id
        .clone();
    let start = entry(resources, START, 9)?;
    let shop = entry(resources, SHOP, 8)?;
    let span = BASE..BASE + PAYLOAD_BYTES as u32;
    for mode in [
        Load::AudioOnly,
        Load::Bypassed,
        Load::Interrupted,
        Load::Completed,
    ] {
        let mut ram = Ram::default();
        ram.load(std::slice::from_ref(&resources[start]), Load::Completed);
        ram.load(std::slice::from_ref(&resources[shop]), mode);
        let expected = match mode {
            Load::Completed => Some(shop),
            Load::Bypassed | Load::AudioOnly => Some(start),
            Load::Interrupted => None,
        };
        if ram.owner(span.clone()).map(|r| &r.id) != expected.map(|i| &resources[i].id) {
            return Err(invalid());
        }
    }
    for (icon, logic, slot, hash, reason) in [
        (
            shop,
            entry(resources, SHOP, 0)?,
            614,
            "b9b26c0d387ebbbaa211ed949806f76f5a3cc6ae891df39793ef12335c158219",
            HANDOFF,
        ),
        (
            start,
            entry(resources, START, 8)?,
            616,
            "a47d32865283a01ce87b2f2f8cb19d3305525659b95a8feb4f307eddf63a8cb1",
            READ,
        ),
    ] {
        if resources[logic].sha256 != hash
            || [logic, icon].iter().any(|&i| {
                resources[i]
                    .transfer
                    .as_ref()
                    .is_none_or(|t| t.slot != slot || t.admitted_with_flag_20)
            })
        {
            return Err(invalid());
        }
        let mut links = vec![
            Dependency::verified("save-header-consumer", &resources[logic].id, reason),
            Dependency::verified(
                "archive-request",
                &game,
                "GAME requests START (616) at 0x80197004 or SHOP (614) at 0x80198358 and waits for completion. Both code and icon entries skip together under flag 0x20. A skip preserves the incoming owner. An interrupted load provides no completed writer.",
            ),
        ];
        if icon == shop {
            links.push(Dependency::verified("card-write", &slus, HANDOFF));
        } else {
            links.push(Dependency::verified("card-read",&slus,"The START load at 0x801E5AD4 selects mode 1. The card routine reads into 0x800C1800 via SLUS 0x8017EE5C (B0:34). It does not use the embedded icon to construct a save."));
        }
        let id = resources[icon].id.clone();
        resources[logic]
            .dependencies
            .push(Dependency::verified("card-overlay", &id, reason));
        let r = &mut resources[icon];
        r.uses.push(
            if icon == shop {
                "save-header:0x800C1800:mode-0x13"
            } else {
                "read-only-menu:embedded-producer-unused"
            }
            .into(),
        );
        r.evidence.extend([
            "SHOP#0@0x801D46C0,0x801E5334,0x801E5344:state-10-and-14".into(),
            "SHOP#0@0x801D52D0,0x801D59F4,0x801D6A08:prepare-one-block-0x13".into(),
            "SHOP#0@0x801D52FC,0x801D5A3C,START#8@0x801E5AD4:write-and-read-requests".into(),
            "0x801EF300,0x801EF780,0x801EF81C,0x801EF8BC:palette-then-frames".into(),
            "0x801EED98,0x801EFB70,0x801EFBE4,0x801EFC18:card-operation".into(),
        ]);
        r.findings = vec![reason.into()];
        qualify_records(records, r, &links)?;
        Dependency::resolve(&mut r.dependencies, links, &id)?;
    }
    Ok(())
}
