//! Qualified BOF3 graphics sources, reversible formats and asset packages.

pub mod catalog;
pub mod codecs;
pub mod interchange;
pub mod ranges;
pub mod targets;
pub mod verification;

mod digest;
mod error;
mod readers;

pub use error::{Error, Result};
