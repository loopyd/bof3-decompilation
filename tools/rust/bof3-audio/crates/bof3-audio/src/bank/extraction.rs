use crate::{
    catalog::{SourceInput, media},
    interchange::members::Outputs,
};

use crate::{
    Result,
    archive::MediaImage,
    catalog::model::Asset,
    catalog::model::AssetData,
    catalog::model::{Catalog, Role},
    codec::adpcm,
    digest::sha256_hex,
    document::xml,
    interchange::wave,
    machine::driver::Image,
};
use serde::Serialize;
use std::{collections::BTreeSet, fmt::Write as _};

#[derive(Debug, Clone, serde::Deserialize)]
#[serde(deny_unknown_fields)]
pub struct Options {
    pub id: Option<String>,
    pub role: Option<String>,
    pub reference_rate: u32,
}

#[derive(Debug, Serialize)]
pub struct Selection {
    pub bank: String,
    pub roles: Vec<Role>,
}

#[derive(Debug, Serialize)]
pub struct Report {
    pub schema: &'static str,
    pub output: String,
    pub archives: usize,
    pub preserved_archives: usize,
    pub banks: usize,
    pub samples: usize,
    pub pcm_frames: usize,
    pub approximate_loops: usize,
    pub reference_rate: u32,
    pub selection_role: Option<String>,
    pub selected_banks: Vec<Selection>,
    pub assumptions: Vec<&'static str>,
}

pub(crate) fn banks(
    sources: &[SourceInput<'_>],
    options: &Options,
    files: &mut Outputs,
) -> Result<Report> {
    // A custom reference rate represents a register context, not resampling or
    // an intrinsic VAB sample rate. Keep the exact SPU register representable.
    reference_pitch(options.reference_rate)?;
    if options.role.as_deref().is_some_and(|role| role != "sfx") {
        return Err("bank extract supports only --type sfx; select observed vocal cues through index/query and extract their qualified XA cue IDs".into());
    }
    let driver = Image::embedded()?;
    let mut catalog = Catalog::mapped(sources, &driver)?;
    if let Some(role) = &options.role {
        catalog.assets.retain(|asset| {
            asset.kind() != "bank" || asset.roles.iter().any(|evidence| evidence.role == role)
        });
    }
    let mapping = catalog.mapping()?;
    let selected = if let Some(id) = &options.id {
        vec![catalog.select("audio", Some("bank"), id)?]
    } else {
        catalog
            .assets
            .iter()
            .filter(|asset| asset.kind() == "bank")
            .collect()
    };
    let preserved = catalog
        .sources
        .iter()
        .filter(|source| {
            options.id.is_none()
                && options.role.is_none()
                && source.container == "emi"
                && !catalog
                    .assets
                    .iter()
                    .any(|asset| asset.source == source.source)
        })
        .collect::<Vec<_>>();
    if selected.is_empty() && preserved.is_empty() {
        return Err("extract: no banks match the selected sources and role".into());
    }
    let mut root = format!(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<audio schema=\"{}\" mode=\"audio\" kind=\"bank\">\n",
        super::manifest::ROOT_SCHEMA
    );
    let mut report = Report {
        schema: "bof3.audio-extract-report/v2",
        output: String::new(),
        archives: 0,
        preserved_archives: preserved.len(),
        banks: 0,
        samples: 0,
        pcm_frames: 0,
        approximate_loops: 0,
        reference_rate: options.reference_rate,
        selection_role: options.role.clone(),
        selected_banks: Vec::new(),
        assumptions: vec![
            "WAV rate is an export reference context; VAB samples have no universal playback rate",
            "WAV unity note 60 is an export convention; original tone center/shift and key ranges are recorded separately",
            "fixed PCM loops with pcm_repeat_is_stable=false approximate continuing ADPCM predictor history",
            "bank roles identify source-qualified dispatcher references; a selected bank retains every sample, including samples with unresolved roles",
            "bank loader song IDs use each preserved source alone; other supplied archives do not change that export context",
            "active layout, gameplay note/voice context and accepted playback remain unresolved",
            "XML includes full original EMI bytes; unfiltered roots also preserve supplied EMI files without audio assets; these snapshots do not establish an audio role",
        ],
    };
    let mut paths = BTreeSet::new();
    let mut included = BTreeSet::new();
    for asset in selected {
        let source = catalog
            .sources
            .iter()
            .find(|source| source.source == asset.source)
            .ok_or("bank source missing from catalog")?;
        let media = media(sources, &asset.source)?;
        let hash = sha256_hex(media.bytes());
        if source.sha256.as_deref() != Some(&hash) {
            return Err(format!("{}: source changed after inventory", asset.source).into());
        }
        let MediaImage::Emi(image) = &media else {
            return Err("bank source is not EMI".into());
        };
        included.insert(&asset.source);
        let entry = asset.entry.ok_or("bank header entry missing")?;
        let folder = format!("banks/{}/bank-{entry}", sha256_hex(asset.source.as_bytes()));
        if !paths.insert(folder.clone()) {
            return Err("duplicate bank output path".into());
        }
        let AssetData::Bank {
            content,
            metadata,
            header_sha256,
            ..
        } = &asset.data
        else {
            return Err("bank selection resolved to a different asset kind".into());
        };
        let content = content.as_ref().ok_or_else(|| format!("{}: extraction requires exactly one verified, sufficiently sized bank body; inspect map diagnostics", asset.id))?;
        let body_entry = source
            .entries
            .iter()
            .find(|entry| entry.id == content.body_entry)
            .ok_or("resolved bank body entry missing")?;
        let body = image.entry(body_entry.entry)?;
        if sha256_hex(image.entry(entry)?) != *header_sha256
            || sha256_hex(body) != content.body_sha256
        {
            return Err("bank payload changed after mapping".into());
        }
        let mut manifest = String::from("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
        writeln!(
            manifest,
            "<bank schema=\"bof3.audio-bank/v1\" id=\"{}\" source=\"{}\" header_entry=\"{entry}\" body_entry=\"{}\" game_bank_id=\"{}\" content_type=\"unresolved\">",
            xml::attribute(&asset.id)?,
            xml::attribute(&asset.source)?,
            body_entry.entry,
            super::manifest::bank_id(asset.game_bank_id)
        )?;
        writeln!(
            manifest,
            "<runtime profile=\"{}\" executable_sha256=\"{}\" pitch_entry=\"{}\" pitch_table=\"{}\" playback_context=\"unresolved\"/>",
            mapping.profile.id,
            mapping.profile.exe_sha256,
            mapping.profile.pitch_entry,
            mapping.profile.pitch_table
        )?;
        writeln!(
            manifest,
            "<export reference_rate=\"{}\" reference_pitch_register=\"{}\" midi_unity_note=\"60\" channels=\"1\" rate_context=\"export_reference_only\"/>",
            options.reference_rate,
            reference_pitch(options.reference_rate)?
        )?;
        let association = mapping
            .associations
            .iter()
            .find(|a| a.bank == asset.id)
            .ok_or("bank loader association missing")?;
        writeln!(
            manifest,
            "<loader load_slot=\"{}\" active_layout=\"unresolved\">",
            association.load_slot
        )?;
        for layout in &mapping.layouts {
            let slot = layout
                .slots
                .get(usize::try_from(association.load_slot)?)
                .ok_or("bank load slot exceeds verified layout")?;
            writeln!(
                manifest,
                "<possible_layout selector=\"{}\"{}/>",
                layout.selector,
                xml::attributes(slot, &[])?
            )?;
        }
        for auxiliary in &association.auxiliary_entries {
            writeln!(
                manifest,
                "<auxiliary id=\"{}\"/>",
                xml::attribute(auxiliary)?
            )?;
        }
        for song in &association.songs {
            let game_song_ids = mapping
                .music
                .source_cues
                .get(song)
                .ok_or("associated song missing")?;
            writeln!(manifest, "<song id=\"{}\">", xml::attribute(song)?)?;
            for cue in game_song_ids {
                writeln!(manifest, "<game_song id=\"{cue}\"/>")?;
            }
            manifest.push_str("</song>\n");
        }
        manifest.push_str("</loader>\n");
        writeln!(
            manifest,
            "<metadata{}>",
            xml::attributes(metadata, &["programs", "samples", "diagnostics"])?
        )?;
        for program in &metadata.programs {
            writeln!(
                manifest,
                "<program{}>",
                xml::attributes(program, &["tones"])?
            )?;
            for tone in &program.tones {
                writeln!(manifest, "<tone{}/>", xml::attributes(tone, &[])?)?;
            }
            manifest.push_str("</program>\n");
        }
        for diagnostic in &metadata.diagnostics {
            writeln!(
                manifest,
                "<diagnostic message=\"{}\"/>",
                xml::attribute(diagnostic)?
            )?;
        }
        manifest.push_str("</metadata>\n<samples>\n");
        for sample in &metadata.samples {
            let end = sample
                .body_offset
                .checked_add(sample.encoded_bytes)
                .ok_or("sample range overflow")?;
            let encoded = body
                .get(sample.body_offset..end)
                .ok_or("sample exceeds body")?;
            let decoded = adpcm::decode_sample(encoded)
                .map_err(|e| format!("{} sample {}: {e}", asset.id, sample.sample_id))?;
            let mut wav = wave::Wave::new(1, options.reference_rate, decoded.pcm)?;
            let mut sampler = wave::Sampler::new(options.reference_rate, 60)?;
            if let Some(loop_) = decoded.sample_loop {
                sampler.loops.push(wave::SampleLoop::forward(
                    u32::try_from(loop_.start_frame)?,
                    u32::try_from(loop_.end_frame_exclusive)?,
                )?);
                if !loop_.pcm_repeat_is_stable {
                    report.approximate_loops += 1;
                }
            }
            wav.sampler = Some(sampler);
            let wav_bytes = wav.to_bytes()?;
            let name = format!("sample-{:03}.wav", sample.sample_id);
            let check = wave::Wave::from_bytes(&wav_bytes)?;
            if check.pcm != wav.pcm || check.to_bytes()? != wav_bytes {
                return Err(format!("{}: WAV read-back verification failed", asset.id).into());
            }
            let termination = serde_json::to_value(decoded.termination)?;
            writeln!(
                manifest,
                "<sample{} path=\"{name}\" encoded_sha256=\"{}\" wav_sha256=\"{}\" frames=\"{}\" decoded_bytes=\"{}\" trailing_bytes=\"{}\" termination=\"{}\">",
                xml::attributes(sample, &[])?,
                sha256_hex(encoded),
                sha256_hex(&wav_bytes),
                wav.frames(),
                decoded.decoded_bytes,
                decoded.trailing_bytes,
                termination.as_str().ok_or("termination must be a string")?
            )?;
            if let Some(loop_) = decoded.sample_loop {
                writeln!(manifest, "<sample_loop{}/>", xml::attributes(&loop_, &[])?)?;
            }
            manifest.push_str("</sample>\n");
            files.add(format!("{folder}/{name}"), wav_bytes)?;
            report.samples += 1;
            report.pcm_frames += wav.frames();
        }
        manifest.push_str("</samples>\n");
        // Full bytes are intentionally local to every bank folder so an isolated
        // folder can later reconstruct its source, including unrelated content.
        writeln!(
            manifest,
            "<preservation encoding=\"hex\" scope=\"entire_source_archive\" bytes=\"{}\" sha256=\"{hash}\">{}</preservation>\n</bank>",
            image.bytes().len(),
            xml::hex(image.bytes())
        )?;
        files.add(format!("{folder}/bank.xml"), manifest)?;
        write_root_bank(&mut root, asset, &folder, &hash)?;
        report.selected_banks.push(Selection {
            bank: asset.id.clone(),
            roles: asset.roles.clone(),
        });
        report.banks += 1;
    }
    report.archives = included.len() + preserved.len();
    for source in preserved {
        let media = media(sources, &source.source)?;
        let hash = sha256_hex(media.bytes());
        if source.sha256.as_deref() != Some(&hash) {
            return Err(format!("{}: source changed after inventory", source.source).into());
        }
        let MediaImage::Emi(image) = media else {
            return Err("preserved source is not EMI".into());
        };
        writeln!(
            root,
            "<archive source=\"{}\" source_sha256=\"{hash}\"><preservation encoding=\"hex\" scope=\"entire_source_archive\" bytes=\"{}\" sha256=\"{hash}\">{}</preservation></archive>",
            xml::attribute(&source.source)?,
            image.bytes().len(),
            xml::hex(image.bytes())
        )?;
    }
    root.push_str("</audio>\n");
    files.add("audio.xml", root)?;
    Ok(report)
}

fn write_root_bank(root: &mut String, asset: &Asset, folder: &str, hash: &str) -> Result<()> {
    writeln!(
        root,
        "<bank id=\"{}\" path=\"{folder}/bank.xml\" source_sha256=\"{hash}\"/>",
        xml::attribute(&asset.id)?
    )?;
    Ok(())
}

pub(crate) fn reference_pitch(rate: u32) -> Result<u16> {
    let numerator = u64::from(rate) * 4096;
    if rate == 0 || numerator % 44100 != 0 || numerator / 44100 > 0x3fff {
        return Err("reference rate must correspond exactly to a nonzero 14-bit SPU pitch register (e.g. 22050 or 44100 Hz)".into());
    }
    Ok((numerator / 44100) as u16)
}
