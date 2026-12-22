use super::RETURN;
use crate::{
    Result,
    digest::sha256_hex,
    machine::{
        bus::{Bus, Ram, Width},
        cpu::Cpu,
        driver::Image,
        image::{executable::ram_offset, profile::US_PITCH_SHA256},
    },
};
use serde::{Deserialize, Serialize};
use std::ops::Range;

pub(crate) const ADJACENT_RANGE: Range<u32> = 0x8018_4406..0x8018_445c;
const US_SCHEDULER: u32 = 0x8016_c548;
const INITIALIZED_SHA256: &str = "ba2acf60ab79f2ad78726f2e0ac08309e2b55c15d148911d23ed6d0091afd80f";
const ROUTINE_SHA256: &str = "7d0ddc9ba2af236e6c483444f6def9d03bf4917d10906ce1060d4785144b9679";

/// Origin of the bytes read by the note-on pitch routine.
#[derive(Clone, Copy, Debug, PartialEq, Eq, Serialize)]
#[serde(rename_all = "snake_case")]
pub enum PitchState {
    IsolatedExecutable,
    InitializedUsDriver,
    FrozenRuntimeGap,
}

impl PitchState {
    pub(crate) fn description(self) -> &'static str {
        match self {
            Self::IsolatedExecutable => "isolated executable",
            Self::InitializedUsDriver => "initialized US driver",
            Self::FrozenRuntimeGap => "frozen runtime",
        }
    }
}

#[derive(Clone, Debug, Serialize)]
pub struct RuntimeContext {
    #[serde(skip)]
    pub state: PitchState,
    pub ram_sha256: String,
    pub adjacent_data_sha256: String,
    pub pitch_routine_sha256: String,
    pub pitch_table_sha256: &'static str,
    pub scope: &'static str,
}

#[derive(Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
struct Document {
    schema: String,
    ram_sha256: String,
    adjacent_data_sha256: String,
    pitch_routine_sha256: String,
    pitch_table_sha256: String,
    adjacent_data: Vec<u8>,
}

pub(super) fn prepare(
    image: &Image,
    ram: &mut Ram,
    gap: u32,
    supplied: Option<&[u8]>,
) -> Result<RuntimeContext> {
    if let Some(bytes) = supplied {
        let context = FrozenPitchContext::from_bytes(bytes)?;
        for (index, &byte) in context.0.adjacent_data.iter().enumerate() {
            ram.write(gap + index as u32, Width::Byte, u32::from(byte))?;
        }
        return Ok(context.into_report());
    }
    let scheduler = image.data("audio_sequence_pitch_control_words", 4)?;
    if scheduler != gap + 0x42
        || ram.read(scheduler, Width::Word)? != image.entry("audio_sequence_scheduler")?
    {
        return Err("tuning: invalid scheduler pointer in the pitch data".into());
    }
    let mut cpu = Cpu::new(image.entry("audio_sequence_initialize_tick")?);
    cpu.set_register(4, 1);
    cpu.set_register(29, image.evidence().foreground_stack);
    cpu.set_register(31, RETURN);
    cpu.run_until(ram, RETURN, 200)
        .map_err(|error| format!("tuning: US tick initialization failed: {error}"))?;
    ram.write(scheduler, Width::Word, US_SCHEDULER)?;
    let offset = ram_offset(gap, ADJACENT_RANGE.len())?;
    let adjacent = &ram.bytes()[offset..offset + ADJACENT_RANGE.len()];
    let digest = sha256_hex(adjacent);
    if digest != INITIALIZED_SHA256 {
        return Err(format!("tuning: initialized US pitch data mismatch ({digest})").into());
    }
    Ok(RuntimeContext {
        state: PitchState::InitializedUsDriver,
        ram_sha256: sha256_hex(ram.bytes()),
        adjacent_data_sha256: digest,
        pitch_routine_sha256: ROUTINE_SHA256.into(),
        pitch_table_sha256: US_PITCH_SHA256,
        scope: "Isolated US driver after tick initialization with original scheduler address. The lookup region matches SLUS sound initialization. RAM hash identifies this isolated state.",
    })
}

pub struct FrozenPitchContext(Document);

impl FrozenPitchContext {
    pub fn from_bytes(bytes: &[u8]) -> Result<Self> {
        let document: Document = serde_json::from_slice(bytes)?;
        if document.schema != "bof3.audio-pitch-context/v1"
            || document.adjacent_data.len() != ADJACENT_RANGE.len()
            || document.ram_sha256.len() != 64
            || !document
                .ram_sha256
                .bytes()
                .all(|byte| byte.is_ascii_hexdigit())
            || document.adjacent_data_sha256 != sha256_hex(&document.adjacent_data)
            || document.pitch_routine_sha256 != ROUTINE_SHA256
            || document.pitch_table_sha256 != US_PITCH_SHA256
        {
            return Err("tuning context: invalid frozen US pitch context".into());
        }
        Ok(Self(document))
    }

    #[cfg(feature = "player")]
    pub fn to_bytes(&self) -> Result<Vec<u8>> {
        Ok(serde_json::to_vec_pretty(&self.0)?)
    }

    #[cfg(feature = "player")]
    pub(crate) fn from_capture(ram: &[u8]) -> Result<Self> {
        let offset = ram_offset(ADJACENT_RANGE.start, ADJACENT_RANGE.len())?;
        let adjacent_data = ram[offset..offset + ADJACENT_RANGE.len()].to_vec();
        let document = Document {
            schema: "bof3.audio-pitch-context/v1".into(),
            ram_sha256: sha256_hex(ram),
            adjacent_data_sha256: sha256_hex(&adjacent_data),
            pitch_routine_sha256: ROUTINE_SHA256.into(),
            pitch_table_sha256: US_PITCH_SHA256.into(),
            adjacent_data,
        };
        Ok(Self(document))
    }

    fn into_report(self) -> RuntimeContext {
        RuntimeContext {
            state: PitchState::FrozenRuntimeGap,
            ram_sha256: self.0.ram_sha256,
            adjacent_data_sha256: self.0.adjacent_data_sha256,
            pitch_routine_sha256: self.0.pitch_routine_sha256,
            pitch_table_sha256: US_PITCH_SHA256,
            scope: "isolated source-qualified pitch routine with a frozen supplied runtime gap; capture history, natural reachability, concurrent scheduling and PCM fidelity are unverified",
        }
    }
}
