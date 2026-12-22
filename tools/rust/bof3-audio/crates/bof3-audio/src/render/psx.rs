//! Owned music and cold-bank effects rendering with explicit reference clocks.
//! Independent PCM fidelity remains an acceptance gate.
use super::guest::{Conversion, Guest, Stream};
use crate::Result;
#[cfg(test)]
use crate::interchange::wave::Wave;
use crate::machine::audio::bank;
use crate::machine::audio::cues;
use crate::machine::audio::effects;
use crate::machine::audio::music;
use crate::machine::audio::progress as music_progress;
use crate::machine::bus::Bus;
use crate::machine::bus::Width;
use crate::machine::driver;
use crate::machine::execution::Call;
use crate::{AudioError, AudioErrorKind, AudioResult};
use emi_ex_v2::image::ArchiveImage;
use serde::Serialize;

/// Stereo output rate in Hz for all PSX engines.
pub const SAMPLE_RATE: u32 = 44_100;

/// Stop at a duration or the first applicable guest sequence boundary.
#[derive(Clone, Copy, Debug, Serialize, serde::Deserialize)]
#[serde(
    tag = "kind",
    content = "value",
    rename_all = "snake_case",
    deny_unknown_fields
)]
pub enum Body {
    /// Exact body length in output frames.
    Duration(u64),
    /// Maximum traversals of an infinite loop. Finite loops keep their encoded counts.
    Loops(u32),
}

/// Select a PSX song sequence and its playback limits.
#[derive(Clone, Debug, serde::Deserialize)]
#[serde(deny_unknown_fields)]
pub struct Options {
    /// Independent SEP sequence index from zero to three.
    pub sequence: usize,
    /// Explicit game layout, or the first layout that fits.
    pub layout: Option<u8>,
    /// Condition that triggers guest stop.
    pub body: Body,
    /// Output frames retained after the body.
    pub release_frames: u64,
    /// Maximum combined body and tail, at most 600 seconds.
    pub safety_frames: u64,
}

impl Options {
    /// Check sequence, layout and length bounds.
    ///
    /// # Errors
    /// Returns an error if a selector is out of range or the body and tail cannot fit.
    pub fn validate(&self) -> AudioResult<()> {
        if self.sequence >= 4 || self.layout.is_some_and(|layout| layout > 2) {
            return Err("PSX render: sequence must be 0..3 and layout 0..2".into());
        }
        if self.safety_frames == 0 || self.safety_frames > u64::from(SAMPLE_RATE) * 600 {
            return Err(
                "PSX render: audio safety limit must be positive and at most 600 seconds".into(),
            );
        }
        if self.release_frames >= self.safety_frames {
            return Err("PSX render: tail leaves no body within audio safety limit".into());
        }
        match self.body {
            Body::Duration(0) | Body::Loops(0) => {
                return Err("PSX render: duration or loop count must be positive".into());
            }
            Body::Duration(frames) if frames > self.safety_frames - self.release_frames => {
                return Err("PSX render: duration plus tail exceeds audio safety limit".into());
            }
            _ => {}
        }
        Ok(())
    }
}

#[derive(Debug, Serialize)]
pub struct Report<P = driver::Evidence> {
    pub schema: &'static str,
    pub engine: &'static str,
    pub sample_rate: u32,
    pub identity: music::Identity,
    pub startup: P,
    pub initialization_calls: Vec<Call>,
    pub play_call: Call,
    pub stop_call: Call,
    pub requested_body: Body,
    pub progress: music_progress::Progress,
    pub body_frames: u64,
    pub release_frames: u64,
    pub output_frames: u64,
    pub safety_frames: u64,
    pub stop_call_started_at_frame: u64,
    pub stop_call_returned_at_frame: u64,
    pub sequence_flags_at_cutoff: u32,
    pub capture_start_frame: u64,
    pub ram_control_model: Option<crate::machine::spu::transfer::RamControlModel>,
    pub executed_frames: u64,
    pub execution_instructions: u64,
    pub output_clock: serde_json::Value,
    pub peak_magnitude: u16,
    pub pcm16_delivery: Conversion,
    pub native_output_settings: Option<crate::machine::spu::mixer::NativeSettings>,
    pub native_key_on_delay: Option<i32>,
    pub independent_pcm_validated: bool,
    pub limitations: Vec<&'static str>,
}

struct Stop {
    sequence_flags_at_cutoff: u32,
    stop_call_started_at_frame: u64,
    stop_call_returned_at_frame: u64,
    stop_call: Call,
}

pub(super) struct Music<P = driver::Evidence> {
    runtime: music::Prepared<P>,
    options: Options,
    engine: &'static str,
    limitations: Vec<&'static str>,
    instruction_start: u64,
    capture_start_frame: u64,
    progress: music_progress::Progress,
    play_call: Call,
    stop: Option<Stop>,
}

pub(super) fn open(
    image: &driver::Image,
    archive: &ArchiveImage,
    options: &Options,
) -> Result<Stream<Music>> {
    options.validate()?;
    let runtime = music::prepare(image, archive, options.layout, options.sequence)?;
    start(
        runtime,
        options,
        "owned_us_driver",
        vec![
            "The cooperative reference context uses 200000 retired opcodes per CPU quantum and 441 frames per consumer turn. It primes a fresh producer before startup, preserves audio-goal waits and admits no functional host services.",
            "Host stages one VAB/SEP archive into the owned layout; original CD transport and multi-bank selection are not implemented.",
            "Producer and consumer state persists through owned service startup, sound initialization and bank upload. PCM collection begins before play without resetting phase. Complete native timing and independent PCM agreement remain unverified.",
            "Duration or the observed loop/end boundary selects the body cutoff. Stop runs at the next safe guest-call boundary; tail includes that delay and the guest key-off/voice flush.",
            "CD/XA input and SFX playback contexts are outside this music rendering path.",
        ],
    )
}

fn start<P>(
    mut runtime: music::Prepared<P>,
    options: &Options,
    engine: &'static str,
    limitations: Vec<&'static str>,
) -> Result<Stream<Music<P>>> {
    let execution = &mut runtime.execution;
    let instruction_start = execution.cpu.instructions();
    let capture_start_frame = execution.begin_audio_capture()?;
    let mut progress = music_progress::Progress::new(
        music_progress::Instructions {
            loop_start: runtime.audio.loop_start,
            infinite_loop: runtime.audio.infinite_loop,
            end: runtime.audio.sequence_end,
        },
        runtime.handle,
        u32::try_from(options.sequence)?,
        runtime.record,
        match options.body {
            Body::Loops(count) => Some(count),
            Body::Duration(_) => None,
        },
        capture_start_frame,
    )?;
    // One original SEP play: encoded controller loops retain guest semantics.
    let play_call = execution.call_observed(
        runtime.audio.play,
        [runtime.handle, u32::try_from(options.sequence)?, 1, 1],
        100_000,
        &mut |e| progress.observe(e),
    )?;

    Ok(Stream::new(Music {
        runtime,
        options: options.clone(),
        engine,
        limitations,
        instruction_start,
        capture_start_frame,
        progress,
        play_call,
        stop: None,
    }))
}

impl<P> Music<P> {
    fn body(&self) -> Option<u64> {
        match self.options.body {
            Body::Duration(limit) => Some(limit),
            Body::Loops(_) => self.progress.boundary.as_ref().map(|b| b.frame),
        }
    }

    fn stop(&mut self, at: u64) -> Result<()> {
        let runtime = &mut self.runtime;
        let execution = &mut runtime.execution;
        let sequence_flags_at_cutoff = execution.bus.read(runtime.record + 0x90, Width::Word)?;
        let stop_call = execution.call_observed(
            runtime.audio.stop,
            [runtime.handle, u32::try_from(self.options.sequence)?, 0, 0],
            100_000,
            &mut |e| self.progress.observe(e),
        )?;
        if execution.bus.read(runtime.record + 0x90, Width::Word)? & 1 != 0 {
            return Err("PSX render: sequence stop left playback active".into());
        }
        self.stop = Some(Stop {
            sequence_flags_at_cutoff,
            stop_call_started_at_frame: at,
            stop_call_returned_at_frame: execution.audio_frames()? - self.capture_start_frame,
            stop_call,
        });
        Ok(())
    }
}

impl<P> Guest for Music<P> {
    fn end(&self) -> Option<u64> {
        self.body().map(|body| body + self.options.release_frames)
    }

    fn next(&mut self) -> Result<Option<Vec<[f32; 2]>>> {
        loop {
            let frames = self.runtime.execution.audio_frames()? - self.capture_start_frame;
            if self.stop.is_none() {
                let limit = self.options.safety_frames - self.options.release_frames;
                match self.body() {
                    Some(cutoff) if cutoff>limit => return Err(AudioError::new(AudioErrorKind::Timeout,format!("PSX render: loop/end boundary at {cutoff} exceeds audio safety limit {limit}")).into()),
                    Some(cutoff) if frames>=cutoff => self.stop(frames)?,
                    None if frames>=limit => return Err(AudioError::new(AudioErrorKind::Timeout, format!("PSX render: audio safety limit reached before requested loop/end boundary ({} infinite traversals observed, {limit} body frames available); no output published",self.progress.total_infinite_traversals)).into()),
                    _ => {}
                }
            }
            let pcm = self.runtime.execution.take_audio_frames()?;
            if !pcm.is_empty() {
                return Ok(Some(pcm));
            }
            if self.end().is_some_and(|end| frames >= end) {
                return Ok(None);
            }
            self.runtime.execution.call_observed(
                self.runtime.audio.idle,
                [0; 4],
                100_000,
                &mut |e| self.progress.observe(e),
            )?;
        }
    }
}

impl<P> Stream<Music<P>> {
    pub(super) fn report(self) -> Result<Report<P>> {
        let body_frames = self.guest.body().ok_or("PSX render: body has not ended")?;
        let Music {
            runtime,
            options,
            engine,
            limitations,
            instruction_start,
            capture_start_frame,
            progress,
            play_call,
            stop,
        } = self.guest;
        let Stop {
            sequence_flags_at_cutoff,
            stop_call_started_at_frame,
            stop_call_returned_at_frame,
            stop_call,
        } = stop.ok_or("PSX render: missing guest stop")?;
        let total = body_frames + options.release_frames;
        let execution = &runtime.execution;
        let pcm16_delivery = self.delivery;
        let peak_magnitude = self.peak_magnitude;
        let clock = execution.audio_clock()?;
        Ok(Report {
            schema: "bof3.psx-render/v5",
            engine,
            sample_rate: SAMPLE_RATE,
            identity: runtime.identity,
            startup: runtime.startup,
            initialization_calls: runtime.calls,
            requested_body: options.body,
            progress,
            play_call,
            stop_call,
            body_frames,
            release_frames: options.release_frames,
            output_frames: total,
            safety_frames: options.safety_frames,
            stop_call_started_at_frame,
            stop_call_returned_at_frame,
            sequence_flags_at_cutoff,
            capture_start_frame,
            ram_control_model: execution.bus.spu_transfer().ram_control_model(),
            executed_frames: execution.audio_frames()? - capture_start_frame,
            execution_instructions: execution.cpu.instructions() - instruction_start,
            output_clock: serde_json::to_value(clock)?,
            peak_magnitude,
            pcm16_delivery,
            native_output_settings: execution.bus.spu_native_output_settings(),
            native_key_on_delay: execution.bus.spu_key_on_delay(),
            independent_pcm_validated: false,
            limitations,
        })
    }
}

#[cfg(test)]
pub struct Rendered<P = driver::Evidence> {
    pub wave: Wave,
    pub report: Report<P>,
}

#[cfg(test)]
pub fn render(
    image: &driver::Image,
    archive: &ArchiveImage,
    options: &Options,
) -> Result<Rendered> {
    use super::Playback;
    let mut stream = open(image, archive, options)?;
    let wave = stream.drain(SAMPLE_RATE, &mut |_| Ok(()))?;
    Ok(Rendered {
        wave,
        report: stream.report()?,
    })
}

#[cfg(test)]
pub(crate) fn render_prepared<P>(
    runtime: music::Prepared<P>,
    options: &Options,
    engine: &'static str,
    limitations: Vec<&'static str>,
) -> Result<Rendered<P>> {
    use super::Playback;
    let mut stream = start(runtime, options, engine, limitations)?;
    let wave = stream.drain(SAMPLE_RATE, &mut |_| Ok(()))?;
    Ok(Rendered {
        wave,
        report: stream.report()?,
    })
}

#[derive(Clone, Copy, Debug, Serialize, serde::Deserialize)]
#[serde(tag = "kind", rename_all = "snake_case", deny_unknown_fields)]
/// One SDK note or one record in a local cue table.
pub enum EffectsSelection {
    /// Use the explicit SPU voice and tone settings.
    SdkNote {
        /// Voice, program, tuning and channel levels.
        note: effects::Note,
    },
    /// Resolve a record through the guest cue dispatcher.
    GameCue {
        /// EMI entry that holds the local table.
        auxiliary_entry: usize,
        /// Zero-based record number.
        row: usize,
    },
}

#[derive(Clone, Copy, Debug, Serialize, serde::Deserialize)]
#[serde(rename_all = "snake_case", deny_unknown_fields)]
/// Supported state before the selected event.
pub enum EffectsHistory {
    /// A fresh machine with a single loaded bank.
    Cold,
}

/// Select a cold-bank sound effect and its release timing.
#[derive(Clone, Debug, serde::Deserialize)]
#[serde(deny_unknown_fields)]
pub struct EffectsOptions {
    /// EMI VAB header entry.
    pub header_entry: usize,
    /// EMI VAB body entry.
    pub body_entry: usize,
    /// Explicit game layout, or the first layout that fits.
    pub layout: Option<u8>,
    /// The single event to play.
    pub selection: EffectsSelection,
    /// Incoming bank state.
    pub history: EffectsHistory,
    /// Body length in output frames.
    pub duration_frames: u64,
    /// Output frames retained after the body.
    pub release_frames: u64,
    /// Maximum combined body and tail, at most 600 seconds.
    pub safety_frames: u64,
}

impl EffectsOptions {
    /// Check the layout and duration.
    ///
    /// # Errors
    /// Returns an error if the layout is invalid or the lengths exceed the budget.
    pub fn validate(&self) -> AudioResult<()> {
        if self.layout.is_some_and(|layout| layout > 2) {
            return Err("PSX effects render: layout must be 0..2".into());
        }
        if self.safety_frames == 0 || self.safety_frames > u64::from(SAMPLE_RATE) * 600 {
            return Err(
                "PSX effects render: audio safety limit must be positive and at most 600 seconds"
                    .into(),
            );
        }
        if self.duration_frames == 0
            || self.release_frames >= self.safety_frames
            || self.duration_frames > self.safety_frames - self.release_frames
        {
            return Err(
                "PSX effects render: positive duration plus tail must fit the audio safety limit"
                    .into(),
            );
        }
        Ok(())
    }
}

#[derive(Debug, Serialize)]
pub struct EffectsReport {
    pub schema: &'static str,
    pub stop_condition: &'static str,
    pub cue_record: Option<[u8; 4]>,
    pub engine: &'static str,
    pub sample_rate: u32,
    pub identity: bank::Identity,
    pub selection: EffectsSelection,
    pub history: EffectsHistory,
    pub startup: driver::Evidence,
    pub initialization_calls: Vec<Call>,
    pub play_call: Call,
    pub poll_calls: Vec<Call>,
    pub state_after_play: cues::State,
    pub state_after_body_poll: cues::State,
    pub release_voices: Vec<u8>,
    pub stop_calls: Vec<Call>,
    pub body_frames: u64,
    pub release_frames: u64,
    pub output_frames: u64,
    pub safety_frames: u64,
    pub stop_call_started_at_frame: u64,
    pub stop_call_returned_at_frame: u64,
    pub capture_start_frame: u64,
    pub ram_control_model: Option<crate::machine::spu::transfer::RamControlModel>,
    pub executed_frames: u64,
    pub execution_instructions: u64,
    pub output_clock: serde_json::Value,
    pub peak_magnitude: u16,
    pub pcm16_delivery: Conversion,
    pub native_output_settings: Option<crate::machine::spu::mixer::NativeSettings>,
    pub native_key_on_delay: Option<i32>,
    pub independent_pcm_validated: bool,
    pub limitations: Vec<&'static str>,
}

struct Release {
    state_after_body_poll: cues::State,
    release_voices: Vec<u8>,
    stop_calls: Vec<Call>,
    stop_call_started_at_frame: u64,
    stop_call_returned_at_frame: u64,
}

pub(super) struct Effects {
    runtime: bank::Prepared,
    options: EffectsOptions,
    cue_record: Option<[u8; 4]>,
    play_call: Call,
    poll_calls: Vec<Call>,
    state_after_play: cues::State,
    instruction_start: u64,
    capture_start_frame: u64,
    release: Option<Release>,
}

pub(super) fn effects(
    image: &driver::Image,
    archive: &ArchiveImage,
    options: &EffectsOptions,
) -> Result<Stream<Effects>> {
    options.validate()?;
    let mut runtime = bank::prepare(
        image,
        archive,
        &bank::Options {
            header_entry: options.header_entry,
            body_entry: options.body_entry,
            sequence_entry: None,
            layout: options.layout,
        },
        &mut |_, _| Ok(()),
    )?;
    let callbacks = runtime
        .execution
        .call(runtime.audio.callbacks, [0; 4], 100_000)?;
    runtime.calls.push(callbacks);
    let table = match options.selection {
        EffectsSelection::GameCue {
            auxiliary_entry, ..
        } => Some(cues::stage(&mut runtime, archive, auxiliary_entry)?),
        EffectsSelection::SdkNote { .. } => None,
    };
    let poll_calls = vec![cues::refresh(&mut runtime, &mut |_| Ok(()))?];
    let instruction_start = runtime.execution.cpu.instructions();
    let capture_start_frame = runtime.execution.begin_audio_capture()?;
    let play_call = match options.selection {
        EffectsSelection::SdkNote { note } => effects::key_on(&mut runtime, note, &mut |_| Ok(()))?,
        EffectsSelection::GameCue { row, .. } => cues::dispatch(
            &mut runtime,
            table
                .as_ref()
                .ok_or("PSX effects: missing local cue table")?,
            row,
            &mut |_| Ok(()),
        )?,
    };
    let cue_record = match options.selection {
        EffectsSelection::GameCue { row, .. } => table
            .as_ref()
            .and_then(|table| table.records.get(row))
            .copied(),
        EffectsSelection::SdkNote { .. } => None,
    };
    let state_after_play = cues::state(&runtime)?;

    Ok(Stream::new(Effects {
        runtime,
        options: options.clone(),
        cue_record,
        play_call,
        poll_calls,
        state_after_play,
        instruction_start,
        capture_start_frame,
        release: None,
    }))
}

impl Effects {
    fn release(&mut self, pcm: &mut Vec<[f32; 2]>) -> Result<()> {
        let runtime = &mut self.runtime;
        let capture_start_frame = self.capture_start_frame;
        self.poll_calls
            .push(cues::refresh(runtime, &mut |_| Ok(()))?);
        pcm.extend(runtime.execution.take_audio_frames()?);
        let state_after_body_poll = cues::state(runtime)?;
        let release_voices: Vec<u8> = match self.options.selection {
            EffectsSelection::SdkNote { note } => vec![note.voice],
            EffectsSelection::GameCue { .. } => (0..24).collect(),
        };
        let stop_call_started_at_frame = runtime.execution.audio_frames()? - capture_start_frame;
        let mut stop_calls = Vec::new();
        for &voice in &release_voices {
            stop_calls.push(effects::key_off(runtime, voice, &mut |_| Ok(()))?);
            pcm.extend(runtime.execution.take_audio_frames()?);
        }
        let stop_call_returned_at_frame = runtime.execution.audio_frames()? - capture_start_frame;

        self.release = Some(Release {
            state_after_body_poll,
            release_voices,
            stop_calls,
            stop_call_started_at_frame,
            stop_call_returned_at_frame,
        });
        Ok(())
    }
}

impl Guest for Effects {
    fn end(&self) -> Option<u64> {
        Some(self.options.duration_frames + self.options.release_frames)
    }

    fn next(&mut self) -> Result<Option<Vec<[f32; 2]>>> {
        loop {
            let frames = self.runtime.execution.audio_frames()? - self.capture_start_frame;
            let mut pcm = self.runtime.execution.take_audio_frames()?;
            if self.release.is_none() && frames >= self.options.duration_frames {
                self.release(&mut pcm)?;
            }
            if !pcm.is_empty() {
                return Ok(Some(pcm));
            }
            if self.end().is_some_and(|end| frames >= end) {
                return Ok(None);
            }
            self.runtime
                .execution
                .call(self.runtime.audio.idle, [0; 4], 100_000)?;
        }
    }
}

impl Stream<Effects> {
    pub(super) fn report(self) -> Result<EffectsReport> {
        let Effects {
            runtime,
            options,
            cue_record,
            play_call,
            poll_calls,
            state_after_play,
            instruction_start,
            capture_start_frame,
            release,
        } = self.guest;
        let Release {
            state_after_body_poll,
            release_voices,
            stop_calls,
            stop_call_started_at_frame,
            stop_call_returned_at_frame,
        } = release.ok_or("PSX effects: release has not completed")?;
        let total = options.duration_frames + options.release_frames;
        let pcm16_delivery = self.delivery;
        let peak_magnitude = self.peak_magnitude;
        let clock = runtime.execution.audio_clock()?;
        Ok(EffectsReport {
            schema: "bof3.psx-effects-render/v4",
            stop_condition: "duration",
            cue_record,
            engine: "owned_us_driver",
            sample_rate: SAMPLE_RATE,
            identity: runtime.identity,
            selection: options.selection,
            history: options.history,
            startup: runtime.startup,
            initialization_calls: runtime.calls,
            play_call,
            poll_calls,
            state_after_play,
            state_after_body_poll,
            release_voices,
            stop_calls,
            body_frames: options.duration_frames,
            release_frames: options.release_frames,
            output_frames: total,
            safety_frames: options.safety_frames,
            stop_call_started_at_frame,
            stop_call_returned_at_frame,
            capture_start_frame,
            ram_control_model: runtime.execution.bus.spu_transfer().ram_control_model(),
            executed_frames: runtime.execution.audio_frames()? - capture_start_frame,
            execution_instructions: runtime.execution.cpu.instructions() - instruction_start,
            output_clock: serde_json::to_value(clock)?,
            peak_magnitude,
            pcm16_delivery,
            native_output_settings: runtime.execution.bus.spu_native_output_settings(),
            native_key_on_delay: runtime.execution.bus.spu_key_on_delay(),
            independent_pcm_validated: false,
            limitations: vec![
                "One event runs in a cold, host-staged bank. Repeated-event histories, cross-bank cues and original CD loading are unsupported.",
                "SDK notes use the explicit voice, program, tone, key, fine pitch and channel volumes; this does not recover a game cue mapping or classify a bank sample.",
                "Game cues use the selected local table row and guest allocation. Voice status is polled before playback and after the body. Release calls key off all 24 voices in the otherwise empty machine.",
                "The fixed tail includes safe-call cutoff delay and guest release. It may end before the sound becomes silent.",
                "The cooperative reference context uses 200000 retired opcodes per CPU quantum and 441 frames per consumer turn, starting before owned service initialization. It preserves producer and consumer state through preparation and excludes functional host services. Complete native timing and independent PCM agreement remain unverified.",
                "Vocal/XA streaming and multi-bank playback remain unsupported.",
            ],
        })
    }
}
