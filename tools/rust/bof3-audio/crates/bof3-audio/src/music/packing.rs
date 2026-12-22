//! Source-validated song-folder packing with bounded MIDI and SF2 bank edits.
use crate::Result;
use crate::archive::packing;
use crate::archive::packing::ArchiveReport;
use crate::archive::packing::Pending;
use crate::catalog::loader;
use crate::catalog::model::{Asset, AssetData, Catalog, Layout};
use crate::digest::sha256_hex;
use crate::document::manifest::{self, Element};
use crate::interchange::members::{Inputs, Outputs, resolve};
use crate::interchange::midi::Midi;
use crate::machine::driver::Image;
use crate::sequence::editing;
use crate::sequence::timeline::Limits;
use crate::soundfont::{envelope, packing::sample::PackedBank};
use crate::voice::tuning::Reference;
use emi_ex_v2::image::ArchiveImage;
use serde::Serialize;
use serde_json::json;
use std::collections::{BTreeMap, BTreeSet};

#[derive(Debug, Serialize)]
pub struct Report {
    pub schema: &'static str,
    pub output: String,
    pub archives: Vec<ArchiveReport>,
    pub songs: Vec<AssetReport>,
    #[serde(skip_serializing_if = "Vec::is_empty")]
    pub soundfonts: Vec<AssetReport>,
    pub limitations: Vec<&'static str>,
}

#[derive(Debug, Serialize)]
pub struct AssetReport {
    pub id: String,
    pub bank: String,
    #[serde(skip_serializing_if = "Vec::is_empty")]
    pub sequences: Vec<editing::Report>,
    pub soundfont_byte_equal: bool,
    pub soundfont: crate::soundfont::packing::sample::Report,
    pub tone_controls: crate::soundfont::packing::tone::Report,
    pub pitch_controls: crate::soundfont::packing::pitch::Report,
    pub envelope_controls: crate::soundfont::packing::envelope::Report,
    pub assignments: crate::soundfont::packing::assignment::Report,
    pub key_ranges: Vec<crate::soundfont::packing::program::KeyRangeReport>,
    pub populated_programs: Vec<crate::soundfont::packing::program::Population>,
    pub independent_instruments: Vec<crate::soundfont::packing::program::IndependentReport>,
}

pub(crate) fn pack(
    inputs: &mut Inputs<'_>,
    pitch_context: Option<&[u8]>,
    files: &mut Outputs,
) -> Result<Report> {
    let (kind, root) = if inputs.contains("soundfont.xml") {
        ("bank", "soundfont")
    } else {
        ("song", "song")
    };
    let documents = crate::music::manifest::documents(inputs)?;
    let driver = Image::embedded()?;
    let mapping_data = crate::catalog::mapping::Mapping::read(&driver)?;
    let mut reference = Reference::from_driver(&driver, pitch_context)?;
    let mut envelopes = BTreeMap::new();
    let mut pending = BTreeMap::<String, Pending>::new();
    let mut ids = BTreeSet::new();
    let mut report = Report {
        schema: "bof3.music-pack-report/v1",
        output: String::new(),
        archives: Vec::new(),
        songs: Vec::new(),
        soundfonts: Vec::new(),
        limitations: vec![
            "Existing tone instruments support PCM, shared-consistent loops, gain/pan, sample assignments, verified note-on tuning and uniform envelope tuples exactly invertible through one source ADSR field family, combined decay shift/sustain level or combined sustain rate/mode/direction. Existing audible tones may change contiguous ordered key ranges using recorded positive pitch contexts or the verified original pitch reference for new keys, together with uniform exactly invertible gain/pan, supported uniform fitted-envelope edits, verified note-on pitch edits and existing physical PCM assignments on those tones. Assignment destinations must retain the fixed source loop mode without re-encoding; the entire sample body stays exact. Other original audible instruments without stopped keys may retain their ranges while requesting the same separately validated gain/pan, pitch, envelope and existing physical sample assignments. Initially silent companions may retain their ranges and pitch while relinking to existing compatible PCM through validated audible gain and sample assignment, optionally with a supported fitted-envelope edit. Identities, ordered zones, aliases and source contexts stay fixed. Delay, hold, scale tuning, sample storage, topology, silent companion pitch changes and muted or stopped range sources or stopped companions remain unsupported in a range edit. Appended source-shaped instruments may reconstruct independent rows through these inverses, with qualified destination names and identical-row source agreement. Appended sample allocations are validated separately; other independent structures and other combined-field envelope reconstruction remain unsupported.",
            "MIDI value/timing and controller-loop channel edits for notes, programs, volume/pan and bends retain source correspondence; repeated byte proposals and delta consumptions must agree. Generated setup and termination must match the reconstructed channel sets, including controller-loop edits. Count-controller 6/98 marker edits require consistent values and the complete rederived MIDI expansion. Linear notes, tempo, program and volume/pan events support insertion/removal. Linear notes, programs, volume/pan and equal-count bends may use any of the 16 channels with canonical setup and termination matching the reconstructed channel sets. Equal-count bends retain ignored source low bytes in order while allowing high-byte value and tick edits. Uniform source bend lows allow removal with channel/value/tick edits; all-zero source lows also allow insertion with those edits. Otherwise bend insertion/removal requires an exact ordered channel/value/tick subsequence with unambiguous retained low bytes; new bends use zero. Loop start/end structure changes and other controller messages remain unsupported. Rebuilt SEP records preserve unrelated bytes and retained source bend low bytes.",
            "SEP growth must fit the selected bank slot in every known game layout because the active layout is unresolved. Archive allocation capacity is checked separately.",
            "Empty or populated programs may receive 1..=16 ordered validated tone instruments with matching template program controls and percussion aliases, or be cleared through the existing empty-program instrument. Appended mono PCM allocations require validated fixed-tone assignments and size/loop/loss reports. Mixing silence and audible templates or using instrument structures without a matching source context remains unsupported. Bank growth must fit original EMI allocations and every possible game layout. All 128 MIDI programs are selectable; unpopulated slots remain silent. Songs sharing a bank must agree on rebuilt header/body bytes.",
            "The export's explicit synthesis approximations remain; complete original-game timing and independent audio fidelity are unverified.",
            "Descriptive limitation notes are not reconstruction inputs; authoritative binding, timeline and identity metadata are validated.",
            "Packing rebuilds the selected source archives. It does not rebuild the disc image.",
        ],
    };
    for (path, link) in documents {
        let node = inputs.xml(&path)?;
        let bytes =
            manifest::preservation(node.child("preservation")?, Some("entire_source_archive"))?;
        if let Some(link) = link {
            link.scalars(
                &json!({"id":node.attribute("id")?, "bank":node.attribute("bank")?,
                "source_sha256":sha256_hex(&bytes)}),
                &[],
                &["path"],
            )?;
        }
        let source = node.attribute("source")?;
        let (mut catalog, image) = Catalog::from_archive(source, bytes)?;
        let mapping = loader::resolve(&mut catalog, &mapping_data)?;
        let asset = catalog.select("music", Some(kind), node.attribute("id")?)?;
        if !ids.insert(asset.id.clone()) {
            return Err(format!("music pack: duplicate {kind} identity {}", asset.id).into());
        }
        let baseline = regenerate(
            asset,
            &node,
            &catalog,
            &image,
            &mapping,
            &mut reference,
            &mut envelopes,
        )?;
        super::manifest::validate(
            &node,
            &manifest::parse(&baseline.document, Default::default())?,
            root,
        )?;
        let font_path = resolve(
            &path,
            node.child("bank")?.child("soundfont")?.attribute("path")?,
        )?;
        let font = crate::soundfont::reader::Font::from_bytes(inputs.take(&font_path)?.to_vec())?;
        let original_font = crate::soundfont::reader::Font::from_bytes(baseline.soundfont)?;
        let body_entry = baseline.binding.identity.body_entry;
        let header_entry = baseline.binding.identity.header_entry;
        let packed_font = crate::soundfont::packing::sample::pack_bank(
            &baseline.binding,
            image.entry(header_entry)?,
            image.entry(body_entry)?,
            &original_font,
            &font,
            Some(&mut reference),
        )
        .map_err(|e| {
            crate::AudioError::context(
                e,
                format_args!("music pack: {} bank {}", asset.id, baseline.bank),
            )
        })?;
        let mut edits = Vec::with_capacity(3);
        let mut sequences = Vec::new();
        let mut sequence_bytes = 0;
        if let Some(loops) = baseline.loops {
            let (index, rebuilt) = rebuild_sequences(inputs, &path, &node, asset, &image, loops)?;
            if rebuilt.bytes.len() > image.entry(index)?.len() {
                let slot_index = image.entries()[header_entry].ram_ptr as usize;
                let fits = !mapping.layouts.is_empty()
                    && mapping.layouts.iter().all(|layout| {
                        layout.slots.get(slot_index).is_some_and(|slot| {
                            rebuilt.bytes.len() <= slot.sequence_capacity as usize
                        })
                    });
                if !fits {
                    return Err(crate::AudioError::capacity("music pack: grown SEP exceeds a possible game layout capacity; active layout context is unresolved").into());
                }
            }
            sequence_bytes = rebuilt.bytes.len();
            sequences = rebuilt.reports;
            edits.push((index, rebuilt.bytes));
        }
        if !packed_font.populated_programs.is_empty()
            || !packed_font.report.allocated_samples.is_empty()
        {
            let slot = image.entries()[header_entry].ram_ptr as usize;
            validate_bank_growth(&mapping.layouts, slot, &packed_font, sequence_bytes)?;
        }
        edits.push((header_entry, packed_font.header));
        edits.push((body_entry, packed_font.body));
        Pending::merge(&mut pending, source, image, edits)?;
        let reports = if baseline.loops.is_none() {
            &mut report.soundfonts
        } else {
            &mut report.songs
        };
        reports.push(AssetReport {
            id: asset.id.clone(),
            bank: baseline.bank,
            sequences,
            soundfont_byte_equal: packed_font.report.soundfont_byte_equal,
            soundfont: packed_font.report,
            tone_controls: packed_font.tone_controls,
            pitch_controls: packed_font.pitch_controls,
            envelope_controls: packed_font.envelope_controls,
            assignments: packed_font.assignments,
            key_ranges: packed_font.key_ranges,
            populated_programs: packed_font.populated_programs,
            independent_instruments: packed_font.independent_instruments,
        });
    }
    report.archives = packing::rebuild(files, pending)?;
    Ok(report)
}

struct Baseline {
    document: String,
    binding: crate::soundfont::bank::Report,
    soundfont: Vec<u8>,
    bank: String,
    loops: Option<u32>,
}

fn regenerate(
    asset: &Asset,
    node: &Element,
    catalog: &Catalog,
    image: &ArchiveImage,
    mapping: &crate::catalog::Report,
    reference: &mut Reference,
    envelopes: &mut BTreeMap<(u16, u16), envelope::Fit>,
) -> Result<Baseline> {
    let baseline = match &asset.data {
        AssetData::Bank { .. } => {
            let prepared =
                super::bank::prepare(catalog, asset, image, mapping, reference, envelopes)?;
            Baseline {
                document: super::document::soundfont(&prepared, image, mapping)?,
                binding: prepared.binding,
                soundfont: prepared.soundfont,
                bank: prepared.report.bank,
                loops: None,
            }
        }
        AssetData::Song { .. } => {
            let selection = song_selection(node)?;
            let loops = selection.loops;
            let mut prepared = super::document::prepare_selection(
                catalog, asset, image, mapping, reference, envelopes, selection,
            )?;
            Baseline {
                document: prepared.document,
                binding: prepared.binding,
                soundfont: prepared
                    .files
                    .remove("bank.sf2")
                    .ok_or("music pack: regenerated SF2 missing")?,
                bank: prepared.report.bank,
                loops: Some(loops),
            }
        }
        _ => return Err("music pack: expected a bank or song".into()),
    };
    Ok(baseline)
}

fn validate_bank_growth(
    layouts: &[Layout],
    slot_index: usize,
    packed_font: &PackedBank,
    sequence_bytes: usize,
) -> Result<()> {
    let dma_bytes = packed_font.body.len().div_ceil(64) * 64;
    let fits = !layouts.is_empty()
        && layouts.iter().all(|layout| {
            layout.slots.get(slot_index).is_some_and(|slot| {
                let boundary = layout
                    .slots
                    .iter()
                    .map(|s| s.spu_base)
                    .filter(|&base| base > slot.spu_base)
                    .min()
                    .unwrap_or(512 * 1024);
                packed_font.header.len() <= slot.header_capacity as usize
                    && sequence_bytes <= slot.sequence_capacity as usize
                    && slot.spu_base as usize + dma_bytes <= boundary as usize
            })
        });
    if !fits {
        return Err(crate::AudioError::capacity("music pack: edited bank exceeds a possible game VH/SEP/SPU layout capacity; active layout context is unresolved").into());
    }
    Ok(())
}

fn song_selection(node: &Element) -> Result<super::document::Selection> {
    let export = node.child("export")?;
    let loops = export.number::<u32>("infinite_loop_traversals")?;
    if loops == 0 {
        return Err("music pack: infinite loop traversals must be positive".into());
    }
    for (name, expected) in [
        ("initial_programs", "channel_index"),
        ("empty_programs", "silent"),
    ] {
        if export.attributes.get(name).map(String::as_str) != Some(expected) {
            return Err(format!("music pack: current export policy requires {name}=\"{expected}\"; re-extract with the current implementation").into());
        }
    }
    Ok(super::document::Selection {
        loops,
        sequence: export
            .attributes
            .get("sequence_index")
            .map(|value| value.parse())
            .transpose()?,
    })
}

fn rebuild_sequences(
    inputs: &mut Inputs<'_>,
    path: &str,
    node: &Element,
    song: &Asset,
    image: &ArchiveImage,
    loops: u32,
) -> Result<(usize, editing::RebuiltEntry)> {
    let mut paths = BTreeSet::new();
    let mut edited = Vec::new();
    for sequence in &node.child("sequences")?.children {
        let midi_path = resolve(path, sequence.attribute("path")?)?;
        if !paths.insert(midi_path.clone()) {
            return Err("music pack: duplicate MIDI path".into());
        }
        let midi = Midi::from_bytes(inputs.take(&midi_path)?)?;
        // All 128 VAB program IDs are selectable, including silent slots.
        // The sequence inverse validates authored events and generated setup.
        let index = sequence.number::<usize>("sequence_index")?;
        edited.push((index, midi));
    }
    let selections: Vec<_> = edited.iter().map(|(index, midi)| (*index, midi)).collect();
    let index = song.entry.ok_or("music pack: song entry missing")?;
    let rebuilt = editing::rebuild_entry(
        image.entry(index)?,
        &selections,
        &editing::Options {
            limits: Limits {
                infinite_traversals: loops,
                ..Default::default()
            },
            initialize_channels: true,
        },
    )
    .map_err(|e| crate::AudioError::context(e, format_args!("music pack: {}", song.id)))?;
    Ok((index, rebuilt))
}
