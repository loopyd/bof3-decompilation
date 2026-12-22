use crate::{
    Result,
    catalog::model::{Asset, AssetData, Catalog, Report},
    digest::sha256_hex,
    interchange::midi::Midi,
    sequence::{
        Sequence,
        midi::{self, Purpose},
        timeline::{Limits, Timeline},
    },
    soundfont::{bank as binding, envelope},
    voice::tuning::Reference,
};
use emi_ex_v2::image::ArchiveImage;
use serde::Serialize;
use std::{collections::BTreeMap, io::Cursor};

pub(crate) const LIMITATIONS: &[&str] = &[
    "explicit inspection approximations: note-on tuning executes the original US routine, but complete game scheduling and PC/PSX audio equivalence are not verified",
    "SF2 gain targets RustySynth 1.3.6 at the recorded unity/center context; envelopes fit the published SPU model; reverb is deliberately dry",
    "MIDI retains source programs and controller/bend values, but standard SF2 dynamic gain/pan and persistent channel bends do not reproduce tone-local and existing-voice-only game behavior",
    "initial programs equal their channel indices, as in the original US SEP initializer; channel volume/expression are full scale and pan is centered; other gameplay overrides remain unmodeled",
    "fixed PCM sample loops may approximate continuing ADPCM history; each independent sequence expands controller loops separately and must be rendered once",
];

#[derive(Debug, Serialize)]
pub struct SongReport {
    pub id: String,
    pub path: String,
    pub bank: String,
    pub source_sha256: String,
    pub soundfont_sha256: String,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub pitch_context: Option<crate::voice::tuning::RuntimeContext>,
    pub sequences: Vec<SequenceReport>,
    #[serde(skip_serializing_if = "Vec::is_empty")]
    pub playback_approximations: Vec<String>,
}
#[derive(Debug, Serialize)]
pub struct SequenceReport {
    pub id: String,
    pub sequence_index: usize,
    pub sequence_id: u16,
    pub path: String,
    pub sha256: String,
    pub game_song_ids: Vec<u16>,
    pub generated_setup_events: usize,
    pub translation: midi::Report,
}

pub(crate) struct Song<'a> {
    pub entry: usize,
    pub sequences: &'a [Sequence],
    pub soundfont: Vec<u8>,
    pub report: SongReport,
    pub binding: binding::Report,
}

pub(crate) struct Track {
    pub bytes: Vec<u8>,
    pub midi: Midi,
    pub timeline: Timeline,
    pub report: SequenceReport,
}

pub(crate) fn prepare<'a>(
    catalog: &Catalog,
    song: &'a Asset,
    image: &ArchiveImage,
    mapping: &Report,
    reference: &mut Reference,
    envelopes: &mut BTreeMap<(u16, u16), envelope::Fit>,
) -> Result<Song<'a>> {
    let AssetData::Song {
        metadata: sequences,
        bank_candidates,
    } = &song.data
    else {
        return Err("music extract: expected a song".into());
    };
    let [bank_id] = bank_candidates.as_slice() else {
        return Err(format!(
            "{}: music extraction requires exactly one resolved bank",
            song.id
        )
        .into());
    };
    let bank_asset = catalog
        .assets
        .iter()
        .find(|a| a.id == *bank_id)
        .ok_or("music extract: mapped bank missing")?;
    if bank_asset.source != song.source {
        return Err("music extract: mapped bank and song belong to different sources".into());
    }
    let prepared = super::bank::prepare(catalog, bank_asset, image, mapping, reference, envelopes)?;
    let entry = song.entry.ok_or("music extract: song entry absent")?;
    let folder = format!("songs/{}/song-{entry}", sha256_hex(song.source.as_bytes()));
    let report = SongReport {
        pitch_context: prepared.report.pitch_context,
        id: song.id.clone(),
        path: format!("{folder}/song.xml"),
        bank: prepared.report.bank,
        source_sha256: prepared.report.source_sha256,
        soundfont_sha256: prepared.report.soundfont_sha256,
        sequences: Vec::new(),
        playback_approximations: prepared.report.playback_approximations,
    };
    Ok(Song {
        entry,
        sequences: &sequences.sequences,
        soundfont: prepared.soundfont,
        report,
        binding: prepared.binding,
    })
}

pub(crate) fn translate(
    catalog: &Catalog,
    song: &Asset,
    sequence: &Sequence,
    bytes: &[u8],
    loops: u32,
    purpose: Purpose,
) -> Result<Track> {
    let mut translated = midi::translate_for(
        sequence,
        bytes,
        &Limits {
            infinite_traversals: loops,
            ..Default::default()
        },
        purpose,
    )
    .map_err(|e| format!("{} sequence {}: {e}", song.id, sequence.sequence_index))?;
    let setup = midi::initialize_channels(&mut translated)?;
    let midi = translated.midi.to_bytes()?;
    if Midi::from_bytes(&midi)?.to_bytes()? != midi {
        return Err("music extract: MIDI round-trip verification failed".into());
    }
    rustysynth::MidiFile::new(&mut Cursor::new(&midi))?;
    let sequence_asset = catalog
        .assets
        .iter()
        .find(|asset| {
            matches!(&asset.data, AssetData::Sequence { song: parent, metadata }
            if parent == &song.id && metadata.sequence_index == sequence.sequence_index)
        })
        .ok_or("music extract: sequence identity missing")?;
    let report = SequenceReport {
        id: sequence_asset.id.clone(),
        sequence_index: sequence.sequence_index,
        sequence_id: sequence.sequence_id,
        path: format!("sequence-{:03}.mid", sequence.sequence_index),
        sha256: sha256_hex(&midi),
        game_song_ids: sequence_asset.game_song_ids.clone(),
        generated_setup_events: setup,
        translation: translated.report,
    };
    Ok(Track {
        bytes: midi,
        midi: translated.midi,
        timeline: translated.timeline,
        report,
    })
}
