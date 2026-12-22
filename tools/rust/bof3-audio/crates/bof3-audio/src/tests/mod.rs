mod archive;
mod bank;
mod catalog;
mod codec;
mod digest;
mod document;
#[path = "reference/document.rs"]
mod document_consumer;
pub(crate) mod files;
mod interchange;
mod music;
mod packing;
mod render;
mod sample;
mod sequence;
mod soundfont;
#[path = "support/soundfont/controls.rs"]
mod tone_controls;
mod voice;
mod xa;
