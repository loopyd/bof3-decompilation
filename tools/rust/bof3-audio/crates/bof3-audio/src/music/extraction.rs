//! Source-preserving song folders with independent MIDI sequences and paired SF2.
use crate::{
    Result,
    archive::MediaImage,
    catalog::model::{AssetData, Catalog},
    document::{manifest, xml},
    machine::driver::Image,
    music::document::SongReport,
    voice::tuning::Reference,
};
use crate::{
    catalog::{SourceInput, media},
    interchange::members::Outputs,
};
use serde::Serialize;
use std::{collections::BTreeMap, fmt::Write as _};

#[derive(Debug, Clone)]
pub struct Options<'a> {
    pub pitch_context: Option<&'a [u8]>,
    pub id: Option<String>,
    pub loops: u32,
    pub allow_approximations: bool,
}

#[derive(Debug, Serialize)]
pub struct Report {
    pub schema: &'static str,
    pub output: String,
    pub songs: Vec<SongReport>,
    pub limitations: Vec<&'static str>,
}
pub(crate) fn songs(
    sources: &[SourceInput<'_>],
    options: &Options<'_>,
    files: &mut Outputs,
) -> Result<Report> {
    if !options.allow_approximations {
        return Err("music extract: current SF2 envelope/gain/reverb, controller/bend and fixed-loop approximations require explicit --allow-approximations; complete runtime fidelity is not established".into());
    }
    if options.loops == 0 {
        return Err("music extract: --loops must be positive".into());
    }
    let driver = Image::embedded()?;
    let catalog = Catalog::mapped(sources, &driver)?;
    let mapping = catalog.mapping()?;
    let selected = if let Some(id) = &options.id {
        let kind = if id.contains("#entry=") {
            None
        } else {
            Some("song")
        };
        let asset = catalog.select("music", kind, id)?;
        match &asset.data {
            AssetData::Song { .. } => vec![(asset, None)],
            AssetData::Sequence { song, metadata } => vec![(
                catalog.select("music", Some("song"), song)?,
                Some(metadata.sequence_index),
            )],
            _ => return Err("music extract: select a song or a qualified sequence".into()),
        }
    } else {
        catalog
            .assets
            .iter()
            .filter(|a| a.kind() == "song")
            .map(|a| (a, None))
            .collect()
    };
    if selected.is_empty() {
        return Err("music extract: no songs in selected sources".into());
    }
    let context = options
        .pitch_context
        .map(crate::voice::tuning::FrozenPitchContext::from_bytes)
        .transpose()?;
    let mut reference = Reference::from_driver(&driver, context.as_ref())?;
    let mut envelopes = BTreeMap::new();
    let mut root = String::from(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<music schema=\"bof3.music-extraction/v1\">\n",
    );
    let mut report = Report {
        schema: "bof3.music-extract-report/v1",
        output: String::new(),
        songs: Vec::new(),
        limitations: crate::music::document::LIMITATIONS.to_vec(),
    };
    for (song, sequence) in selected {
        let MediaImage::Emi(image) = media(sources, &song.source)? else {
            return Err("music extract: song is not in EMI".into());
        };
        let prepared = crate::music::document::prepare_selection(
            &catalog,
            song,
            &image,
            mapping,
            &mut reference,
            &mut envelopes,
            crate::music::document::Selection {
                loops: options.loops,
                sequence,
            },
        )?;
        let (directory, _) = prepared
            .report
            .path
            .rsplit_once('/')
            .ok_or("song folder missing")?;
        for (name, bytes) in prepared.files {
            files.add(format!("{directory}/{name}"), bytes)?;
        }
        files.add(&prepared.report.path, prepared.document)?;
        writeln!(
            root,
            "<song id=\"{}\" bank=\"{}\" path=\"{}\" source_sha256=\"{}\"/>",
            xml::attribute(&prepared.report.id)?,
            xml::attribute(&prepared.report.bank)?,
            prepared.report.path,
            prepared.report.source_sha256
        )?;
        report.songs.push(prepared.report);
    }
    root.push_str("</music>\n");
    manifest::parse(&root, Default::default())?;
    files.add("music.xml", root)?;
    files.add("extract.json", serde_json::to_vec_pretty(&report)?)?;
    Ok(report)
}
