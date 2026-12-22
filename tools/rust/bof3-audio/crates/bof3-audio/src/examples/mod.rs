//! Development probes for the example binaries. All inputs are supplied in memory.
pub use crate::digest::sha256_hex;
use crate::{
    AudioError, AudioResult,
    archive::disc::DiscImage,
    interchange::{Delivery, Member},
    machine::image::{executable::Executable, profile::Profile},
};
use serde_json::Value;

/// Inputs for a reference playback diagnostic.
pub struct Runtime {
    pub executable: Vec<u8>,
    pub firmware: Vec<u8>,
    pub archive: Vec<u8>,
}

/// Optional dynamic playback for the closure audit.
pub struct Playback {
    pub firmware: Vec<u8>,
    pub archive: Vec<u8>,
    pub sequence: usize,
    pub frames: u64,
}

/// Physical entries and bounded observation intervals in stereo frames.
pub struct BankProbe {
    pub header: usize,
    pub body: usize,
    pub frames: u32,
    pub tail: u32,
}

/// Recover the four original XA extents in the verified US disc image.
///
/// # Errors
///
/// Rejects unrecognized executable, invalid sectors and missing extents.
pub fn recover_xa(track: Vec<u8>) -> AudioResult<Delivery<Value>> {
    let disc = DiscImage::from_bytes(track)?;
    let executable = Executable::from_bytes(disc.read_file("SLUS_004.22")?)?;
    Profile::identify(&executable)?;
    let mut files = Vec::new();
    let mut streams = Vec::new();
    for name in [
        "BIN/BMAG_XA/MAGIC00.STR",
        "BIN/SCE_XA/S_XA00.STR",
        "BIN/SCE_XA/VOICE.STR",
        "LOGO/CAPCOM30.STR",
    ] {
        let entry = disc
            .files()
            .get(name)
            .ok_or("expected US stream is absent")?;
        let image = disc.read_xa(name)?;
        streams.push(serde_json::json!({"path":name,"lba":entry.lba,"iso_logical_bytes":entry.logical_bytes,
            "sectors":image.sectors().len(),"bytes":image.bytes().len(),"sha256":sha256_hex(image.bytes())}));
        files.push(Member {
            name: name.into(),
            bytes: image.bytes().to_vec(),
        });
    }
    Ok(Delivery {
        files,
        report: serde_json::json!({"schema":"bof3.audio-disc-stream-recovery/v1","streams":streams}),
    })
}

/// Create a frozen pitch context from original executable and captured RAM.
///
/// # Errors
///
/// The executable profile, RAM size and pitch tables must agree.
pub fn context(executable: Vec<u8>, ram: &[u8]) -> AudioResult<Vec<u8>> {
    let exe = Executable::from_bytes(executable)?;
    let context = crate::machine::reference::tuning::frozen_context(&exe, ram)?;
    context.to_bytes().map_err(AudioError::from)
}

mod initialization;

/// Observe BIOS services during the original audio initialization.
///
/// # Errors
///
/// Rejects malformed inputs or unsupported execution states.
pub fn initialization(runtime: Runtime) -> AudioResult<Value> {
    initialization::run(runtime).map_err(AudioError::from)
}

mod program;

/// Observe initial programs during reference playback.
///
/// # Errors
///
/// Rejects malformed inputs or unsupported execution states.
pub fn program(runtime: Runtime) -> AudioResult<Value> {
    program::run(runtime).map_err(AudioError::from)
}

mod silence;

/// Observe zero-step playback on an edited reference bank.
///
/// # Errors
///
/// Rejects malformed inputs or unsupported execution states.
pub fn silence(runtime: Runtime) -> AudioResult<Value> {
    silence::run(runtime).map_err(AudioError::from)
}

mod closure;

/// Audit code reachable from original entry points, optionally during playback.
///
/// # Errors
///
/// Rejects malformed inputs or unsupported execution states.
pub fn closure(executable: Vec<u8>, playback: Option<Playback>) -> AudioResult<Value> {
    closure::run(executable, playback).map_err(AudioError::from)
}

mod effects;

/// Observe a bounded SDK note with the original runtime.
///
/// # Errors
///
/// Rejects malformed inputs or unsupported execution states.
pub fn effects(
    runtime: Runtime,
    probe: BankProbe,
    note: crate::render::Note,
) -> AudioResult<(Value, Vec<u8>)> {
    effects::run(runtime, probe, note).map_err(AudioError::from)
}

mod cues;

/// Observe an event schedule with the original cue dispatcher.
///
/// # Errors
///
/// Rejects malformed inputs or unsupported execution states.
pub fn cues(
    runtime: Runtime,
    probe: BankProbe,
    auxiliary: usize,
    events: &str,
) -> AudioResult<(Value, Vec<u8>)> {
    cues::run(runtime, probe, auxiliary, events).map_err(AudioError::from)
}

mod runtime;

/// Run a bounded original EXE diagnostic after BIOS boot.
///
/// # Errors
///
/// Rejects malformed inputs or unsupported execution states.
pub fn runtime(firmware: Vec<u8>, executable: Vec<u8>, mode: &str) -> AudioResult<Value> {
    runtime::run(firmware, executable, mode).map_err(AudioError::from)
}

mod firmware;

/// Run a bounded ROM diagnostic using a supplied context and optional RAM bytes.
///
/// # Errors
///
/// Rejects malformed inputs or unsupported execution states.
pub fn firmware(firmware: Vec<u8>, context: &[u8], ram: Option<Vec<u8>>) -> AudioResult<Value> {
    firmware::run(firmware, context, ram).map_err(AudioError::from)
}

mod bank;

/// Observe original bank calls under the embedded kernel and optionally capture PCM.
///
/// # Errors
///
/// Rejects malformed inputs or unsupported execution states.
pub fn bank(
    executable: Vec<u8>,
    archive: Vec<u8>,
    playback: Option<(u32, u32)>,
    capture: bool,
) -> AudioResult<(Value, Vec<i16>)> {
    bank::run(executable, archive, playback, capture).map_err(AudioError::from)
}

pub mod mp3 {
    pub use crate::codec::mp3::{DECODER_DELAY, ENCODER_DELAY};
    use crate::{AudioError, AudioErrorKind, AudioResult, codec::mp3, codecs::Wave};

    /// Encode a quality probe with the production guard.
    ///
    /// # Errors
    ///
    /// Rejects unsupported inputs and codec failures.
    pub fn encode(wave: &Wave, bitrate: u32) -> AudioResult<Vec<u8>> {
        Ok(mp3::encode(wave, bitrate)?.bytes)
    }

    /// Inspect the MP3 frame structure without decoding.
    ///
    /// # Errors
    ///
    /// Rejects malformed frames and inconsistent streams.
    pub fn inspect(bytes: &[u8]) -> AudioResult<serde_json::Value> {
        serde_json::to_value(mp3::stream::inspect(bytes)?).map_err(|cause| {
            AudioError::with_source(
                AudioErrorKind::Internal,
                "serialize MP3 inspection",
                Box::new(cause),
            )
        })
    }
}

mod pitch;

/// Diagnose zero-step note-on values on the supplied corpus.
///
/// # Errors
///
/// Rejects malformed inputs or unsupported execution states.
pub fn pitch(
    executable: Vec<u8>,
    sources: &[crate::catalog::SourceInput<'_>],
) -> AudioResult<Value> {
    pitch::run(executable, sources).map_err(AudioError::from)
}

mod tuning;

/// Compare isolated and initialized pitch calls for supplied media.
///
/// # Errors
///
/// Rejects malformed inputs or unsupported execution states.
pub fn tuning(
    runtime: Runtime,
    playback_frames: u64,
    sources: &[crate::catalog::SourceInput<'_>],
) -> AudioResult<Value> {
    tuning::run(runtime, playback_frames, sources).map_err(AudioError::from)
}

mod coverage;

/// Audit auxiliary cue tables in the supplied EMI archives.
///
/// # Errors
///
/// Rejects malformed inputs or unsupported execution states.
pub fn coverage(
    executable: Vec<u8>,
    firmware: Vec<u8>,
    sources: &[crate::catalog::SourceInput<'_>],
) -> AudioResult<Value> {
    coverage::run(executable, firmware, sources).map_err(AudioError::from)
}

mod limits;

/// Observe cue limits using original media and a prior coverage report.
///
/// # Errors
///
/// Rejects malformed inputs or unsupported execution states.
pub fn limits(
    executable: Vec<u8>,
    bios: Vec<u8>,
    coverage: &[u8],
    sources: &[crate::catalog::SourceInput<'_>],
) -> AudioResult<Value> {
    limits::run(executable, bios, coverage, sources).map_err(AudioError::from)
}

mod encoding;

/// Evaluate MP3 and Vorbis encoders against retained PCM.
///
/// # Errors
///
/// Rejects malformed inputs or unsupported execution states.
pub fn encoding(input: Vec<u8>, target_rate: Option<u32>) -> AudioResult<Delivery<Value>> {
    encoding::run(input, target_rate).map_err(AudioError::from)
}
