//! BOF3 catalog, preservation, codecs and frame-addressed playback.
#![forbid(unsafe_code)]

mod error;
pub use error::{AudioError, AudioErrorKind, AudioResult};
pub mod codecs;
#[cfg(feature = "player")]
pub mod development;
pub mod diagnostics;
#[cfg(feature = "reference")]
pub mod examples;

mod archive;
mod bank;
pub mod catalog;
mod codec;
mod digest;
mod document;
pub mod interchange;
mod machine;
mod music;
mod packing;
pub mod render;
mod sample;
mod sequence;
mod soundfont;
pub mod verification;
mod voice;
mod xa;

type Result<T> = std::result::Result<T, Box<dyn std::error::Error + Send + Sync>>;

mod driver;

#[cfg(test)]
mod tests;
