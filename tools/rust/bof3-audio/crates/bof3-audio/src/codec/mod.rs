//! Shared sample codecs and sector checksums.
pub mod adpcm;
pub mod edc;
pub mod mp3;
pub mod quantization;
#[cfg(feature = "reference")]
pub mod rate;
pub mod vorbis;
