//! Owned US XA cue playback with explicit media, TOC and cold decoder history.
use super::guest::Conversion;
use super::guest::{self, Guest};
use crate::Result;
use crate::archive::disc::DiscImage;
use crate::catalog::model::XaCue;
use crate::digest::sha256_hex;
use crate::machine::bus::Bus;
use crate::machine::bus::Width;
use crate::machine::cd::audio;
use crate::machine::cd::data;
use crate::machine::cd::drive::Drive;
use crate::machine::cd::drive::Toc;
use crate::machine::cd::drive::Track;
use crate::machine::cd::drive::TrackKind;
use crate::machine::cd::media::Media;
use crate::machine::cd::position::CdPosition;
use crate::machine::cd::queue;
use crate::machine::cd::queue::Queue;
use crate::machine::driver;
use crate::machine::execution::Call;
use crate::machine::execution::Execution;
use crate::machine::spu::noise;
use crate::machine::spu::transfer;
use crate::render::psx::SAMPLE_RATE;
use crate::xa;
use crate::xa::Arithmetic;
use crate::xa::Histories;
use crate::xa::Stream;
use crate::{AudioError, AudioErrorKind, AudioResult};
use serde::{Deserialize, Serialize};
use std::sync::Arc;

const TICK_WAIT_VBLANKS: u32 = 2;
const SOURCES: [&str; 3] = [
    "BIN/SCE_XA/S_XA00.STR",
    "BIN/BMAG_XA/MAGIC00.STR",
    "BIN/SCE_XA/VOICE.STR",
];

#[derive(Clone, Debug, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct DiscToc {
    pub schema: String,
    pub tracks: Vec<DiscTrack>,
    pub lead_out_lba: i32,
}

#[derive(Clone, Debug, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct DiscTrack {
    pub kind: Kind,
    pub pregap_lba: i32,
    pub start_lba: i32,
    pub end_lba: i32,
}

#[derive(Clone, Copy, Debug, Deserialize, Serialize)]
#[serde(rename_all = "snake_case")]
pub enum Kind {
    Data,
    Audio,
}

impl DiscToc {
    fn drive(&self, data_sectors: u64) -> Result<Drive> {
        let first = self.tracks.first().ok_or("XA render: TOC has no tracks")?;
        if self.schema != "bof3.disc-toc/v1"
            || !matches!(first.kind, Kind::Data)
            || first.pregap_lba != 0
            || first.start_lba != 0
            || u64::try_from(first.end_lba)? != data_sectors
            || self
                .tracks
                .iter()
                .skip(1)
                .any(|track| !matches!(track.kind, Kind::Audio))
        {
            return Err("XA render: TOC must describe the supplied whole first DATA track and subsequent AUDIO tracks".into());
        }
        let tracks = self
            .tracks
            .iter()
            .map(|track| {
                Ok(Track {
                    kind: match track.kind {
                        Kind::Data => TrackKind::Data,
                        Kind::Audio => TrackKind::Audio,
                    },
                    pregap_start: CdPosition::from_lba(track.pregap_lba)?,
                    start: CdPosition::from_lba(track.start_lba)?,
                    end: CdPosition::from_lba(track.end_lba)?,
                })
            })
            .collect::<Result<Vec<_>>>()?;
        let mut drive = Drive::ready(CdPosition::from_lba(0)?, 0, [0, 0])?;
        drive.configure_toc(Toc::new(tracks, CdPosition::from_lba(self.lead_out_lba)?)?)?;
        Ok(drive)
    }
}

#[derive(Clone, Copy, Debug, Serialize, serde::Deserialize)]
#[serde(rename_all = "snake_case", deny_unknown_fields)]
/// Initial XA predictor, drive and playback state.
pub enum History {
    /// Start with empty queues and fresh predictors.
    Cold,
}

#[derive(Clone, Debug, serde::Deserialize)]
#[serde(deny_unknown_fields)]
/// XA cue selection and cold playback limits.
pub struct Options {
    /// Packed US cue ID.
    pub cue: u16,
    /// The incoming playback state.
    pub history: History,
    /// Cancel at this body length, or play to idle after Pause.
    pub duration_frames: Option<u64>,
    /// Frames retained beyond the body.
    pub release_frames: u64,
    /// Maximum frames for the body, release and guest cancellation.
    pub safety_frames: u64,
}

impl Options {
    /// Check duration, release and safety limits.
    ///
    /// # Errors
    /// Returns an error for invalid durations or budgets over 600 seconds.
    pub fn validate(&self) -> AudioResult<()> {
        if self.safety_frames == 0 || self.safety_frames > u64::from(SAMPLE_RATE) * 600 {
            return Err("XA render: safety limit must be positive and at most 600 seconds".into());
        }
        if self.release_frames >= self.safety_frames {
            return Err("XA render: tail leaves no body within the safety limit".into());
        }
        if self
            .duration_frames
            .is_some_and(|frames| frames == 0 || frames > self.safety_frames - self.release_frames)
        {
            return Err("XA render: duration must be positive and duration plus tail must fit the safety limit".into());
        }
        Ok(())
    }
}

#[derive(Debug, Serialize)]
pub struct Source {
    pub data_track: String,
    pub data_track_bytes: u64,
    pub disc_path: &'static str,
    pub source_lba: u32,
    pub source_sectors: usize,
    pub source_sha256: String,
    pub coding: u8,
}

#[derive(Debug, Serialize)]
pub struct Transition {
    pub state: u8,
    pub frame: u64,
}

#[derive(Debug, Serialize)]
pub struct Report {
    pub schema: &'static str,
    pub engine: &'static str,
    pub sample_rate: u32,
    pub source: Source,
    pub toc: DiscToc,
    pub cue: XaCue,
    pub history: History,
    pub startup: driver::Evidence,
    pub initialization_calls: Vec<Call>,
    pub play_call: Call,
    pub cancellation_calls: Vec<Call>,
    pub requested_duration_frames: Option<u64>,
    pub body_frames: u64,
    pub release_frames: u64,
    pub output_frames: u64,
    pub safety_frames: u64,
    pub capture_start_frame: u64,
    pub stop_request_frame: Option<u64>,
    pub idle_frame: u64,
    pub tick_wait_vblanks: u32,
    pub tick_calls: u64,
    pub states_at_tick_return: Vec<Transition>,
    pub commands: Vec<u8>,
    pub final_queue: serde_json::Value,
    pub executed_frames: u64,
    pub execution_instructions: u64,
    pub output_clock: serde_json::Value,
    pub pcm16_delivery: Conversion,
    pub independent_pcm_validated: bool,
    pub limitations: Vec<&'static str>,
}

pub(super) struct Prepared {
    image: driver::Image,
    source: Source,
    track: Arc<[u8]>,
    stream: Stream,
    bases: [u32; 3],
    cue: XaCue,
    toc: DiscToc,
    drive: Drive,
    options: Options,
}

pub(super) fn prepare(
    image: driver::Image,
    name: &str,
    track: &[u8],
    toc: &[u8],
    options: Options,
) -> Result<Prepared> {
    options.validate()?;
    let data_track_bytes = u64::try_from(track.len())?;
    if data_track_bytes == 0 || !data_track_bytes.is_multiple_of(2352) {
        return Err("XA render: expected a whole raw 2352-byte DATA track".into());
    }
    let toc: DiscToc = serde_json::from_slice(toc).map_err(|e| {
        AudioError::with_source(
            AudioErrorKind::InvalidInput,
            format!("XA render: invalid disc TOC: {e}"),
            e.into(),
        )
    })?;
    let drive = toc.drive(data_track_bytes / 2352)?;
    let track = Arc::<[u8]>::from(track);
    let disc = DiscImage::from_bytes(Arc::clone(&track))?;
    let mut bases = [0; 3];
    for (index, path) in SOURCES.iter().enumerate() {
        bases[index] = disc
            .files()
            .get(*path)
            .ok_or_else(|| format!("XA render: disc is missing {path}"))?
            .lba;
    }
    let cue = xa::cue::read_owned_cues(&image, bases)?
        .into_iter()
        .find(|cue| cue.packed_id == options.cue)
        .ok_or_else(|| {
            AudioError::new(
                AudioErrorKind::NotFound,
                format!("XA render: unknown US packed cue ID {:#06x}", options.cue),
            )
        })?;
    let source = disc.read_xa(cue.disc_path)?;
    let source_sha256 = sha256_hex(source.bytes());
    let reference = xa::reference::identify(&source_sha256)
        .filter(|reference| {
            !reference.is_truncated() && reference.reference_source == cue.disc_path
        })
        .ok_or_else(|| {
            AudioError::new(
                AudioErrorKind::Integrity,
                format!(
                    "XA render: {} is not a recognized complete US disc extent",
                    cue.disc_path
                ),
            )
        })?;
    let first = source
        .sectors()
        .get(cue.sector_start)
        .ok_or("XA render: cue starts outside source")?;
    let stream = Stream {
        file: cue.filter_file,
        channel: cue.channel,
        coding: first.coding,
    };
    for offset in 0..cue.sector_count {
        let sector = source
            .sectors()
            .get(
                cue.sector_stride
                    .checked_mul(offset)
                    .and_then(|step| cue.sector_start.checked_add(step))
                    .ok_or("XA render: cue sector overflow")?,
            )
            .ok_or("XA render: cue extends outside source")?;
        if [sector.file, sector.channel, sector.coding]
            != [stream.file, stream.channel, stream.coding]
            || sector.submode & 0x64 != 0x64
        {
            return Err(
                "XA render: selected cue has unsupported stream or coding transitions".into(),
            );
        }
    }
    let source = Source {
        data_track: name.to_owned(),
        data_track_bytes,
        disc_path: cue.disc_path,
        source_lba: *bases
            .get(usize::from(cue.stream))
            .ok_or("XA render: invalid stream index")?,
        source_sectors: reference.actual_sectors,
        source_sha256,
        coding: stream.coding,
    };

    Ok(Prepared {
        image,
        source,
        track,
        stream,
        bases,
        cue,
        toc,
        drive,
        options,
    })
}

struct Bindings {
    command: u32,
    copy: u32,
    state: u32,
    wait: u32,
    tick: u32,
}

pub(super) struct Player {
    execution: Execution,
    bindings: Bindings,
    startup: driver::Evidence,
    initialization_calls: Vec<Call>,
    play_call: Call,
    capture_start_frame: u64,
    instruction_start: u64,
    options: Options,
    idle_frame: Option<u64>,
    stop_request_frame: Option<u64>,
    cancellation_calls: Vec<Call>,
    transitions: Vec<Transition>,
    tick_calls: u64,
    commands: Vec<u8>,
}

impl Prepared {
    pub(super) fn start(&self) -> Result<guest::Stream<Player>> {
        let image = &self.image;
        let options = &self.options;
        let cue = &self.cue;
        let command = image.entry("audio_cd_command_core")?;
        let mut commands = Vec::new();
        let mut observe = |e: &Execution| {
            if e.cpu.pc() == command {
                commands.push(e.cpu.register(4) as u8);
            }
            Ok(())
        };
        let started = image.start_cd(
            self.drive.clone(),
            Some(Media::new(Arc::clone(&self.track), vec![])?),
            &mut |e| {
                e.bus.configure_cd_data(data::Model::EmulatorReference)?;
                e.bus.configure_cd_audio(Queue::new(
                    self.stream,
                    Arithmetic::CombinedRounded,
                    Histories::default(),
                    audio::Model::EmulatorReference,
                    queue::Model::EmulatorReference,
                )?)?;
                e.bus
                    .configure_spu_noise(noise::State::EmulatorReference { value: 1, count: 0 })?;
                e.bus
                    .configure_spu_ram_control(transfer::RamControlModel::EmulatorReference)?;
                e.bus
                    .configure_spu_irq(transfer::IrqModel::EmulatorReference)?;
                e.enable_cooperative_audio()
            },
            &mut observe,
        )?;
        let mut e = started.services.execution;
        let mut initialization_calls =
            vec![started.services.initialization, started.initialization];
        initialization_calls.push(e.call_observed(
            image.entry("audio_sound_initialize")?,
            [0; 4],
            1_000_000,
            &mut observe,
        )?);
        initialization_calls.push(e.call_observed(
            image.entry("audio_cd_spu_initialize")?,
            [0; 4],
            100_000,
            &mut observe,
        )?);
        let copy = image.entry("audio_staging_copy")?;
        for (index, slot) in [681, 434, 682].into_iter().enumerate() {
            initialization_calls.extend(e.copy_input(
                copy,
                image.symbol("audio_xa_file_lbas")? + slot * 4,
                &self.bases[index].to_le_bytes(),
                &mut observe,
            )?);
        }
        let state = image.symbol("audio_xa_state")?;
        let wait = image.entry("audio_vsync")?;
        let tick = image.entry("audio_xa_tick")?;
        let capture_start_frame = e.begin_audio_capture()?;
        let instruction_start = e.cpu.instructions();
        let play_call = e.call_observed(
            image.entry("audio_xa_start")?,
            [u32::from(options.cue), 0, 0, 0],
            100_000,
            &mut observe,
        )?;
        if e.bus.read(state, Width::Word)? != cue.runtime_start_lba
            || e.bus.read(state + 4, Width::Word)? != cue.runtime_stop_threshold_lba
        {
            return Err("XA render: guest selection disagrees with owned cue plan".into());
        }

        Ok(guest::Stream::new(Player {
            execution: e,
            bindings: Bindings {
                command,
                copy,
                state,
                wait,
                tick,
            },
            startup: started.services.evidence,
            initialization_calls,
            play_call,
            capture_start_frame,
            instruction_start,
            options: options.clone(),
            idle_frame: None,
            stop_request_frame: None,
            cancellation_calls: Vec::new(),
            transitions: Vec::new(),
            tick_calls: 0,
            commands,
        }))
    }

    pub(super) fn report(self, playback: guest::Stream<Player>) -> Result<Report> {
        let Self {
            source,
            toc,
            cue,
            options,
            ..
        } = self;
        let pcm16_delivery = playback.delivery;
        let Player {
            execution: e,
            startup,
            initialization_calls,
            play_call,
            capture_start_frame,
            instruction_start,
            idle_frame,
            stop_request_frame,
            cancellation_calls,
            transitions,
            tick_calls,
            commands,
            ..
        } = playback.guest;
        let idle_frame = idle_frame.ok_or("XA render: guest never reached idle")?;
        let body_frames = options.duration_frames.unwrap_or(idle_frame);
        let output_frames = body_frames + options.release_frames;
        let queue = e.bus.cd_audio()?.statistics();
        Ok(Report {
            schema: "bof3.xa-render/v3",
            engine: "owned_us_driver",
            sample_rate: SAMPLE_RATE,
            source,
            toc,
            cue,
            history: options.history,
            startup,
            initialization_calls,
            play_call,
            cancellation_calls,
            requested_duration_frames: options.duration_frames,
            body_frames,
            release_frames: options.release_frames,
            output_frames,
            safety_frames: options.safety_frames,
            capture_start_frame,
            stop_request_frame,
            idle_frame,
            tick_wait_vblanks: TICK_WAIT_VBLANKS,
            tick_calls,
            states_at_tick_return: transitions,
            commands,
            final_queue: serde_json::json!({"queued_frames":queue.queued_frames,"pending_frames":queue.pending_frames,
            "admitted_sectors":queue.admitted_sectors,"muted_sectors":queue.muted_sectors,
            "dropped_sectors":queue.dropped_sectors,"consumed_frames":queue.consumed_frames,
            "empty_frames":queue.empty_frames,"resets":queue.resets,"predictor_resets":queue.predictor_resets,
            "reset_discarded_frames":queue.reset_discarded_frames}),
            executed_frames: e.audio_frames()? - capture_start_frame,
            execution_instructions: e.cpu.instructions() - instruction_start,
            output_clock: serde_json::to_value(e.audio_clock()?)?,
            pcm16_delivery,
            independent_pcm_validated: false,
            limitations: vec![
                "Cold playback uses a supplied authenticated, closed and spinning disc context, a complete recognized US XA source and the original packed cue ID. Repeated or incoming playback histories are unsupported.",
                "XA ticks follow the owned original VSync(2) wait and its live callback-counter history. The surrounding game frame loop and its variable work are not executed.",
                "The cue's encoded extent and guest GetlocL stop threshold differ. Cue completion means the guest reaches idle after Pause; it does not establish the original audible endpoint. The requested tail may cut queued audio.",
                "The SPU clock runs through game sound initialization. Capture starts before XA START without resetting its phase. Independent runtime PCM agreement and hardware fidelity remain unverified.",
                "The supplied TOC controls track and position metadata. Only the first raw DATA track is attached; CDDA playback and disc authentication are outside this path.",
            ],
        })
    }
}

impl Player {
    fn tick(&mut self, frame: u64, cancel: bool) -> Result<()> {
        let e = &mut self.execution;
        let b = &self.bindings;
        let mut observe = |e: &Execution| {
            if e.cpu.pc() == b.command {
                self.commands.push(e.cpu.register(4) as u8);
            }
            Ok(())
        };
        if cancel {
            self.cancellation_calls.extend(e.copy_input(
                b.copy,
                b.state + 0x20,
                &[1],
                &mut observe,
            )?);
            self.stop_request_frame = Some(frame);
        }
        e.call_observed(
            b.wait,
            [TICK_WAIT_VBLANKS, 0, 0, 0],
            1_000_000,
            &mut observe,
        )?;
        e.call_observed(b.tick, [0; 4], 1_000_000, &mut observe)?;
        if cancel {
            self.cancellation_calls.extend(e.copy_input(
                b.copy,
                b.state + 0x20,
                &[0],
                &mut observe,
            )?);
        }
        self.tick_calls += 1;
        let state = e.bus.read(b.state + 0x21, Width::Byte)? as u8;
        if self
            .transitions
            .last()
            .is_none_or(|last| last.state != state)
        {
            self.transitions.push(Transition {
                state,
                frame: e.audio_frames()? - self.capture_start_frame,
            });
        }
        Ok(())
    }
}

impl Guest for Player {
    fn end(&self) -> Option<u64> {
        self.options
            .duration_frames
            .or(self.idle_frame)
            .map(|body| body + self.options.release_frames)
    }

    fn next(&mut self) -> Result<Option<Vec<[f32; 2]>>> {
        loop {
            let e = &mut self.execution;
            let pcm = e.take_audio_frames()?;
            let frame = e.audio_frames()? - self.capture_start_frame;
            let current = e.bus.read(self.bindings.state + 0x21, Width::Byte)?;
            if current > 8 {
                return Err("XA render: guest state escaped the nine-state dispatcher".into());
            }
            if current == 0 {
                self.idle_frame.get_or_insert(frame);
            }
            let limit = self.options.safety_frames;
            let end = self.end();
            let finished = current == 0 && end.is_some_and(|last| frame >= last);
            if end.is_some_and(|last| last > limit) || (!finished && frame >= limit) {
                return Err(AudioError::new(AudioErrorKind::Timeout,format!("XA render: safety limit reached before cue stop and tail at frame {frame} (limit {limit}); no output published")).into());
            }
            if !pcm.is_empty() {
                return Ok(Some(pcm));
            }
            if finished {
                return Ok(None);
            }
            let cancel = current != 0
                && self.stop_request_frame.is_none()
                && self
                    .options
                    .duration_frames
                    .is_some_and(|body| frame >= body);
            self.tick(frame, cancel)?;
        }
    }
}
