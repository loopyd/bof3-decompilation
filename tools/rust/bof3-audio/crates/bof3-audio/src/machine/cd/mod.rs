//! CD drive, transfer and audio components with explicit caller-owned state.

pub mod audio;
pub mod data;
pub mod dma;
pub mod drive;
pub(crate) mod filter;
pub mod host;
pub mod media;
pub mod position;
pub mod queue;
