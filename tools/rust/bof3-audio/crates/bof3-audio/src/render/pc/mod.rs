//! Validated SMF/SoundFont inspection playback through the approved Rust engine.
//! BOF3 archive translation, PSX comparison and delivery codecs remain separate.

use super::{Native, Playback};
use crate::{AudioError, AudioErrorKind};
use crate::{
    Result,
    digest::sha256_hex,
    interchange::midi::{Message, Midi},
};
use rustysynth::{SoundFont, Synthesizer, SynthesizerSettings};
use serde::Serialize;
use std::{collections::BTreeSet, io::Cursor, sync::Arc};

/// PC playback lengths in output frames.
#[derive(Clone, Debug, serde::Deserialize)]
#[serde(deny_unknown_fields)]
pub struct Options {
    /// Output rate from 16,000 to 192,000 Hz.
    pub sample_rate: u32,
    /// Complete SMF restarts, not inferred BOF3 controller-loop traversals.
    pub repeats: u32,
    /// Fixed body duration; after the final replay, sustain the final synth state.
    pub duration_frames: Option<u64>,
    /// Frames after pedal release and all-notes-off.
    pub release_frames: u64,
    /// Maximum body and release length combined.
    pub safety_frames: u64,
}

impl Default for Options {
    fn default() -> Self {
        Self {
            sample_rate: 44100,
            repeats: 1,
            duration_frames: None,
            release_frames: 88200,
            safety_frames: 44100 * 600,
        }
    }
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Scheduled {
    pub frame: u64,
    pub status: u8,
    pub data: Vec<u8>,
    pub track: usize,
    pub event: usize,
}

#[derive(Clone, Debug)]
pub struct Schedule {
    pub events: Vec<Scheduled>,
    pub frames: u64,
    pub metadata_events: usize,
}

/// Validate before synthesis, and accumulate rational time without rounding each
/// delta. Equal-tick order is track index then event order; conductor track first.
pub fn schedule(midi: &Midi, sample_rate: u32) -> Result<Schedule> {
    midi.to_bytes()?; // Validate mutable public fields before indexing payloads.
    if !(16000..=192000).contains(&sample_rate) {
        return Err("PC render: sample rate must be 16000..192000 Hz".into());
    }
    let mut events: Vec<_> = midi
        .tracks
        .iter()
        .enumerate()
        .flat_map(|(track, t)| {
            t.events
                .iter()
                .enumerate()
                .map(move |(index, event)| (event.tick, track, index, event))
        })
        .collect();
    events.sort_by_key(|&(tick, track, index, _)| (tick, track, index));
    let mut tick = 0;
    let mut numerator = 0u128;
    let denominator = u128::from(midi.ppqn) * 1_000_000;
    let mut tempo = 500_000u32;
    let mut result = Schedule {
        events: Vec::new(),
        frames: 0,
        metadata_events: 0,
    };
    for (next_tick, track, index, event) in events {
        numerator = numerator
            .checked_add(u128::from(next_tick - tick) * u128::from(tempo) * u128::from(sample_rate))
            .ok_or("PC render: timing overflow")?;
        tick = next_tick;
        result.frames = (numerator / denominator)
            .try_into()
            .map_err(|_| "PC render: frame count overflow")?;
        let fail = |kind, detail: &str| -> Box<dyn std::error::Error + Send + Sync> {
            AudioError::new(
                kind,
                format!("PC render track {track} event {index} tick {tick}: {detail}"),
            )
            .into()
        };
        match &event.message {
            Message::Channel { status, data } => {
                match status & 0xf0 {
                    0x80 | 0x90 | 0xc0 | 0xe0 => (),
                    0xb0 if matches!(
                        data[0],
                        0 | 1 | 7 | 10 | 11 | 33 | 39 | 42 | 43 | 64 | 91 | 93 | 120 | 121 | 123
                    ) => {}
                    0xb0 => {
                        return Err(fail(
                            AudioErrorKind::Unsupported,
                            &format!(
                                "unsupported controller {}; NRPN/RPN and game loops require translation",
                                data[0]
                            ),
                        ));
                    }
                    _ => {
                        return Err(fail(
                            AudioErrorKind::Unsupported,
                            &format!("unsupported channel status {status:#04x}"),
                        ));
                    }
                }
                result.events.push(Scheduled {
                    frame: result.frames,
                    status: *status,
                    data: data.clone(),
                    track,
                    event: index,
                });
            }
            Message::Meta { kind, data } => {
                result.metadata_events += 1;
                match *kind {
                    0x51 if data.len() == 3 && (midi.format == 0 || track == 0) => {
                        tempo = u32::from_be_bytes([0, data[0], data[1], data[2]]);
                        if tempo == 0 {
                            return Err(fail(AudioErrorKind::InvalidInput, "zero tempo"));
                        }
                    }
                    0x2f => (),
                    0x01..=0x07 => (), // Textual metadata has no MIDI synthesis effect.
                    0x00 if data.len() == 2 => (),
                    0x58 if data.len() == 4 && data[0] != 0 && data[1] <= 7 => (),
                    0x59 if data.len() == 2
                        && (-7..=7).contains(&(data[0] as i8))
                        && data[1] <= 1 => {}
                    _ => {
                        return Err(fail(
                            AudioErrorKind::InvalidInput,
                            &format!(
                                "unsupported or malformed meta {kind:#04x}; format-1 tempo belongs in track 0"
                            ),
                        ));
                    }
                }
            }
            Message::SysEx { .. } => {
                return Err(fail(
                    AudioErrorKind::Unsupported,
                    "SysEx playback is unsupported",
                ));
            }
        }
    }
    if result.frames == 0 {
        return Err("PC render: zero-length MIDI is not repeatable".into());
    }
    Ok(result)
}

#[derive(Clone, Debug, Serialize)]
pub struct Report {
    pub schema: &'static str,
    pub engine: &'static str,
    pub midi_sha256: String,
    pub soundfont_sha256: String,
    pub sample_rate: u32,
    pub channels: u16,
    pub sequence_frames: u64,
    pub body_frames: u64,
    pub release_frames: u64,
    pub output_frames: u64,
    pub requested_repeats: u32,
    pub started_repeats: u32,
    pub duration_cutoff: bool,
    pub post_sequence_frames: u64,
    pub safety_frames: u64,
    pub scheduled_channel_events: usize,
    pub metadata_events: usize,
    pub clipped_samples: u64,
    pub peak: f32,
    pub limitations: Vec<&'static str>,
}

pub(super) struct Prepared {
    schedule: Arc<Schedule>,
    font: Arc<SoundFont>,
    pub(super) report: Report,
}

pub(super) fn prepare(midi_bytes: &[u8], sf2_bytes: &[u8], options: &Options) -> Result<Prepared> {
    if options.repeats == 0 {
        return Err("PC render: repeats must be positive".into());
    }
    let midi = Midi::from_bytes(midi_bytes)?;
    let schedule = schedule(&midi, options.sample_rate)?;
    let total = schedule
        .frames
        .checked_mul(u64::from(options.repeats))
        .ok_or("PC render: repeat duration overflow")?;
    let body = options.duration_frames.unwrap_or(total);
    if body == 0 {
        return Err("PC render: duration must be positive".into());
    }
    let output = body
        .checked_add(options.release_frames)
        .ok_or("PC render: duration overflow")?;
    if output > options.safety_frames {
        return Err(AudioError::new(
            AudioErrorKind::Timeout,
            format!(
                "PC render: {output} frames exceed safety limit {}; no output published",
                options.safety_frames
            ),
        )
        .into());
    }
    if output > (u64::from(u32::MAX) - 64) / 4 {
        return Err(AudioError::new(
            AudioErrorKind::Capacity,
            "PC render: PCM exceeds RIFF capacity",
        )
        .into());
    }
    let font = Arc::new(SoundFont::new(&mut Cursor::new(sf2_bytes))?);
    require_presets(&schedule, &font)?;
    let report = Report {
        schema: "bof3.audio.pc-render/v1",
        engine: "rustysynth-1.3.6",
        midi_sha256: sha256_hex(midi_bytes),
        soundfont_sha256: sha256_hex(sf2_bytes),
        sample_rate: options.sample_rate,
        channels: 2,
        sequence_frames: schedule.frames,
        body_frames: body,
        release_frames: options.release_frames,
        output_frames: output,
        requested_repeats: options.repeats,
        started_repeats: 0,
        duration_cutoff: body < total,
        post_sequence_frames: body.saturating_sub(total),
        safety_frames: options.safety_frames,
        scheduled_channel_events: schedule.events.len(),
        metadata_events: schedule.metadata_events,
        clipped_samples: 0,
        peak: 0.0,
        limitations: vec![
            "Whole-file repeats reset synthesis state; BOF3 controller-loop regions are not inferred.",
            "MIDI time is floored to output frames; the engine applies changes at 8-frame block boundaries (up to 7 additional frames).",
            "RustySynth SoundFont behavior, 256-voice limit, effects enabled, master volume 0.5; voice stealing and SF2 approximations remain possible.",
            "PCM16 rounding and clipping are reported; no dither is applied.",
            "The fixed release tail may end before long envelopes or effects have decayed.",
            "PSX fidelity, BOF3 event translation and MP3/Ogg delivery are not verified by this render.",
        ],
    };
    Ok(Prepared {
        schedule: Arc::new(schedule),
        font,
        report,
    })
}

impl Prepared {
    pub(super) fn start(&self) -> Result<Player> {
        let mut settings = SynthesizerSettings::new(i32::try_from(self.report.sample_rate)?);
        settings.block_size = 8;
        settings.maximum_polyphony = 256;
        settings.enable_reverb_and_chorus = true;
        let mut synth = Synthesizer::new(&self.font, &settings)?;
        synth.set_master_volume(0.5);
        synth.reset();
        let mut report = self.report.clone();
        report.started_repeats = 1;
        Ok(Player {
            synth,
            report,
            schedule: Arc::clone(&self.schedule),
            position: 0,
            repeat_start: 0,
            next_event: 0,
            released: false,
        })
    }
}

pub(super) struct Player {
    synth: Synthesizer,
    schedule: Arc<Schedule>,
    pub(super) report: Report,
    position: u64,
    repeat_start: u64,
    next_event: usize,
    released: bool,
}

impl Player {
    fn next_boundary(&mut self) -> u64 {
        if self.released {
            return self.report.output_frames;
        }
        let body = self.report.body_frames;
        loop {
            let local = self.position - self.repeat_start;
            while let Some(event) = self.schedule.events.get(self.next_event) {
                if event.frame > local {
                    break;
                }
                self.synth.process_midi_message(
                    i32::from(event.status & 15),
                    i32::from(event.status & 0xf0),
                    i32::from(event.data[0]),
                    i32::from(*event.data.get(1).unwrap_or(&0)),
                );
                self.next_event += 1;
            }
            if self.position == body {
                for channel in 0..16 {
                    self.synth.process_midi_message(channel, 0xb0, 64, 0);
                }
                self.synth.note_off_all(false);
                self.released = true;
                return self.report.output_frames;
            }
            if let Some(event) = self.schedule.events.get(self.next_event) {
                return body.min(self.repeat_start + event.frame);
            }
            if self.report.started_repeats == self.report.requested_repeats {
                return body;
            }
            if local < self.schedule.frames {
                return body.min(self.repeat_start + self.schedule.frames);
            }
            self.synth.reset();
            self.report.started_repeats += 1;
            self.repeat_start = self.position;
            self.next_event = 0;
        }
    }
}

impl Playback for Player {
    fn end(&self) -> Option<u64> {
        Some(self.report.output_frames)
    }

    fn append(&mut self, frames: u64, pcm: &mut Vec<i16>, native: &mut Native<'_>) -> Result<()> {
        let limit = self.report.output_frames.min(self.position + frames);
        while self.position < limit {
            let end = limit.min(self.next_boundary());
            append(
                &mut self.synth,
                end - self.position,
                pcm,
                &mut self.report,
                native,
            )?;
            self.position = end;
        }
        Ok(())
    }
}

#[cfg(test)]
pub struct Rendered {
    pub wave: crate::interchange::wave::Wave,
    pub report: Report,
}

#[cfg(test)]
pub fn render(midi_bytes: &[u8], sf2_bytes: &[u8], options: &Options) -> Result<Rendered> {
    let mut player = prepare(midi_bytes, sf2_bytes, options)?.start()?;
    let wave = player.drain(options.sample_rate, &mut |_| Ok(()))?;
    Ok(Rendered {
        wave,
        report: player.report,
    })
}

pub(crate) fn require_presets(schedule: &Schedule, font: &SoundFont) -> Result<()> {
    let presets: BTreeSet<_> = font
        .get_presets()
        .iter()
        .map(|p| (p.get_bank_number(), p.get_patch_number()))
        .collect();
    let mut bank = [0i32; 16];
    bank[9] = 128;
    let mut program = [0i32; 16];
    for event in &schedule.events {
        let channel = usize::from(event.status & 15);
        match event.status & 0xf0 {
            0xb0 if event.data[0] == 0 => {
                bank[channel] = i32::from(event.data[1]) + if channel == 9 { 128 } else { 0 }
            }
            0xc0 => program[channel] = i32::from(event.data[0]),
            0x90 if event.data[1] != 0 && !presets.contains(&(bank[channel], program[channel])) => {
                return Err(AudioError::new(AudioErrorKind::Unsupported, format!("PC render track {} event {}: missing SoundFont bank {} program {} for channel {}; timbre substitution rejected",
                    event.track, event.event, bank[channel], program[channel], channel)).into());
            }
            _ => (),
        }
    }
    Ok(())
}

fn append(
    synth: &mut Synthesizer,
    frames: u64,
    pcm: &mut Vec<i16>,
    report: &mut Report,
    native: &mut Native<'_>,
) -> Result<()> {
    let mut left = [0f32; 1024];
    let mut right = [0f32; 1024];
    let mut pairs = [[0f32; 2]; 1024];
    let mut remaining = frames;
    while remaining != 0 {
        let count = remaining.min(left.len() as u64) as usize;
        synth.render(&mut left[..count], &mut right[..count]);
        for (pair, (&l, &r)) in pairs[..count]
            .iter_mut()
            .zip(left[..count].iter().zip(&right[..count]))
        {
            *pair = [l, r];
        }
        native(&pairs[..count])?;
        for pair in &pairs[..count] {
            for &sample in pair {
                if !sample.is_finite() {
                    return Err("PC render: engine produced nonfinite PCM".into());
                }
                report.peak = report.peak.max(sample.abs());
                let scaled = (f64::from(sample) * 32768.0).round();
                if scaled < f64::from(i16::MIN) || scaled > f64::from(i16::MAX) {
                    report.clipped_samples += 1;
                }
                pcm.push(scaled.clamp(f64::from(i16::MIN), f64::from(i16::MAX)) as i16);
            }
        }
        remaining -= count as u64;
    }
    Ok(())
}

pub mod archive;
