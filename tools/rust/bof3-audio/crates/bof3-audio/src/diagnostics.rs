//! Offline checks of the embedded guest, game mapping and pitch tables.
use crate::{
    AudioError, AudioErrorKind, AudioResult,
    catalog::{Profile, mapping::Mapping},
    machine::driver::Image,
    voice::tuning::Reference,
};
use serde::Serialize;

pub use crate::machine::driver::Evidence as DriverIdentity;

/// The evidence returned by the audio doctor's offline checks.
#[derive(Debug, Serialize)]
pub struct Report {
    /// Version of this diagnostic report.
    pub schema: &'static str,
    /// Integrity, ABI and allocation metadata from the embedded driver.
    pub driver: DriverIdentity,
    /// Game revision and mapping scope associated with the driver.
    pub source_profile: Profile,
    /// Limits of the checks, independent of playback comparisons.
    pub scope: &'static str,
}

/// Validate the embedded driver and read its mapping and pitch tables.
///
/// # Errors
///
/// Returns [`AudioErrorKind::Integrity`] if a driver input or table fails validation.
///
/// # Examples
///
/// ```
/// let report = bof3_audio::diagnostics::inspect()?;
/// assert_eq!(report.driver.abi, "mips1-le-o32");
/// assert_eq!(report.source_profile.id, "bof3-us-slus-00422");
/// # Ok::<(), bof3_audio::AudioError>(())
/// ```
pub fn inspect() -> AudioResult<Report> {
    let integrity = |cause: Box<dyn std::error::Error + Send + Sync>| {
        AudioError::with_source(AudioErrorKind::Integrity, cause.to_string(), cause)
    };
    let image = Image::embedded().map_err(integrity)?;
    let mapping = Mapping::read(&image).map_err(integrity)?;
    Reference::from_driver(&image, None).map_err(integrity)?;
    Ok(Report {
        schema: "bof3.audio-doctor/v1",
        driver: image.evidence().clone(),
        source_profile: mapping.profile,
        scope: "embedded guest, catalog mapping and isolated pitch readiness. Playback fidelity is not established",
    })
}
