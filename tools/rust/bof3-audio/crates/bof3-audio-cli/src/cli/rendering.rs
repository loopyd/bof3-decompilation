//! PC interchange and owned-driver rendering with verified publication.
use super::{string, value};
use crate::{
    Result, inputs,
    publication::{self, Publication},
};
use bof3_audio::render::{
    self, Encoding, Note, PcArchiveOptions, PcOptions, PsxOptions, Selection, XaHistory, XaOptions,
};
use std::{ffi::OsString, path::PathBuf};

pub const HELP: &str = "
  render --mode music --engine pc --midi FILE --soundfont FILE --output NEW_DIR
    [--sample-rate HZ] [--repeats N] [--duration SECONDS] [--tail SECONDS]
  [--timeout SECONDS] [--json]
render --mode music --engine pc --archive EMI
  --sequence INDEX --allow-approximations --output NEW_DIR
  [--duration SECONDS | --loops N] [--sample-rate HZ] [--tail SECONDS] [--pitch-context CONTEXT_JSON]
  [--timeout SECONDS] [--json]
  render --mode music --engine psx --archive EMI
    --sequence INDEX --output NEW_DIR [--duration SECONDS | --loops N] [--layout 0|1|2]
    [--tail SECONDS] [--timeout SECONDS] [--json]
  render --mode sfx --engine psx --archive EMI
    --header-entry INDEX --body-entry INDEX --history cold --duration SECONDS
    --voice V --program P --tone T --key K --fine F --left L --right R
    --output NEW_DIR [--layout 0|1|2] [--tail SECONDS] [--timeout SECONDS] [--json]
  For a local game cue, replace the seven note options with --auxiliary-entry INDEX --cue-row ROW.
  render --mode xa --engine psx --track RAW_DATA --toc TOC_JSON
    --cue PACKED_ID --history cold --output NEW_DIR [--duration SECONDS]
    [--tail SECONDS] [--timeout SECONDS] [--json]
  [--format wav|ogg|mp3] [--quality 0.7] [--bitrate 192]
  Writes render.wav and render.json after validation, plus the requested encoded file.
Output must not exist. Vorbis quality is fixed at 0.7; MP3 is fixed at 192 kbit/s.
PC MIDI defaults: 44100 Hz, one file play; explicit --repeats resets the synth.
PC archive defaults: two infinite-loop traversals, intro once, finite loops retained.
Archive translation requires --allow-approximations. Only the selected sequence plays.
PC archives use initialized US pitch unless you supply --pitch-context CONTEXT_JSON.
  Both engines default to a 2-second tail and 600-second audio safety limit.
  PSX layout defaults to the first game layout that fits the archive; --layout overrides it.
PSX uses the verified US profile and explicit reference clocks at 44100 Hz.
  PSX defaults to two infinite-loop traversals or the first end marker, with encoded finite loops retained.
--duration sets a fixed body length instead of --loops. Independent PCM fidelity remains open.
  SFX requires a cold bank and one explicit note or local cue; repeated histories and cross-bank cues are unsupported.
  XA requires a complete recognized US source in a raw 2352-byte DATA track and an explicit bof3.disc-toc/v1 JSON.
  XA cue IDs accept decimal or 0x hexadecimal. Without --duration, the body ends at guest idle after Pause.
  MP3 delivery decodes and checks each output; failed presentation or quality publishes nothing.
";

pub fn run(mut args: impl Iterator<Item = OsString>) -> Result<u8> {
    let (mut mode, mut engine) = (None, None);
    let (mut midi, mut font, mut output) = (None, None, None);
    let mut archive = None;
    let (mut sequence, mut layout, mut loops) = (None, None, None);
    let (mut rate, mut repeats) = (None, None);
    let (mut duration, mut tail, mut timeout) = (None, None, None);
    let (mut format, mut quality, mut bitrate) = (None, None, None);
    let (mut header_entry, mut body_entry, mut auxiliary_entry, mut cue_row) =
        (None, None, None, None);
    let (mut voice, mut program, mut tone, mut key, mut fine, mut left, mut right) =
        (None, None, None, None, None, None, None);
    let mut history = None;
    let (mut track, mut toc, mut xa_cue) = (None, None, None);
    let mut json = false;
    let mut allow_approximations = false;
    let mut pitch_context = None;
    while let Some(arg) = args.next() {
        let flag = arg.to_str().ok_or("render option must be UTF-8")?;
        match flag {
            "--pitch-context" if pitch_context.is_none() => {
                pitch_context = Some(PathBuf::from(value(&mut args, flag)?));
            }
            "--mode" if mode.is_none() => mode = Some(string(&mut args, flag)?),
            "--engine" if engine.is_none() => engine = Some(string(&mut args, flag)?),
            "--midi" if midi.is_none() => midi = Some(PathBuf::from(value(&mut args, flag)?)),
            "--soundfont" if font.is_none() => font = Some(PathBuf::from(value(&mut args, flag)?)),
            "--output" if output.is_none() => output = Some(PathBuf::from(value(&mut args, flag)?)),
            "--archive" if archive.is_none() => {
                archive = Some(PathBuf::from(value(&mut args, flag)?))
            }
            "--executable" | "--bios" | "--pitch-ram" => {
                return Err(
                    "render uses the embedded driver. Use --pitch-context JSON for frozen tuning."
                        .into(),
                );
            }
            "--track" if track.is_none() => track = Some(PathBuf::from(value(&mut args, flag)?)),
            "--toc" if toc.is_none() => toc = Some(PathBuf::from(value(&mut args, flag)?)),
            "--cue" if xa_cue.is_none() => {
                let text = string(&mut args, flag)?;
                xa_cue = Some(match text.strip_prefix("0x") {
                    Some(hex) => u16::from_str_radix(hex, 16)?,
                    None => text.parse()?,
                });
            }
            "--sequence" if sequence.is_none() => {
                sequence = Some(string(&mut args, flag)?.parse()?)
            }
            "--loops" if loops.is_none() => loops = Some(string(&mut args, flag)?.parse()?),
            "--layout" if layout.is_none() => layout = Some(string(&mut args, flag)?.parse()?),
            "--sample-rate" if rate.is_none() => rate = Some(string(&mut args, flag)?.parse()?),
            "--repeats" if repeats.is_none() => repeats = Some(string(&mut args, flag)?.parse()?),
            "--duration" if duration.is_none() => duration = Some(string(&mut args, flag)?),
            "--tail" if tail.is_none() => tail = Some(string(&mut args, flag)?),
            "--timeout" if timeout.is_none() => timeout = Some(string(&mut args, flag)?),
            "--format" if format.is_none() => format = Some(string(&mut args, flag)?),
            "--quality" if quality.is_none() => {
                quality = Some(string(&mut args, flag)?.parse::<f32>()?)
            }
            "--bitrate" if bitrate.is_none() => {
                bitrate = Some(string(&mut args, flag)?.parse::<u32>()?)
            }
            "--json" if !json => json = true,
            "--header-entry" if header_entry.is_none() => {
                header_entry = Some(string(&mut args, flag)?.parse()?)
            }
            "--body-entry" if body_entry.is_none() => {
                body_entry = Some(string(&mut args, flag)?.parse()?)
            }
            "--auxiliary-entry" if auxiliary_entry.is_none() => {
                auxiliary_entry = Some(string(&mut args, flag)?.parse()?)
            }
            "--cue-row" if cue_row.is_none() => cue_row = Some(string(&mut args, flag)?.parse()?),
            "--voice" if voice.is_none() => voice = Some(string(&mut args, flag)?.parse()?),
            "--program" if program.is_none() => program = Some(string(&mut args, flag)?.parse()?),
            "--tone" if tone.is_none() => tone = Some(string(&mut args, flag)?.parse()?),
            "--key" if key.is_none() => key = Some(string(&mut args, flag)?.parse()?),
            "--fine" if fine.is_none() => fine = Some(string(&mut args, flag)?.parse()?),
            "--left" if left.is_none() => left = Some(string(&mut args, flag)?.parse()?),
            "--right" if right.is_none() => right = Some(string(&mut args, flag)?.parse()?),
            "--history" if history.is_none() => history = Some(string(&mut args, flag)?),
            "--allow-approximations" if !allow_approximations => allow_approximations = true,
            _ => return Err(format!("unknown or duplicate render option {flag:?}").into()),
        }
    }
    let sfx = mode.as_deref() == Some("sfx");
    let xa_mode = mode.as_deref() == Some("xa");
    if !matches!(
        (mode.as_deref(), engine.as_deref()),
        (Some("music"), Some("pc" | "psx")) | (Some("sfx" | "xa"), Some("psx"))
    ) {
        return Err("render requires --mode music --engine pc|psx, --mode sfx --engine psx, or --mode xa --engine psx; other combinations are not implemented".into());
    }
    let note_options = [voice, program, tone, key, fine, left, right];
    if !sfx
        && (header_entry.is_some()
            || body_entry.is_some()
            || auxiliary_entry.is_some()
            || cue_row.is_some()
            || note_options.iter().any(Option::is_some))
    {
        return Err("render: bank entry, note, cue and history options require --mode sfx".into());
    }
    if history.is_some() && !sfx && !xa_mode {
        return Err("render: --history requires --mode sfx or xa".into());
    }
    if !xa_mode && (track.is_some() || toc.is_some() || xa_cue.is_some()) {
        return Err("render: --track, --toc and --cue require --mode xa".into());
    }
    let output = output.ok_or("render requires --output NEW_DIR")?;
    if pitch_context.is_some()
        && !(mode.as_deref() == Some("music")
            && engine.as_deref() == Some("pc")
            && archive.is_some())
    {
        return Err("render: --pitch-context requires a PC music archive input".into());
    }
    publication::require_absent(&output)?;
    let rate = rate.unwrap_or(44100);
    let format = match format.as_deref().unwrap_or("wav") {
        "wav" if quality.is_none() => Encoding::Wave,
        "wav" => return Err("render: --quality requires --format ogg".into()),
        "ogg" => {
            if quality.is_some_and(|value| value != 0.7) {
                return Err("render: accepted Vorbis delivery quality is 0.7; other settings remain unaccepted".into());
            }
            Encoding::Vorbis
        }
        "mp3" => {
            if quality.is_some() {
                return Err("render: --quality requires --format ogg".into());
            }
            if bitrate.is_some_and(|value| value != 192) {
                return Err("render: accepted MP3 delivery bitrate is 192 kbit/s".into());
            }
            Encoding::Mp3
        }
        _ => return Err("render: --format must be wav, ogg or mp3".into()),
    };
    if bitrate.is_some() && !matches!(format, Encoding::Mp3) {
        return Err("render: --bitrate requires --format mp3".into());
    }
    format.validate(rate)?;
    let release_frames = frames(tail.as_deref().unwrap_or("2"), rate)?;
    let safety_frames = frames(timeout.as_deref().unwrap_or("600"), rate)?;
    let duration_frames = duration.as_deref().map(|s| frames(s, rate)).transpose()?;
    let rendered = if xa_mode {
        if midi.is_some()
            || font.is_some()
            || archive.is_some()
            || sequence.is_some()
            || layout.is_some()
            || loops.is_some()
            || repeats.is_some()
            || allow_approximations
        {
            return Err("XA render accepts raw DATA, TOC and cue inputs; music, bank, sequence, layout, loop and approximation options are invalid".into());
        }
        if rate != render::SAMPLE_RATE {
            return Err("XA render requires 44100 Hz output".into());
        }
        if history.as_deref() != Some("cold") {
            return Err(
                "XA render requires --history cold; incoming or repeated histories are unsupported"
                    .into(),
            );
        }
        let options = XaOptions {
            cue: xa_cue.ok_or("XA render requires --cue PACKED_ID")?,
            history: XaHistory::Cold,
            duration_frames,
            release_frames,
            safety_frames,
        };
        options.validate()?;
        let track = track.ok_or("XA render requires --track RAW_DATA")?;
        let toc = toc.ok_or("XA render requires --toc TOC_JSON")?;
        render::offline(Selection::Xa {
            source: inputs::name(&track)?,
            track: &inputs::read(&track)?,
            toc: &inputs::read(&toc)?,
            options,
        })?
    } else if sfx {
        if midi.is_some()
            || font.is_some()
            || sequence.is_some()
            || loops.is_some()
            || repeats.is_some()
            || allow_approximations
        {
            return Err("PSX effects render accepts bank and playback options; MIDI, SoundFont, executable, sequence, loops, repeats and approximation options are invalid".into());
        }
        if rate != render::SAMPLE_RATE {
            return Err("PSX effects render requires 44100 Hz output".into());
        }
        if history.as_deref() != Some("cold") {
            return Err("PSX effects render requires --history cold; other playback histories are unsupported".into());
        }
        let selection = match (auxiliary_entry, cue_row) {
            (Some(auxiliary_entry), Some(row)) if note_options.iter().all(Option::is_none) => render::EffectsSelection::GameCue { auxiliary_entry, row },
            (None, None) => render::EffectsSelection::SdkNote { note: Note {
                voice: voice.ok_or("PSX effects render: SDK notes require --voice")?,
                program: program.ok_or("PSX effects render: SDK notes require --program")?,
                tone: tone.ok_or("PSX effects render: SDK notes require --tone")?,
                key: key.ok_or("PSX effects render: SDK notes require --key")?,
                fine: fine.ok_or("PSX effects render: SDK notes require --fine")?,
                left: left.ok_or("PSX effects render: SDK notes require --left")?,
                right: right.ok_or("PSX effects render: SDK notes require --right")?,
            } },
            _ => return Err("PSX effects render: select either all seven SDK note options or --auxiliary-entry with --cue-row".into()),
        };
        let options = render::EffectsOptions {
            header_entry: header_entry.ok_or(
                "PSX effects render requires --header-entry INDEX, qualified by --archive",
            )?,
            body_entry: body_entry
                .ok_or("PSX effects render requires --body-entry INDEX, qualified by --archive")?,
            layout,
            selection,
            history: render::EffectsHistory::Cold,
            duration_frames: duration_frames
                .ok_or("PSX effects render requires --duration SECONDS")?,
            release_frames,
            safety_frames,
        };
        options.validate()?;
        let path = archive.ok_or("PSX effects render requires --archive")?;
        render::offline(Selection::Effects {
            source: inputs::name(&path)?,
            archive: &inputs::read(&path)?,
            options,
        })?
    } else if let (Some("pc"), Some(path)) = (engine.as_deref(), archive.as_ref()) {
        if midi.is_some() || font.is_some() || layout.is_some() || repeats.is_some() {
            return Err("PC archive render accepts --loops or --duration; MIDI/SoundFont/--repeats are a separate input mode, layout is PSX-only".into());
        }
        let options = PcArchiveOptions {
            pitch_context: pitch_context.as_deref().map(inputs::read).transpose()?,
            sequence: sequence
                .ok_or("PC archive render requires --sequence INDEX, qualified by --archive")?,
            loops,
            allow_approximations,
            playback: PcOptions {
                sample_rate: rate,
                repeats: 1,
                duration_frames,
                release_frames,
                safety_frames,
            },
        };
        options.validate()?;
        render::offline(Selection::PcArchive {
            source: inputs::name(path)?,
            archive: &inputs::read(path)?,
            options,
        })?
    } else if engine.as_deref() == Some("pc") {
        if sequence.is_some() || layout.is_some() || loops.is_some() || allow_approximations {
            return Err("PC render accepts MIDI/SoundFont inputs; archive, executable, sequence, loop and layout options are invalid for PC MIDI rendering".into());
        }
        render::offline(Selection::Midi {
            midi: &inputs::read(&midi.ok_or("render requires --midi")?)?,
            soundfont: &inputs::read(&font.ok_or("render requires --soundfont")?)?,
            options: PcOptions {
                sample_rate: rate,
                repeats: repeats.unwrap_or(1),
                duration_frames,
                release_frames,
                safety_frames,
            },
        })?
    } else {
        if midi.is_some() || font.is_some() || repeats.is_some() || allow_approximations {
            return Err("PSX render accepts an archive; MIDI/SoundFont and whole-file --repeats are PC options. use --loops for PSX sequence loops".into());
        }
        if rate != render::SAMPLE_RATE {
            return Err("PSX render requires 44100 Hz output".into());
        }
        let options = PsxOptions {
            sequence: sequence
                .ok_or("PSX render requires --sequence INDEX, qualified by --archive")?,
            layout,
            body: match (duration_frames, loops) {
                (Some(_), Some(_)) => {
                    return Err("PSX render: --duration and --loops are mutually exclusive".into());
                }
                (Some(frames), None) => render::Body::Duration(frames),
                (None, count) => render::Body::Loops(count.unwrap_or(2)),
            },
            release_frames,
            safety_frames,
        };
        options.validate()?;
        let path = archive.ok_or("PSX render requires --archive")?;
        render::offline(Selection::Psx {
            source: inputs::name(&path)?,
            archive: &inputs::read(&path)?,
            options,
        })?
    };
    let frames = rendered.wave.frames();
    let delivery = rendered.deliver(format)?;
    let report = &delivery.report;
    let report_bytes = serde_json::to_vec_pretty(report)?;
    let transaction = Publication::new(&output)?;
    let wave_path = transaction.staging.join("render.wav");
    publication::write_new(&wave_path, &delivery.wav)?;
    publication::write_new(&transaction.staging.join("render.json"), &report_bytes)?;
    let encoded = if let Some((name, bytes)) = &delivery.encoded {
        let path = transaction.staging.join(name);
        publication::write_new(&path, bytes)?;
        Some(inputs::read(&path)?)
    } else {
        None
    };
    delivery.verify(&inputs::read(&wave_path)?, encoded.as_deref())?;
    transaction.publish()?;
    if json {
        println!("{}", String::from_utf8(report_bytes)?);
    } else {
        println!(
            "{}: {} stereo frames at {} Hz",
            output.display(),
            frames,
            rate
        );
        println!(
            "Body: {} frames; tail: {}; audio safety limit: {}",
            report["body_frames"], report["release_frames"], report["safety_frames"]
        );
        if let Some(limitations) = report["limitations"].as_array() {
            for limitation in limitations {
                println!("Note: {}", limitation.as_str().unwrap_or(""));
            }
        }
    }
    Ok(0)
}

fn frames(seconds: &str, rate: u32) -> Result<u64> {
    let value: f64 = seconds.parse()?;
    let frames = value * f64::from(rate);
    if !value.is_finite() || value < 0.0 || frames >= u64::MAX as f64 {
        return Err("render: seconds must be finite, nonnegative and representable".into());
    }
    Ok(frames.round() as u64)
}
