use super::song::{self, SongReport};
use crate::{
    Result,
    catalog::model::{Asset, Catalog},
    digest::sha256_hex,
    document::{manifest, xml},
    render::pc,
    sequence::midi::Purpose,
    soundfont::{bank as binding, envelope},
    voice::tuning::Reference,
};
use emi_ex_v2::image::ArchiveImage;
use serde::Serialize;
use std::{collections::BTreeMap, fmt::Write as _, io::Cursor};

pub(super) fn limitations() -> Vec<&'static str> {
    let mut limits = song::LIMITATIONS.to_vec();
    limits.push("original archive bytes and complete binding/timeline evidence are retained in each song.xml; packing supports source-representable edits, while native timing and PCM fidelity remain unverified");
    limits
}

pub(crate) struct Prepared {
    pub document: String,
    pub files: BTreeMap<String, Vec<u8>>,
    pub report: SongReport,
    pub binding: binding::Report,
}

pub(crate) struct Selection {
    pub loops: u32,
    pub sequence: Option<usize>,
}

pub(super) fn soundfont(
    prepared: &super::bank::Prepared,
    image: &ArchiveImage,
    mapping: &crate::catalog::Report,
) -> Result<String> {
    let report = &prepared.report;
    rustysynth::SoundFont::new(&mut Cursor::new(&prepared.soundfont))?;
    let mut document = format!(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<soundfont schema=\"bof3.soundfont/v1\" id=\"{}\" source=\"{}\">\n",
        xml::attribute(&report.bank)?,
        xml::attribute(&prepared.binding.identity.source)?,
    );
    runtime(&mut document, mapping, report.pitch_context.as_ref())?;
    document.push_str("<export approximations=\"explicitly_allowed\" sample_rate=\"44100\" gain_model=\"rustysynth_1_3_6\" envelope_model=\"published\" reverb_send=\"0\" empty_programs=\"silent\"/>\n");
    write_bank(
        &mut document,
        &report.bank,
        &prepared.binding,
        &report.soundfont_sha256,
    )?;
    preserve(&mut document, image, &report.source_sha256, "soundfont")?;
    Ok(document)
}

fn runtime(
    document: &mut String,
    mapping: &crate::catalog::Report,
    context: Option<&crate::voice::tuning::RuntimeContext>,
) -> Result<()> {
    writeln!(
        document,
        "<runtime profile=\"{}\" executable_sha256=\"{}\" complete_playback=\"unverified\"/>",
        mapping.profile.id, mapping.profile.exe_sha256
    )?;
    if let Some(context) = context {
        write_json(document, "pitch_context", context)?;
    }
    Ok(())
}

fn preserve(document: &mut String, image: &ArchiveImage, hash: &str, root: &str) -> Result<()> {
    writeln!(
        document,
        "<preservation encoding=\"hex\" scope=\"entire_source_archive\" bytes=\"{}\" sha256=\"{hash}\">{}</preservation>\n</{root}>",
        image.bytes().len(),
        xml::hex(image.bytes())
    )?;
    manifest::parse(document, Default::default())?;
    Ok(())
}

pub(crate) fn prepare_selection(
    catalog: &Catalog,
    song: &Asset,
    image: &ArchiveImage,
    mapping: &crate::catalog::model::Report,
    reference: &mut Reference,
    envelopes: &mut BTreeMap<(u16, u16), envelope::Fit>,
    selection: Selection,
) -> Result<Prepared> {
    let loops = selection.loops;
    let song::Song {
        entry,
        sequences,
        soundfont,
        mut report,
        binding,
    } = song::prepare(catalog, song, image, mapping, reference, envelopes)?;
    let bank_id = &report.bank;
    let hash = &report.source_sha256;
    let font = rustysynth::SoundFont::new(&mut Cursor::new(&soundfont))?;
    let mut files = BTreeMap::from([("bank.sf2".to_owned(), soundfont)]);
    let mut document = format!(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<song schema=\"bof3.music-song/v1\" id=\"{}\" source=\"{}\" entry=\"{entry}\" bank=\"{}\">\n",
        xml::attribute(&song.id)?,
        xml::attribute(&song.source)?,
        xml::attribute(bank_id)?
    );
    runtime(&mut document, mapping, report.pitch_context.as_ref())?;
    let selection_attribute = selection
        .sequence
        .map(|index| format!(" sequence_index=\"{index}\""))
        .unwrap_or_default();
    writeln!(
        document,
        "<export{selection_attribute} approximations=\"explicitly_allowed\" sample_rate=\"44100\" gain_model=\"rustysynth_1_3_6\" envelope_model=\"published\" reverb_send=\"0\" infinite_loop_traversals=\"{}\" render_repeats=\"1\" initial_programs=\"channel_index\" empty_programs=\"silent\"/>",
        loops
    )?;
    write_bank(&mut document, bank_id, &binding, &report.soundfont_sha256)?;
    document.push_str("<sequences>\n");
    let payload = image.entry(entry)?;
    for sequence in sequences {
        if selection
            .sequence
            .is_some_and(|index| index != sequence.sequence_index)
        {
            continue;
        }
        let bytes = sequence.payload(payload)?;
        let track = song::translate(catalog, song, sequence, bytes, loops, Purpose::Editing)?;
        pc::require_presets(&pc::schedule(&track.midi, 44100)?, &font)?;
        let item = track.report;
        let name = &item.path;
        let midi_hash = &item.sha256;
        let setup = item.generated_setup_events;
        writeln!(
            document,
            "<sequence{} id=\"{}\" path=\"{name}\" sha256=\"{midi_hash}\" source_sha256=\"{}\" generated_setup_events=\"{setup}\">",
            xml::attributes(sequence, &[])?,
            xml::attribute(&item.id)?,
            sha256_hex(bytes)
        )?;
        for cue in &item.game_song_ids {
            writeln!(document, "<game_song id=\"{cue}\"/>")?;
        }
        write_json(&mut document, "translation", &item.translation)?;
        write_json(&mut document, "timeline", &track.timeline)?;
        document.push_str("</sequence>\n");
        files.insert(item.path.clone(), track.bytes);
        report.sequences.push(item);
    }
    if report.sequences.is_empty() {
        return Err("music preparation: selected sequence is absent".into());
    }
    document.push_str("</sequences>\n");
    write_json(&mut document, "limitations", &limitations())?;
    preserve(&mut document, image, hash, "song")?;
    Ok(Prepared {
        document,
        files,
        report,
        binding,
    })
}

fn write_json(xml: &mut String, name: &str, value: &impl Serialize) -> Result<()> {
    writeln!(
        xml,
        "<{name} encoding=\"json\">{}</{name}>",
        crate::document::xml::attribute(&serde_json::to_string(value)?)?
    )?;
    Ok(())
}
fn write_bank(xml: &mut String, id: &str, report: &binding::Report, hash: &str) -> Result<()> {
    writeln!(
        xml,
        "<bank id=\"{}\" header_entry=\"{}\" body_entry=\"{}\" game_bank_id=\"{}\" header_id=\"{}\"><soundfont path=\"bank.sf2\" sha256=\"{hash}\"/>",
        crate::document::xml::attribute(id)?,
        report.identity.header_entry,
        report.identity.body_entry,
        report.identity.game_bank_id,
        report.source_metadata.header_id
    )?;
    for program in &report.programs {
        writeln!(
            xml,
            "<program{}>",
            crate::document::xml::attributes(program, &["percussion_preset"])?
        )?;
        if let Some(preset) = program.percussion_preset {
            writeln!(xml, "<percussion_alias bank=\"128\" preset=\"{preset}\"/>")?;
        }
        for tone in report
            .tones
            .iter()
            .filter(|t| t.source_program == program.source_program)
        {
            let source = match &tone.sample_resolution {
                binding::SampleSource::Allocation(sample) => {
                    format!("sample_id=\"{}\"", sample.sample_id)
                }
                binding::SampleSource::DmaEnd(end) => format!(
                    "source=\"dma_end\" spu_address=\"{}\" pcm_frames=\"{}\" sf2_frames=\"{}\" sample_editable=\"false\"",
                    end.spu_address, end.pcm_frames, end.sf2_frames
                ),
            };
            writeln!(
                xml,
                "<tone index=\"{}\" raw_sample_reference=\"{}\" {source} instrument=\"{}\" source_sf2_sample=\"{}\" playback_sf2_sample=\"{}\" silent=\"{}\" zones=\"{}\"/>",
                tone.source_tone.index,
                tone.source_tone.sample_reference,
                tone.sf2_instrument,
                tone.source_sf2_sample,
                tone.sf2_sample,
                tone.silent,
                tone.zone_count
            )?;
            for key in &tone.stopped_keys {
                let sample = report
                    .silence_sample
                    .ok_or("music extract: stopped key lacks silence sample")?;
                writeln!(
                    xml,
                    "<stopped_key tone=\"{}\" key=\"{key}\" playback_sf2_sample=\"{sample}\" scope=\"key_on_only\"/>",
                    tone.source_tone.index
                )?;
            }
        }
        xml.push_str("</program>\n");
    }
    for program in &report.empty_programs {
        let instrument = report
            .empty_program_instrument
            .ok_or("music extract: empty program instrument absent")?;
        let sample = report
            .empty_program_sample
            .ok_or("music extract: empty program sample absent")?;
        writeln!(
            xml,
            "<empty_program{} instrument=\"{instrument}\" playback_sf2_sample=\"{sample}\">",
            crate::document::xml::attributes(program, &["percussion_preset"])?
        )?;
        if let Some(preset) = program.percussion_preset {
            writeln!(xml, "<percussion_alias bank=\"128\" preset=\"{preset}\"/>")?;
        }
        xml.push_str("</empty_program>\n");
    }
    for sample in &report.samples {
        writeln!(
            xml,
            "<sample sample_id=\"{}\" body_offset=\"{}\" encoded_bytes=\"{}\" sha256=\"{}\" pcm_frames=\"{}\">",
            sample.sample_id,
            sample.body_offset,
            sample.encoded_bytes,
            sample.sha256,
            sample.pcm_frames
        )?;
        if let Some(index) = sample.sf2_sample {
            writeln!(xml, "<soundfont_sample index=\"{index}\"/>")?;
        }
        xml.push_str("</sample>\n");
    }
    write_json(xml, "binding", report)?;
    xml.push_str("</bank>\n");
    Ok(())
}
