//! Frame-addressed PCM playback and offline delivery.

mod decoder;
mod delivery;
mod guest;
pub(crate) mod pc;
pub(crate) mod psx;
pub(crate) mod xa;

use crate::{
    AudioError, AudioErrorKind, AudioResult, Result, archive::MediaImage, interchange::wave::Wave,
    machine::driver::Image,
};
use emi_ex_v2::image::ArchiveImage;

pub use crate::machine::audio::effects::Note;
pub use decoder::{Block, Decoder, block_samples};
pub use delivery::{Delivery, Encoding};
pub use pc::{Options as PcOptions, archive::Options as PcArchiveOptions};
pub use psx::{
    Body, EffectsHistory, EffectsOptions, EffectsSelection, Options as PsxOptions, SAMPLE_RATE,
};
pub use xa::{History as XaHistory, Options as XaOptions};

/// Maximum frames accepted by a single read.
pub const MAX_BLOCK_FRAMES: u64 = 65_536;

type Native<'a> = dyn FnMut(&[[f32; 2]]) -> AudioResult<()> + 'a;

trait Playback {
    fn end(&self) -> Option<u64>;
    fn append(&mut self, frames: u64, output: &mut Vec<i16>, native: &mut Native<'_>)
    -> Result<()>;

    fn drain(&mut self, sample_rate: u32, native: &mut Native<'_>) -> Result<Wave> {
        let mut pcm = Vec::new();
        if let Some(end) = self.end() {
            pcm.try_reserve_exact(usize::try_from(
                end.checked_mul(2).ok_or("render: sample count overflow")?,
            )?)?;
        }
        loop {
            let start = pcm.len();
            self.append(4096, &mut pcm, native)?;
            if self.end() == Some(pcm.len() as u64 / 2) {
                break;
            }
            if start == pcm.len() {
                return Err("render: playback made no progress".into());
            }
        }
        Ok(Wave::new(2, sample_rate, pcm)?)
    }
}

/// Output sample order within each PCM16 frame.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum ChannelOrder {
    /// One left sample followed by one right sample.
    LeftRight,
}

/// Output format shared by streaming reads and offline PCM.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Format {
    /// Frames per second.
    pub sample_rate: u32,
    /// Signed 16-bit samples per frame.
    pub channels: u16,
    /// Interleaved channel order.
    pub order: ChannelOrder,
}

/// Borrowed inputs for a single playback selection.
///
/// Names identify the supplied buffers in evidence and diagnostics. Opening a
/// decoder retains the parsed media and takes no borrow of these slices.
#[derive(Clone)]
pub enum Selection<'a> {
    /// One independent sequence in a US music archive.
    Psx {
        /// Logical EMI name.
        source: &'a str,
        /// Complete archive.
        archive: &'a [u8],
        /// Sequence, layout and duration.
        options: PsxOptions,
    },
    /// A single cold-bank SDK note or local game cue.
    Effects {
        /// Logical EMI name.
        source: &'a str,
        /// Complete archive.
        archive: &'a [u8],
        /// Bank, event and duration.
        options: EffectsOptions,
    },
    /// One sequence translated to MIDI and SoundFont.
    PcArchive {
        /// Logical EMI name.
        source: &'a str,
        /// Complete archive.
        archive: &'a [u8],
        /// Translation consent and synthesis settings.
        options: PcArchiveOptions,
    },
    /// Standard MIDI playback with a supplied SoundFont.
    Midi {
        /// Complete SMF.
        midi: &'a [u8],
        /// Complete SF2.
        soundfont: &'a [u8],
        /// Synthesis, file repeats and timing.
        options: PcOptions,
    },
    /// Cold XA playback using the physical DATA track and disc geometry.
    Xa {
        /// Logical track name.
        source: &'a str,
        /// Complete DATA track in 2352-byte sectors.
        track: &'a [u8],
        /// UTF-8 JSON with schema `bof3.disc-toc/v1`.
        toc: &'a [u8],
        /// Packed cue, cancellation and timing.
        options: XaOptions,
    },
}

enum Plan {
    Music(Image, ArchiveImage, PsxOptions),
    Effects(Image, ArchiveImage, EffectsOptions),
    Pc(pc::Prepared, Option<Box<pc::archive::Metadata>>),
    Xa(Box<xa::Prepared>),
}

enum Engine {
    Music(Box<guest::Stream<psx::Music>>),
    Effects(Box<guest::Stream<psx::Effects>>),
    Pc(Box<pc::Player>),
    Xa(Box<guest::Stream<xa::Player>>),
}

impl Engine {
    fn playback(&mut self) -> &mut dyn Playback {
        match self {
            Self::Music(s) => s.as_mut(),
            Self::Effects(s) => s.as_mut(),
            Self::Pc(s) => s.as_mut(),
            Self::Xa(s) => s.as_mut(),
        }
    }

    fn report(self, plan: Plan) -> Result<serde_json::Value> {
        Ok(match (self, plan) {
            (Self::Music(s), _) => serde_json::to_value(s.report()?)?,
            (Self::Effects(s), _) => serde_json::to_value(s.report()?)?,
            (Self::Pc(s), Plan::Pc(_, Some(metadata))) => {
                serde_json::to_value(metadata.report(s.report))?
            }
            (Self::Pc(s), Plan::Pc(_, None)) => serde_json::to_value(s.report)?,
            (Self::Xa(s), Plan::Xa(prepared)) => serde_json::to_value(prepared.report(*s)?)?,
            _ => {
                return Err(AudioError::new(
                    AudioErrorKind::Internal,
                    "render: mismatched playback state",
                )
                .into());
            }
        })
    }
}

/// Parsed immutable input used for a decoder and every subsequent replay.
///
/// Construct with `Prepared::try_from(selection)`. Each session owns its guest
/// or synthesizer. XA replay shares the original checked DATA buffer.
pub struct Prepared {
    plan: Plan,
    source: String,
    format: Format,
    safety_frames: u64,
}

impl TryFrom<Selection<'_>> for Prepared {
    type Error = AudioError;

    fn try_from(input: Selection<'_>) -> AudioResult<Self> {
        let (name, rate, safety_frames) = match &input {
            Selection::Psx {
                source, options, ..
            } => (*source, SAMPLE_RATE, options.safety_frames),
            Selection::Effects {
                source, options, ..
            } => (*source, SAMPLE_RATE, options.safety_frames),
            Selection::PcArchive {
                source, options, ..
            } => (
                *source,
                options.playback.sample_rate,
                options.playback.safety_frames,
            ),
            Selection::Midi { options, .. } => (
                "MIDI and SoundFont",
                options.sample_rate,
                options.safety_frames,
            ),
            Selection::Xa {
                source, options, ..
            } => (*source, SAMPLE_RATE, options.safety_frames),
        };
        if name.is_empty() || name.contains('\0') {
            return Err(AudioError::invalid(
                "render: supply a nonempty source name without NUL",
            ));
        }
        let plan = Plan::prepare(input).map_err(|cause| context(name, cause))?;
        Ok(Self {
            plan,
            source: name.to_owned(),
            safety_frames,
            format: Format {
                sample_rate: rate,
                channels: 2,
                order: ChannelOrder::LeftRight,
            },
        })
    }
}

impl Plan {
    fn prepare(input: Selection<'_>) -> Result<Self> {
        Ok(match input {
            Selection::Psx {
                archive, options, ..
            } => {
                options.validate()?;
                Self::Music(
                    Image::embedded()?,
                    ArchiveImage::from_bytes(archive.to_vec())?,
                    options,
                )
            }
            Selection::Effects {
                archive, options, ..
            } => {
                options.validate()?;
                Self::Effects(
                    Image::embedded()?,
                    ArchiveImage::from_bytes(archive.to_vec())?,
                    options,
                )
            }
            Selection::Midi {
                midi,
                soundfont,
                options,
            } => Self::Pc(pc::prepare(midi, soundfont, &options)?, None),
            Selection::PcArchive {
                source,
                archive,
                options,
            } => {
                options.validate()?;
                let archive = MediaImage::Emi(ArchiveImage::from_bytes(archive.to_vec())?);
                let (prepared, metadata) =
                    pc::archive::prepare(&Image::embedded()?, source, &archive, &options)?;
                Self::Pc(prepared, Some(Box::new(metadata)))
            }
            Selection::Xa {
                source,
                track,
                toc,
                options,
            } => Self::Xa(Box::new(xa::prepare(
                Image::embedded()?,
                source,
                track,
                toc,
                options,
            )?)),
        })
    }

    fn start(&self) -> Result<Engine> {
        Ok(match self {
            Self::Music(image, archive, options) => {
                Engine::Music(Box::new(psx::open(image, archive, options)?))
            }
            Self::Effects(image, archive, options) => {
                Engine::Effects(Box::new(psx::effects(image, archive, options)?))
            }
            Self::Pc(prepared, _) => Engine::Pc(Box::new(prepared.start()?)),
            Self::Xa(prepared) => Engine::Xa(Box::new(prepared.start()?)),
        })
    }
}

fn context(source: &str, cause: Box<dyn std::error::Error + Send + Sync>) -> AudioError {
    let error = AudioError::from(cause);
    AudioError::with_source(error.kind(), format!("{source}: {error}"), error.into())
}

/// Offline PCM and the selected renderer's versioned evidence.
pub struct Rendered {
    /// Interleaved PCM16 including the requested release.
    pub wave: Wave,
    /// Timing, selection, conversion statistics and evidence limitations.
    pub report: serde_json::Value,
}

/// Drain the incremental renderer to a complete PCM16 wave.
///
/// # Errors
/// Invalid input, unsupported playback or a limit failure returns no output.
pub fn offline(input: Selection<'_>) -> AudioResult<Rendered> {
    offline_observed(input, |_| Ok(()))
}

/// Drain playback and visit each native stereo block before trimming and rounding.
///
/// Guest calls can produce extra frames beyond the delivered body and release.
/// Observations include those frames. Only use them after successful completion.
///
/// # Errors
/// Returns playback errors and stops immediately if the observer returns an error.
pub fn offline_observed(
    input: Selection<'_>,
    mut observe: impl FnMut(&[[f32; 2]]) -> AudioResult<()>,
) -> AudioResult<Rendered> {
    let prepared = Prepared::try_from(input)?;
    let mut player = prepared
        .plan
        .start()
        .map_err(|e| context(&prepared.source, e))?;
    let wave = player
        .playback()
        .drain(prepared.format.sample_rate, &mut observe)
        .map_err(|e| context(&prepared.source, e))?;
    let report = player
        .report(prepared.plan)
        .map_err(|e| context(&prepared.source, e))?;
    Ok(Rendered { wave, report })
}
