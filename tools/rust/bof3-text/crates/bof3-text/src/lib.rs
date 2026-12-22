//! In-memory BOF3 text editing, search and coverage.
//!
//! Start with [`catalog::Source`], then use [`catalog::select`] and [`interchange::export`].
//! Keep the original bytes and logical name for [`interchange::repack`].

pub mod analysis;
pub mod catalog;
pub mod codecs;
pub mod coverage;
pub mod discovery;
pub mod interchange;
pub mod search;
pub mod verification;

mod command;
mod digest;
mod error;
mod lexagraph;
mod literalindex;
mod models;
mod pack;
mod qualification;
mod query;
mod readers;
mod segmentmap;
mod syntax;
mod textindex;

pub use digest::sha256_hex;
pub use error::{Diagnostic, Error, ErrorKind, Result};
use qualification::{filters, original, textures, windows};
use readers::{executable, extract, game, inline, monsters, records};
