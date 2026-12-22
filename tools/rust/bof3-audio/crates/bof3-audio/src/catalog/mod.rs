//! Direct-media inventory. Physical identities do not imply runtime associations.

pub(crate) mod content;
mod identity;
pub(crate) mod loader;
pub(crate) mod mapping;
pub(crate) mod model;
pub(crate) mod music;
mod roles;
pub use crate::bank::{Bank, Program, Sample, Tone};
pub use crate::machine::image::profile::Profile;
pub use crate::sequence::{Sequence, SequenceSet};
use crate::{AudioError, AudioErrorKind, AudioResult, machine::driver::Image};
use crate::{
    Result,
    archive::{MediaImage, XaImage},
    digest::sha256_hex,
};
use emi_ex_v2::image::ArchiveImage;
pub use model::*;
use std::collections::BTreeMap;

#[derive(Clone, Copy, Debug)]
pub struct SourceInput<'a> {
    pub name: &'a str,
    pub bytes: &'a [u8],
}

impl SourceInput<'_> {
    pub(crate) fn image(self) -> AudioResult<MediaImage> {
        if self.name.is_empty() || self.name.contains('\0') {
            return Err(AudioError::invalid(
                "media requires a nonempty logical name without NUL",
            ));
        }
        MediaImage::from_bytes(self.name, self.bytes.to_vec()).map_err(|cause| {
            AudioError::with_source(
                AudioErrorKind::InvalidInput,
                format!("{}: {cause}", self.name),
                cause,
            )
        })
    }
}

pub(crate) fn media(sources: &[SourceInput<'_>], name: &str) -> AudioResult<MediaImage> {
    sources
        .iter()
        .find(|source| source.name == name)
        .ok_or_else(|| AudioError::new(AudioErrorKind::NotFound, format!("missing source {name}")))?
        .image()
}

#[derive(Clone, Copy, Debug, PartialEq, Eq, serde::Deserialize)]
#[serde(rename_all = "snake_case", deny_unknown_fields)]
pub enum Mode {
    Audio,
    Music,
}

impl Mode {
    pub fn name(self) -> &'static str {
        match self {
            Self::Audio => "audio",
            Self::Music => "music",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq, serde::Deserialize)]
#[serde(rename_all = "snake_case", deny_unknown_fields)]
pub enum Kind {
    Bank,
    Sample,
    Song,
    Sequence,
    XaStream,
    XaCue,
}

impl Kind {
    pub fn name(self) -> &'static str {
        match self {
            Self::Bank => "bank",
            Self::Sample => "sample",
            Self::Song => "song",
            Self::Sequence => "sequence",
            Self::XaStream => "xa_stream",
            Self::XaCue => "xa_cue",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Selector<'a> {
    Asset {
        mode: Mode,
        kind: Option<Kind>,
        id: &'a str,
    },
    MusicCue(u16),
}

impl Catalog {
    /// Inventory an XML-preserved source without reopening its historical path.
    pub(crate) fn from_media(source: &str, media: &MediaImage) -> Result<Self> {
        let mut catalog = Self::empty();
        catalog.append(source, media)?;
        Ok(catalog)
    }

    pub(crate) fn from_archive(source: &str, bytes: Vec<u8>) -> Result<(Self, ArchiveImage)> {
        let image = ArchiveImage::from_bytes(bytes)?;
        let mut catalog = Self::empty();
        catalog.append_emi(source, &image)?;
        Ok((catalog, image))
    }

    fn empty() -> Self {
        Self {
            schema: "bof3.audio-catalog/v1",
            sources: Vec::new(),
            assets: Vec::new(),
            runtime_mapping: None,
            unresolved: vec![
                "game bank/song IDs and bank-to-body/sequence associations require runtime evidence; candidates are not resolved links",
                "local SFX bank/sample references and observed XA vocal cues require a validated driver; unreferenced samples and unobserved XA content remain unresolved; XA cue extents require known media",
                "shared header hashes show byte-identical headers, not necessarily identical sample bodies",
                "sequence event semantics and sample playback are not validated by inventory",
            ],
        }
    }

    pub fn select_cue(&self, cue_id: u16) -> AudioResult<&Asset> {
        let mapping = self.mapping()?;
        let cue = mapping
            .music
            .cues
            .iter()
            .find(|cue| cue.game_song_id == cue_id)
            .ok_or_else(|| format!("cue {cue_id}: outside verified US music cues 0..164"))?;
        match cue.sequence_assets.as_slice() {
            [id] => self
                .assets
                .iter()
                .find(|asset| &asset.id == id)
                .ok_or_else(|| "mapped cue asset is absent from inventory".into()),
            [] => Err(AudioError::new(
                AudioErrorKind::NotFound,
                format!(
                    "cue {cue_id}: {}; original {} is required for content-based identity",
                    cue.resolution, cue.disc_path
                ),
            )),
            ids => Err(AudioError::new(
                AudioErrorKind::Ambiguous,
                format!(
                    "cue {cue_id}: ambiguous supplied sources; use --id with one of {}",
                    ids.join(", ")
                ),
            )),
        }
    }

    pub(crate) fn inventory(sources: &[SourceInput<'_>]) -> AudioResult<Self> {
        if sources.is_empty() {
            return Err(AudioError::invalid("no EMI/STR/XA media found"));
        }
        let mut ordered = sources.to_vec();
        ordered.sort_unstable_by_key(|item| item.name);
        let mut catalog = Self::empty();
        let mut previous = None;
        for source in ordered {
            if previous == Some(source.name) {
                return Err(AudioError::new(
                    AudioErrorKind::Conflict,
                    format!("duplicate input media: {}", source.name),
                ));
            }
            previous = Some(source.name);
            catalog
                .append(source.name, &source.image()?)
                .map_err(|cause| {
                    AudioError::with_source(
                        AudioErrorKind::InvalidInput,
                        format!("{}: {cause}", source.name),
                        cause,
                    )
                })?;
        }
        Ok(catalog)
    }

    pub fn from_sources(sources: &[SourceInput<'_>]) -> AudioResult<Self> {
        Self::mapped(sources, &Image::embedded()?)
    }

    pub(crate) fn mapped(sources: &[SourceInput<'_>], guest: &Image) -> AudioResult<Self> {
        let mut catalog = Self::inventory(sources)?;
        let mapping = mapping::Mapping::read(guest)?;
        let report = loader::resolve(&mut catalog, &mapping)?;
        catalog
            .unresolved
            .retain(|message| !message.starts_with("game bank/song IDs"));
        catalog.unresolved.push("runtime mapping covers loader associations, original music cues, and supported XA cue extents; edited/unrecognized media identities and other mappings remain unresolved");
        catalog.runtime_mapping = Some(report);
        Ok(catalog)
    }

    pub fn mapping(&self) -> AudioResult<&Report> {
        self.runtime_mapping.as_ref().ok_or_else(|| {
            AudioError::new(
                AudioErrorKind::Integrity,
                "catalog has no resolved game mapping",
            )
        })
    }

    pub fn resolve(&self, selector: Selector<'_>) -> AudioResult<&Asset> {
        match selector {
            Selector::Asset { mode, kind, id } => {
                self.select(mode.name(), kind.map(Kind::name), id)
            }
            Selector::MusicCue(cue) => self.select_cue(cue),
        }
    }

    pub fn select(&self, mode: &str, kind: Option<&str>, id: &str) -> AudioResult<&Asset> {
        let numeric = id.strip_prefix("0x").map_or_else(
            || id.parse::<usize>().ok(),
            |hex| usize::from_str_radix(hex, 16).ok(),
        );
        let matches: Vec<_> = self
            .assets
            .iter()
            .filter(|asset| {
                asset.matches_mode(mode)
                    && kind.is_none_or(|kind| asset.kind() == kind)
                    && (asset.id == id
                        || numeric.is_some_and(|number| asset.numeric_id() == Some(number)))
            })
            .collect();
        match matches.as_slice() {
            [asset] => Ok(asset),
            [] => Err(AudioError::new(
                AudioErrorKind::NotFound,
                format!("no asset matches {id:?} in selected mode/kind"),
            )),
            _ => Err(AudioError::new(
                AudioErrorKind::Ambiguous,
                format!(
                    "ambiguous ID {id:?}: {} matches; use one of the source-qualified IDs {}",
                    matches.len(),
                    matches
                        .iter()
                        .map(|a| a.id.as_str())
                        .collect::<Vec<_>>()
                        .join(", ")
                ),
            )),
        }
    }

    fn append(&mut self, source: &str, media: &MediaImage) -> Result<()> {
        match media {
            MediaImage::Emi(image) => self.append_emi(source, image),
            MediaImage::Xa(image) => self.append_xa(source, image),
        }
    }

    fn append_emi(&mut self, source: &str, image: &ArchiveImage) -> Result<()> {
        let mut inventory = Source::new(source, "emi", image.bytes());
        for (entry, data) in image.entries().iter().enumerate() {
            inventory.entries.push(Entry {
                id: entry_id(source, entry),
                entry,
                file_type: data.file_type,
                offset: data.offset,
                bytes: data.size,
                load_argument: data.ram_ptr,
                body_sha256: if data.file_type == 7 {
                    Some(sha256_hex(image.entry(entry)?))
                } else {
                    None
                },
                auxiliary_records: if data.file_type == 8
                    && data.size > 0
                    && data.size <= 1024
                    && data.size.is_multiple_of(4)
                {
                    Some(image.entry(entry)?.as_chunks::<4>().0.to_vec())
                } else {
                    None
                },
            });
        }
        let candidates = |file_type| {
            inventory
                .entries
                .iter()
                .filter(|e| e.file_type == file_type)
                .map(|e| e.id.clone())
                .collect::<Vec<_>>()
        };
        for entry in &inventory.entries {
            let bytes = image.entry(entry.entry)?;
            match entry.file_type {
                6 => {
                    let bank =
                        Bank::parse(bytes).map_err(|e| format!("entry {}: {e}", entry.entry))?;
                    for sample in &bank.samples {
                        self.push(
                            source,
                            Some(entry.entry),
                            format!("{}/sample={}", entry.id, sample.sample_id),
                            AssetData::Sample {
                                bank: entry.id.clone(),
                                metadata: sample.clone(),
                            },
                        );
                    }
                    self.push(
                        source,
                        Some(entry.entry),
                        entry.id.clone(),
                        AssetData::Bank {
                            header_sha256: sha256_hex(bytes),
                            body_candidates: candidates(7),
                            content: None,
                            physical_samples: (0..usize::from(bank.declared_programs))
                                .map(|block| {
                                    std::array::from_fn(|tone| {
                                        let at = 0x820 + block * 512 + tone * 32 + 22;
                                        u16::from_le_bytes([bytes[at], bytes[at + 1]])
                                    })
                                })
                                .collect(),
                            metadata: bank,
                        },
                    );
                }
                9 | 10 => {
                    let song = SequenceSet::parse(bytes)
                        .map_err(|e| format!("entry {}: {e}", entry.entry))?;
                    for sequence in &song.sequences {
                        self.push(
                            source,
                            Some(entry.entry),
                            format!("{}/sequence={}", entry.id, sequence.sequence_index),
                            AssetData::Sequence {
                                song: entry.id.clone(),
                                metadata: sequence.clone(),
                            },
                        );
                    }
                    self.push(
                        source,
                        Some(entry.entry),
                        entry.id.clone(),
                        AssetData::Song {
                            bank_candidates: candidates(6),
                            metadata: song,
                        },
                    );
                }
                _ => {}
            }
        }
        self.sources.push(inventory);
        Ok(())
    }

    pub(crate) fn from_xa(source: &str, image: &XaImage) -> Result<Self> {
        let mut catalog = Self::empty();
        catalog.append_xa(source, image)?;
        Ok(catalog)
    }

    fn append_xa(&mut self, source: &str, image: &XaImage) -> Result<()> {
        let mut streams = BTreeMap::new();
        for sector in image.sectors().iter().filter(|s| s.is_audio()) {
            let stream = streams
                .entry((sector.file, sector.channel, sector.coding))
                .or_insert_with(|| XaStream {
                    file: sector.file,
                    channel: sector.channel,
                    coding: sector.coding,
                    channels: match sector.coding & 3 {
                        0 => Some(1),
                        1 => Some(2),
                        _ => None,
                    },
                    sample_rate: match sector.coding >> 2 & 3 {
                        0 => Some(37800),
                        1 => Some(18900),
                        _ => None,
                    },
                    bits_per_sample: match sector.coding >> 4 & 3 {
                        0 => Some(4),
                        1 => Some(8),
                        _ => None,
                    },
                    sector_ranges: Vec::new(),
                    eof_sectors: Vec::new(),
                    cue_boundaries: "unresolved",
                });
            if let Some(last) = stream
                .sector_ranges
                .last_mut()
                .filter(|r| r.end_exclusive == sector.index)
            {
                last.end_exclusive += 1;
            } else {
                stream.sector_ranges.push(SectorRange {
                    start: sector.index,
                    end_exclusive: sector.index + 1,
                });
            }
            if sector.submode & 0x80 != 0 {
                stream.eof_sectors.push(sector.index);
            }
        }
        for stream in streams.into_values() {
            let (Some(first), Some(last)) =
                (stream.sector_ranges.first(), stream.sector_ranges.last())
            else {
                return Err("audio stream has no physical sectors".into());
            };
            let (first, end) = (first.start, last.end_exclusive);
            let id = format!(
                "{}#stream={}/channel={}/coding={:02x}/sectors={first}..{end}",
                escape_source(source),
                stream.file,
                stream.channel,
                stream.coding
            );
            self.push(source, None, id, AssetData::XaStream(stream));
        }
        self.sources.push(Source::new(source, "xa", image.bytes()));
        Ok(())
    }

    fn push(&mut self, source: &str, entry: Option<usize>, id: String, data: AssetData) {
        self.assets.push(Asset {
            id,
            source: source.into(),
            entry,
            game_bank_id: None,
            game_song_ids: Vec::new(),
            content_type: "unresolved",
            roles: Vec::new(),
            data,
        });
    }
}

impl Source {
    fn new(name: &str, container: &'static str, bytes: &[u8]) -> Self {
        Self {
            source: name.into(),
            bytes: bytes.len(),
            container,
            entries: Vec::new(),
            sha256: Some(sha256_hex(bytes)),
        }
    }
}

fn entry_id(source: &str, entry: usize) -> String {
    format!("{}#entry={entry}", escape_source(source))
}

pub(crate) fn escape_source(source: &str) -> String {
    source.replace('%', "%25").replace('#', "%23")
}
