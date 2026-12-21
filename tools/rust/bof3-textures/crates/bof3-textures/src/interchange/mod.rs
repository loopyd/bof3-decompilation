//! Self-contained archive snapshots and validated, staged raw-upload edits.

pub(crate) mod edits;
mod export;
mod frame;
mod manifest;
mod pack;
mod publication;
mod reconstruct;
pub(crate) mod validation;
pub(crate) mod views;

pub use export::{Published, unpack, unpack_output};
pub use frame::{FrameArchive, FrameReport, FrameResource, frame};
pub use manifest::{BankImage, Export, Manifest, SCHEMA, Snapshot, load};
pub use pack::{PackReport, PackedFile, ResourceImpact, pack};
pub use publication::{Stage, publish_json, read_member};
pub(crate) use reconstruct::{rebuild, reconstruct};

pub(crate) mod animated;
pub(crate) mod animation;
pub(crate) mod composition;
pub(crate) mod party;
pub(crate) mod preview;
pub use preview::Info as Preview;
