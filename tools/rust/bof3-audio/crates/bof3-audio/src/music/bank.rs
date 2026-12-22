use crate::{
    AudioError, AudioErrorKind, Result,
    archive::MediaImage,
    catalog::{self, Asset, AssetData, Catalog, SourceInput, media},
    digest::sha256_hex,
    interchange::members::Outputs,
    machine::{
        driver::Image,
        spu::voice::envelope::{Model, Registers},
    },
    soundfont::{
        bank::{self as binding, Gain, ToneContext},
        envelope, gain,
    },
    voice::tuning::{Reference, RuntimeContext},
};
use emi_ex_v2::image::ArchiveImage;
use serde::Serialize;
use std::collections::{BTreeMap, btree_map::Entry};

pub(crate) const SCHEMA: &str = "bof3.soundfont-extract-report/v1";

#[derive(Debug, Clone, Default)]
pub struct Options<'a> {
    pub id: Option<String>,
    pub pitch_context: Option<&'a [u8]>,
    pub allow_approximations: bool,
}

#[derive(Debug, Serialize)]
pub struct Report {
    pub schema: &'static str,
    pub output: String,
    pub bank: String,
    pub source_sha256: String,
    pub soundfont_sha256: String,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub pitch_context: Option<RuntimeContext>,
    pub playback_approximations: Vec<String>,
}

pub(super) struct Prepared {
    pub soundfont: Vec<u8>,
    pub report: Report,
    pub binding: binding::Report,
}

pub(super) fn prepare(
    catalog: &Catalog,
    bank_asset: &Asset,
    image: &ArchiveImage,
    mapping: &catalog::Report,
    reference: &mut Reference,
    envelopes: &mut BTreeMap<(u16, u16), envelope::Fit>,
) -> Result<Prepared> {
    let bank_id = &bank_asset.id;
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
        .find(|s| s.source == bank_asset.source)
        .ok_or("music extract: source absent")?;
    let hash = sha256_hex(image.bytes());
    if source.sha256.as_deref() != Some(&hash) {
        return Err(format!("{}: source changed after inventory", bank_asset.source).into());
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
    let bound = binding::bind_archive(
        binding::Identity {
            source: bank_asset.source.clone(),
            header_entry,
            body_entry,
            game_bank_id: slot,
        },
        image,
        &mapping.layouts,
        &contexts,
        &options,
    )
    .map_err(|error| format!("music bank {bank_id}: {error}"))?;
    let report = Report {
        schema: SCHEMA,
        output: String::new(),
        bank: bank_id.clone(),
        source_sha256: hash,
        soundfont_sha256: sha256_hex(&bound.bytes),
        pitch_context: reference.runtime_context().cloned(),
        playback_approximations: bound.playback_approximations,
    };
    Ok(Prepared {
        soundfont: bound.bytes,
        binding: bound.report,
        report,
    })
}

pub(crate) fn export(
    sources: &[SourceInput<'_>],
    options: &Options<'_>,
    files: &mut Outputs,
) -> Result<Report> {
    if !options.allow_approximations {
        return Err("SoundFont export requires explicit --allow-approximations for gain, envelopes, reverb, pitch stops and fixed loops".into());
    }
    let driver = Image::embedded()?;
    let catalog = Catalog::mapped(sources, &driver)?;
    let bank = if let Some(id) = &options.id {
        catalog.select("music", Some("bank"), id)?
    } else {
        let mut banks = catalog
            .assets
            .iter()
            .filter(|asset| matches!(asset.data, AssetData::Bank { .. }));
        let bank = banks.next().ok_or_else(|| {
            AudioError::new(
                AudioErrorKind::NotFound,
                "SoundFont export: no bank in selected sources",
            )
        })?;
        if banks.next().is_some() {
            return Err(AudioError::new(
                AudioErrorKind::Ambiguous,
                "SoundFont export: multiple banks, specify a bank ID",
            )
            .into());
        }
        bank
    };
    let MediaImage::Emi(image) = media(sources, &bank.source)? else {
        return Err("SoundFont export requires an EMI bank".into());
    };
    let mapping = catalog.mapping()?;
    let mut reference = Reference::from_driver(&driver, options.pitch_context)?;
    let prepared = prepare(
        &catalog,
        bank,
        &image,
        mapping,
        &mut reference,
        &mut BTreeMap::new(),
    )?;
    let document = super::document::soundfont(&prepared, &image, mapping)?;
    files.add("bank.sf2", prepared.soundfont)?;
    files.add("soundfont.xml", document)?;
    files.add("extract.json", serde_json::to_vec_pretty(&prepared.report)?)?;
    Ok(prepared.report)
}
