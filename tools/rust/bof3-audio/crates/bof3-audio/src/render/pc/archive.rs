//! Selected-SEP PC rendering through the canonical editable MIDI/SF2 translation.
use crate::Result;
use crate::archive::MediaImage;
use crate::catalog::loader;
use crate::catalog::model::AssetData;
use crate::catalog::model::Catalog;
use crate::machine::driver::Image;
use crate::music::song::{self, SongReport};
use crate::render::pc as pc_render;
use crate::sequence::Sequence;
use crate::sequence::midi as translation;
use crate::sequence::midi::Purpose;
use crate::sequence::timeline::Limits;
use crate::sequence::timeline::Stop;
use crate::voice::tuning::Reference;
use crate::{AudioError, AudioErrorKind, AudioResult};
#[cfg(test)]
use emi_ex_v2::image::ArchiveImage;
use serde::Serialize;
use std::collections::BTreeMap;

/// Translate one independent SEP sequence for PC playback.
#[derive(Clone, Debug)]
pub struct Options {
    /// Zero-based sequence in the selected archive.
    pub sequence: usize,
    /// Infinite-loop traversals; None means two, or enough for a fixed duration.
    pub loops: Option<u32>,
    /// Synthesis settings. Whole-file repeats must be one.
    pub playback: pc_render::Options,
    /// Explicitly accept the limitations of MIDI and SoundFont translation.
    pub allow_approximations: bool,
    /// Optional frozen pitch JSON override. `None` runs US tick initialization.
    pub pitch_context: Option<Vec<u8>>,
}

#[derive(Serialize)]
pub struct Report {
    pub schema: &'static str,
    pub executable_sha256: String,
    pub sequence_index: usize,
    pub requested_loops: Option<u32>,
    pub expanded_loop_limit: u32,
    pub song: SongReport,
    pub playback: pc_render::Report,
    pub limitations: Vec<&'static str>,
}

pub(crate) struct Metadata {
    executable_sha256: String,
    sequence_index: usize,
    requested_loops: Option<u32>,
    expanded_loop_limit: u32,
    song: SongReport,
}

impl Metadata {
    pub(crate) fn report(self, playback: pc_render::Report) -> Report {
        Report {
            schema: "bof3.audio.pc-archive-render/v2",
            executable_sha256: self.executable_sha256,
            sequence_index: self.sequence_index,
            requested_loops: self.requested_loops,
            expanded_loop_limit: self.expanded_loop_limit,
            song: self.song,
            playback,
            limitations: song::LIMITATIONS.to_vec(),
        }
    }
}

impl Options {
    /// Check consent, repeats, duration and the release budget.
    ///
    /// # Errors
    /// Returns an error for missing consent, incompatible options or invalid lengths.
    pub fn validate(&self) -> AudioResult<()> {
        if !self.allow_approximations {
            return Err(AudioError::new(
                AudioErrorKind::Unsupported,
                "PC archive render requires --allow-approximations for the MIDI/SF2 translation",
            ));
        }
        if self.loops == Some(0) || self.playback.duration_frames == Some(0) {
            return Err("PC archive render: duration and loop count must be positive".into());
        }
        if self.loops.is_some() && self.playback.duration_frames.is_some() {
            return Err("PC archive render: --duration and --loops are mutually exclusive".into());
        }
        if self.playback.repeats != 1 {
            return Err("PC archive render: expanded MIDI must be rendered once; --repeats is for MIDI input".into());
        }
        if self.playback.release_frames >= self.playback.safety_frames
            || self
                .playback
                .duration_frames
                .is_some_and(|n| n > self.playback.safety_frames - self.playback.release_frames)
        {
            return Err("PC archive render: duration plus tail exceeds audio safety limit".into());
        }
        Ok(())
    }
}

pub(in crate::render) fn prepare(
    driver: &Image,
    source: &str,
    media: &MediaImage,
    options: &Options,
) -> Result<(pc_render::Prepared, Metadata)> {
    options.validate()?;
    let MediaImage::Emi(image) = media else {
        return Err("PC archive render requires an EMI archive".into());
    };
    let mut catalog = Catalog::from_media(source, media)?;
    let mapping = loader::resolve(
        &mut catalog,
        &crate::catalog::mapping::Mapping::read(driver)?,
    )?;
    let mut songs = catalog.assets.iter().filter_map(|asset| match &asset.data {
        AssetData::Song { metadata, .. } => Some((asset, metadata)),
        _ => None,
    });
    let (song, metadata) = songs.next().ok_or_else(|| {
        AudioError::new(
            AudioErrorKind::NotFound,
            "PC archive render: archive has no song entry",
        )
    })?;
    if songs.next().is_some() {
        return Err(AudioError::new(
            AudioErrorKind::Ambiguous,
            "PC archive render: archive contains multiple song entries",
        )
        .into());
    }
    let sequence = metadata.sequences.get(options.sequence).ok_or_else(|| {
        AudioError::new(
            AudioErrorKind::NotFound,
            "PC archive render: selected sequence is absent",
        )
    })?;
    let sep = image.entry(
        song.entry
            .ok_or("PC archive render: song entry is absent")?,
    )?;
    let bytes = sequence.payload(sep)?;
    let loops = match options.playback.duration_frames {
        Some(frames) => duration_loops(sequence, bytes, frames, options.playback.sample_rate)?,
        None => options.loops.unwrap_or(2),
    };
    let mut prepared = song::prepare(
        &catalog,
        song,
        image,
        &mapping,
        &mut Reference::from_driver(driver, options.pitch_context.as_deref())?,
        &mut BTreeMap::new(),
    )?;
    let track = song::translate(&catalog, song, sequence, bytes, loops, Purpose::Playback)?;
    let playback = pc_render::prepare(&track.bytes, &prepared.soundfont, &options.playback)?;
    prepared.report.sequences.push(track.report);
    let metadata = Metadata {
        executable_sha256: mapping.profile.exe_sha256,
        sequence_index: options.sequence,
        requested_loops: options.loops,
        expanded_loop_limit: loops,
        song: prepared.report,
    };
    Ok((playback, metadata))
}

#[cfg(test)]
pub struct Rendered {
    pub wave: crate::interchange::wave::Wave,
    pub report: Report,
}

#[cfg(test)]
pub fn render(
    driver: &Image,
    source: &str,
    image: &ArchiveImage,
    options: &Options,
) -> Result<Rendered> {
    use crate::render::Playback;
    let (prepared, metadata) = prepare(driver, source, &MediaImage::Emi(image.clone()), options)?;
    let mut player = prepared.start()?;
    let wave = player.drain(options.playback.sample_rate)?;
    Ok(Rendered {
        wave,
        report: metadata.report(player.report),
    })
}

fn duration_loops(sequence: &Sequence, bytes: &[u8], frames: u64, rate: u32) -> Result<u32> {
    let translated = translation::translate_for(
        sequence,
        bytes,
        &Limits {
            infinite_traversals: 1,
            ..Default::default()
        },
        Purpose::Playback,
    )?;
    let first = pc_render::schedule(&translated.midi, rate)?.frames;
    if frames <= first || translated.timeline.stop == Stop::EndMarker {
        return Ok(1);
    }
    let second =
        translation::translate_for(sequence, bytes, &Limits::default(), Purpose::Playback)?;
    let period = pc_render::schedule(&second.midi, rate)?
        .frames
        .checked_sub(first)
        .filter(|&n| n != 0)
        .ok_or("PC archive render: loop has no positive output duration")?;
    // Tempo state can persist between traversals. Use this estimate only to
    // choose the next bounded expansion, then verify its actual scheduled end.
    let mut count: u32 = (1 + (frames - first).div_ceil(period))
        .try_into()
        .map_err(|_| "PC archive render: required loop count exceeds u32")?;
    loop {
        let translated = translation::translate_for(
            sequence,
            bytes,
            &Limits {
                infinite_traversals: count,
                ..Default::default()
            },
            Purpose::Playback,
        )?;
        if pc_render::schedule(&translated.midi, rate)?.frames >= frames {
            return Ok(count);
        }
        count = count
            .checked_mul(2)
            .ok_or("PC archive render: loop expansion overflow")?;
    }
}
