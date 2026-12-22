use crate::{
    Result,
    catalog::model::{Asset, AssetData, Catalog, Report},
    digest::sha256_hex,
    interchange::midi::Midi,
    machine::spu::voice::envelope::{Model, Registers},
    sequence::{
        Sequence,
        midi::{self, Purpose},
        timeline::{Limits, Timeline},
    },
    soundfont::{
        bank::{self as binding, Gain, ToneContext},
        envelope, gain,
    },
    voice::tuning::Reference,
};
use emi_ex_v2::image::ArchiveImage;
use serde::Serialize;
use std::{
    collections::{BTreeMap, btree_map::Entry},
    io::Cursor,
};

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
    let AssetData::Bank {
        metadata: bank,
        content: Some(content),
        ..
    } = &bank_asset.data
    else {
        return Err(format!("{bank_id}: verified bank body required").into());
    };
    let source = catalog
        .sources
        .iter()
        .find(|s| s.source == song.source)
        .ok_or("music extract: source absent")?;
    let hash = sha256_hex(image.bytes());
    if source.sha256.as_deref() != Some(&hash) {
        return Err(format!("{}: source changed after inventory", song.source).into());
    }
    let header_entry = bank_asset
        .entry
        .ok_or("music extract: bank header entry absent")?;
    let body_entry = source
        .entries
        .iter()
        .find(|e| e.id == content.body_entry)
        .ok_or("music extract: bank body entry absent")?
        .entry;
    let mut contexts = Vec::new();
    for program in &bank.programs {
        for tone in &program.tones {
            let pair = (tone.adsr1, tone.adsr2);
            let fit = match envelopes.entry(pair) {
                Entry::Occupied(entry) => entry.into_mut(),
                Entry::Vacant(entry) => entry.insert(envelope::fit(
                    Registers {
                        adsr1: pair.0,
                        adsr2: pair.1,
                    },
                    Model::Published,
                    &envelope::Probe::default(),
                )?),
            };
            contexts.push(ToneContext::from_reference(
                reference,
                program.program,
                tone,
                44100,
                Gain::from_bank(bank, program, tone, gain::Model::RustySynth136)?,
                fit.clone(),
            )?);
        }
    }
    let slot = mapping
        .associations
        .iter()
        .find(|link| link.bank == *bank_id)
        .ok_or("music extract: local bank slot unresolved")?
        .load_slot;
    let options = binding::Options {
        sf2_bank: 0,
        percussion_alias: true,
        sample_rate: 44100,
        allow_predictor_loop_approximation: true,
        allow_stopped_pitch_approximation: true,
        reverb: Some(binding::ReverbApproximation {
            send_tenths_percent: 0,
            provenance:
                "Explicit dry inspection approximation; game reverb preset/depth are not recovered"
                    .into(),
        }),
    };
    let bound = binding::bind(
        binding::Identity {
            source: song.source.clone(),
            header_entry,
            body_entry,
            game_bank_id: slot,
        },
        image.entry(header_entry)?,
        image.entry(body_entry)?,
        &contexts,
        &options,
    )
    .map_err(|error| format!("{} bank {bank_id}: {error}", song.id))?;
    let entry = song.entry.ok_or("music extract: song entry absent")?;
    let folder = format!("songs/{}/song-{entry}", sha256_hex(song.source.as_bytes()));
    let report = SongReport {
        pitch_context: reference.runtime_context().cloned(),
        id: song.id.clone(),
        path: format!("{folder}/song.xml"),
        bank: bank_id.clone(),
        source_sha256: hash,
        soundfont_sha256: sha256_hex(&bound.bytes),
        sequences: Vec::new(),
        playback_approximations: bound
            .report
            .diagnostics
            .iter()
            .filter(|s| s.contains("stopped-pitch keys") || s.starts_with("Zero-tone VAB programs"))
            .cloned()
            .collect(),
    };
    Ok(Song {
        entry,
        sequences: &sequences.sequences,
        soundfont: bound.bytes,
        report,
        binding: bound.report,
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
