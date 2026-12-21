//! Lossless conversion between indexed texels, little-endian palette words and PNG pixels.

pub(crate) mod bank;
pub(crate) mod bank_image;
pub(crate) mod formats;
pub(crate) mod lzss;
pub(crate) mod packed;
pub(crate) mod palette;
pub(crate) mod png;

pub use formats::{indices, words_from_indices};
pub use palette::Palette;
pub use png::{IndexedImage, WordImage, rgba_word, word_rgba};
