//! PCM16 WAVE, MPEG-1 Layer III, PSX sample ADPCM and extracted XA audio sectors.
pub use crate::codec::quantization::Loss;
pub use crate::interchange::wave::{OpaqueChunk, SampleLoop, Sampler, Wave};

pub mod adpcm {
    pub use crate::codec::adpcm::{
        BLOCK_BYTES, BLOCK_FRAMES, DecodedSample, History, SampleLoop, Termination, decode_sample,
        encoder::{Encoded, Options, Padding, Report, encode},
    };
}

pub mod xa {
    pub use crate::archive::XA_SECTOR_BYTES;
    pub use crate::codec::edc::Status as EdcStatus;
    pub use crate::xa::{
        Arithmetic, Decoder, Format, Histories, Stream,
        encoder::{Encoded, Encoder, Report},
    };
}

/// MPEG-1 Layer III encoding at an explicit bitrate.
pub mod mp3 {
    use super::Wave;
    use crate::AudioResult;

    /// Encode PCM without resampling. For validated music delivery, use
    /// [`crate::render::Encoding::Mp3`].
    ///
    /// # Errors
    ///
    /// Rejects unsupported input formats, bitrates and encoder failures.
    pub fn encode(wave: &Wave, bitrate_kbps: u32) -> AudioResult<Vec<u8>> {
        Ok(crate::codec::mp3::encode(wave, bitrate_kbps)?.bytes)
    }
}
