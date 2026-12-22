//! PCM16 WAVE, PSX sample ADPCM and extracted XA audio sectors.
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
