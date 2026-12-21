//! Select a classified resource, export one editable image, then rebuild its original files.
//!
//! A logical name identifies a qualified US source. The caller owns the input bytes,
//! image, companion and resulting archives. No filesystem access is needed.
//!
//! ```no_run
//! use bof3_textures::{Result, targets::{self, Archive, Request, Selector, Source, Still, View}};
//!
//! fn edit_bank(bytes: &[u8]) -> Result<()> {
//!     let original = Source { name: "BIN/BPLCHAR/BPLD012.EMI", bytes };
//!     let request = Request {
//!         selector: Selector::Id("SLUS_004.22:BIN/BPLCHAR/BPLD012.EMI#entry-007".into()),
//!         view: View::Png(Still {
//!             root: Some(0), image: Some(0), palette: Some(0), ..Still::default()
//!         }),
//!     };
//!     let pair = targets::export(&[original], &request)?;
//!     let archives = targets::repack(&pair.image, &pair.companion)?;
//!     let files = archives.iter().map(Archive::as_source).collect::<Vec<_>>();
//!     let report = targets::verify(&pair.image, &pair.companion, &files)?;
//!     assert_eq!(report.files[0].changed_bytes, 0);
//!     assert_eq!(archives[0].bytes, original.bytes);
//!     Ok(())
//! }
//! ```

mod atlas;
mod companion;
mod coordinates;
mod description;
pub mod files;
mod pixels;
mod plan;
mod program;
mod request;
mod selection;
pub(crate) mod sources;
mod sprite;
mod still;
#[cfg(test)]
mod tests;
mod workflow;

pub use crate::{
    interchange::{
        animated::AnimationContext,
        animation::PlaybackMode,
        party::PartyOrder,
        preview::{FrameContext, PaletteStage, ResidentFrameContext, SpriteFrameContext},
    },
    verification::targets::{Check, CheckedFile},
};
pub use coordinates::Extent;
pub use description::{Editable, Resolved, ResourceBinding};
pub use request::{Request, Selector, Still, View};
pub use sources::{MAX_FILE_BYTES, RELEASE, Source, SourceFile};
pub use workflow::{Archive, Export, export, repack, resolve, verify};

pub(crate) use plan::Changes;
pub(crate) use selection::Inputs;

pub const MAX_SOURCES: usize = 3;
pub const MAX_REQUEST_BYTES: usize = 1024 * 1024;
pub const MAX_IMAGE_BYTES: usize = crate::codecs::png::MAX_APNG_BYTES;
pub const MAX_COMPANION_BYTES: usize = 128 * 1024 * 1024;

/// Return the built-in original US source descriptors in release order.
pub fn inventory() -> crate::Result<Vec<SourceFile>> {
    Ok(sources::qualification()?.files)
}
