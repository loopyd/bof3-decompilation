use serde::{Deserialize, Serialize};

use crate::{
    Error, Result,
    catalog::Resource,
    targets::sources::{RELEASE, SourceFile},
};

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Transfer {
    pub slot: u16,
    pub archive_lba: u32,
    pub first_sector: u32,
    pub sectors: u32,
    pub handler: u32,
    pub admitted_with_flag_20: bool,
    pub destination: Destination,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(tag = "kind", rename_all = "kebab-case", deny_unknown_fields)]
pub enum Destination {
    Ram {
        address: u32,
        bytes: u32,
    },
    Expanded {
        address: u32,
        bytes: u32,
        input_blocks: u32,
    },
    Vram {
        submitted: usize,
        skipped: usize,
        #[serde(default, skip_serializing_if = "Vec::is_empty")]
        overwrites: Vec<crate::readers::exploration::vram::Overwrite>,
    },
    AudioHeader {
        slot: u32,
        by_layout: [u32; 3],
    },
    AudioBody {
        slot: u32,
        spu_by_layout: [u32; 3],
    },
    Auxiliary {
        slot: u32,
        address: u32,
    },
    Sequence {
        slot: u32,
        by_layout: [u32; 3],
    },
}

struct Tables<'a>(&'a [u8]);

pub(crate) fn area_stage(
    entries: &[Resource],
    request: &mut crate::readers::exploration::area::SourceRequest,
) -> Result<()> {
    use crate::readers::exploration::area::PaletteRow;
    let mut rows = [PaletteRow::Incoming; 32];
    for r in entries {
        let bad = || Error::Invalid(format!("{} violates AREA staging bounds", r.id));
        let transfer = r.transfer.as_ref().ok_or_else(bad)?;
        if transfer.slot != request.slot || transfer.archive_lba != request.lba {
            return Err(bad());
        }
        let Destination::Ram { address, bytes } = transfer.destination else {
            continue;
        };
        if address >= 0x8003_7800 || address.checked_add(bytes).ok_or_else(bad)? <= 0x8003_3800 {
            continue;
        }
        let palette = r.palette_upload.as_ref().ok_or_else(bad)?;
        if transfer.admitted_with_flag_20
            || palette.ram_address != address
            || palette.word_count * 2 != bytes as usize
            || !bytes.is_multiple_of(512)
            || !address.is_multiple_of(512)
        {
            return Err(bad());
        }
        let first = ((address - 0x8003_3800) / 512) as usize;
        let count = bytes as usize / 512;
        for (i, row) in rows[..28]
            .get_mut(first..first + count)
            .ok_or_else(bad)?
            .iter_mut()
            .enumerate()
        {
            *row = PaletteRow::Entry {
                entry: r.entry.ok_or_else(bad)?,
                offset: i * 512,
            };
        }
    }
    if !rows
        .iter()
        .any(|row| matches!(row, PaletteRow::Entry { .. }))
    {
        return Err(Error::Invalid(format!(
            "no palettes at AREA slot {}",
            request.slot
        )));
    }
    rows[28..].fill(PaletteRow::Clear);
    request.staged_rows = Some(Box::new(rows));
    Ok(())
}

impl Tables<'_> {
    fn word(&self, address: usize) -> Result<u32> {
        let offset = address
            .checked_sub(0x8009_6800)
            .ok_or_else(|| Error::Invalid("loader address below SLUS payload".into()))?;
        let bytes = self
            .0
            .get(offset..offset + 4)
            .ok_or_else(|| Error::Invalid(format!("SLUS table does not contain {address:#x}")))?;
        Ok(u32::from_le_bytes(bytes.try_into().unwrap()))
    }

    fn layouts(&self, slot: usize) -> Result<[[u32; 3]; 3]> {
        let mut destinations = [[0; 3]; 3];
        let [headers, sequences, spu] = &mut destinations;
        for (layout, header) in headers.iter_mut().enumerate() {
            let mut address = 0x8011_a000;
            for n in 0..=slot {
                let offset = (layout * 7 + n) * 4;
                *header = address;
                address += self.word(0x8018_239c + offset)?;
                sequences[layout] = address;
                address += self.word(0x8018_23f0 + offset)?;
                spu[layout] = self.word(0x8018_2348 + offset)?;
            }
        }
        Ok(destinations)
    }

    fn destination(&self, r: &Resource, audio_slot: &mut Option<u32>) -> Result<Destination> {
        let bad = || Error::Invalid(format!("{} has an invalid EMI destination", r.id));
        let address = r.load_argument.ok_or_else(bad)?;
        let size = u32::try_from(r.size).map_err(|_| bad())?;
        match r.emi_type {
            Some(0) => Ok(Destination::Ram {
                address,
                bytes: size.next_multiple_of(4),
            }),
            Some(1) => {
                let bank = r.bank.as_ref().ok_or_else(bad)?;
                let input_blocks = size.div_ceil(1024);
                if bank.consumed_bytes.div_ceil(1024) != input_blocks as usize {
                    return Err(bad());
                }
                Ok(Destination::Expanded {
                    address,
                    bytes: bank.decoded_bytes as u32,
                    input_blocks,
                })
            }
            Some(3) => {
                let upload = r.upload.as_ref().ok_or_else(bad)?;
                let skipped = upload.skipped_chunks.len();
                Ok(Destination::Vram {
                    submitted: upload.chunks - skipped,
                    skipped,
                    overwrites: Vec::new(),
                })
            }
            Some(6 | 7 | 8 | 10) if address < 7 => {
                if r.emi_type == Some(6) {
                    *audio_slot = Some(address);
                }
                let slot = audio_slot.filter(|s| *s == address).ok_or_else(bad)?;
                let [headers, sequences, spu] = self.layouts(slot as usize)?;
                Ok(match r.emi_type {
                    Some(6) => Destination::AudioHeader {
                        slot,
                        by_layout: headers,
                    },
                    Some(7) => Destination::AudioBody {
                        slot,
                        spu_by_layout: spu,
                    },
                    Some(8) => Destination::Auxiliary {
                        slot,
                        address: 0x8014_86a0 + 124 * slot,
                    },
                    _ => Destination::Sequence {
                        slot,
                        by_layout: sequences,
                    },
                })
            }
            _ => Err(bad()),
        }
    }
}

pub(crate) fn bind(
    executable: &[u8],
    files: &[SourceFile],
    resources: &mut [Resource],
) -> Result<()> {
    if executable.get(..8) != Some(b"PS-X EXE")
        || executable.get(0x18..0x1c) != Some(&0x80096800u32.to_le_bytes())
    {
        return Err(Error::Invalid("unexpected SLUS load address".into()));
    }
    let tables = Tables(
        executable
            .get(2048..)
            .ok_or_else(|| Error::Invalid("missing SLUS payload".into()))?,
    );
    let mut entries = resources.iter_mut();
    for (i, file) in files.iter().enumerate() {
        let Some(count) = file.emi_entries else {
            if !entries
                .next()
                .is_some_and(|r| r.source == file.path && r.entry.is_none())
            {
                return Err(Error::Invalid("out-of-order standalone resource".into()));
            }
            continue;
        };
        let slot = u16::try_from(i).map_err(|_| Error::Invalid("invalid US slot".into()))?;
        let lba = tables.word(0x8018_2444 + 4 * i)?;
        let next = tables.word(0x8018_2444 + 4 * (i + 1))?;
        let end = lba + file.size.div_ceil(2048) as u32;
        if end > next {
            return Err(Error::Invalid(format!(
                "{} has inconsistent SLUS sector bounds",
                file.path
            )));
        }
        let mut audio_slot = None;
        let mut admitted = true;
        let mut sector = lba + 1;
        for entry in 0..count {
            let r = entries
                .next()
                .ok_or_else(|| Error::Invalid("incomplete EMI manifest".into()))?;
            let kind = r
                .emi_type
                .ok_or_else(|| Error::Invalid("missing EMI type".into()))?;
            let sectors = r.size.div_ceil(2048) as u32;
            if r.source != file.path
                || r.entry != Some(entry)
                || r.offset != u64::from(sector - lba) * 2048
                || sector + sectors > end
            {
                return Err(Error::Invalid(format!("{} violates loader order", r.id)));
            }
            admitted &= kind >= 6;
            r.transfer = Some(Transfer {
                slot,
                archive_lba: lba,
                first_sector: sector,
                sectors,
                handler: tables.word(0x8018_3248 + 4 * usize::from(kind))?,
                admitted_with_flag_20: admitted,
                destination: tables.destination(r, &mut audio_slot)?,
            });
            if kind == 3 {
                r.evidence.extend([
                    "SLUS_004.22@0x80162B08:entry-selection".into(),
                    "SLUS_004.22@0x8016305C:ordered-slot-drain".into(),
                    "SLUS_004.22@0x80163184:drained-completion".into(),
                ]);
                for edge in r
                    .dependencies
                    .iter_mut()
                    .filter(|e| e.kind == "upload-order")
                {
                    edge.target = Some(format!("{RELEASE}:{RELEASE}#file"));
                    edge.status = "verified".into();
                    edge.reason = "Normal load submits chunks in entry and sector order through ring positions 1..23. Skipped positions leave VRAM unchanged. Flag 0x20 stops before graphics. Status 3 requires the ring to drain.".into();
                }
            }
            sector += sectors;
        }
    }
    if entries.next().is_some() {
        return Err(Error::Invalid(
            "unexpected trailing transfer resource".into(),
        ));
    }
    Ok(())
}
