use serde::Serialize;
use std::{error::Error, fmt};

type Cause = Box<dyn Error + Send + Sync>;
pub type AudioResult<T> = std::result::Result<T, AudioError>;

#[derive(Clone, Copy, Debug, Eq, PartialEq, Serialize)]
#[serde(rename_all = "snake_case")]
#[non_exhaustive]
pub enum AudioErrorKind {
    InvalidInput,
    InvalidSeek,
    Ambiguous,
    NotFound,
    Unsupported,
    Conflict,
    Capacity,
    Integrity,
    Codec,
    Timeout,
    Internal,
}

#[derive(Debug, Serialize)]
pub struct AudioError {
    kind: AudioErrorKind,
    detail: String,
    #[serde(skip)]
    cause: Option<Cause>,
}

impl AudioError {
    pub fn new(kind: AudioErrorKind, detail: impl Into<String>) -> Self {
        Self {
            kind,
            detail: detail.into(),
            cause: None,
        }
    }

    pub fn with_source(kind: AudioErrorKind, detail: impl Into<String>, cause: Cause) -> Self {
        Self {
            kind,
            detail: detail.into(),
            cause: Some(cause),
        }
    }

    pub fn kind(&self) -> AudioErrorKind {
        self.kind
    }

    pub fn diagnostic(&self) -> &Self {
        self
    }

    pub(crate) fn conflict(detail: impl Into<String>) -> Self {
        Self::new(AudioErrorKind::Conflict, detail)
    }

    pub(crate) fn capacity(detail: impl Into<String>) -> Self {
        Self::new(AudioErrorKind::Capacity, detail)
    }

    pub(crate) fn context(error: Cause, scope: impl fmt::Display) -> Self {
        let kind = error
            .downcast_ref::<Self>()
            .map_or(AudioErrorKind::InvalidInput, Self::kind);
        Self::with_source(kind, format!("{scope}: {error}"), error)
    }

    pub(crate) fn invalid(detail: impl Into<String>) -> Self {
        Self::new(AudioErrorKind::InvalidInput, detail)
    }
}

impl fmt::Display for AudioError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(&self.detail)
    }
}

impl Error for AudioError {
    fn source(&self) -> Option<&(dyn Error + 'static)> {
        self.cause.as_deref().map(|e| e as &dyn Error)
    }
}

impl From<Cause> for AudioError {
    fn from(error: Cause) -> Self {
        match error.downcast::<Self>() {
            Ok(classified) => *classified,
            Err(cause) => Self::with_source(AudioErrorKind::InvalidInput, cause.to_string(), cause),
        }
    }
}

impl From<&str> for AudioError {
    fn from(detail: &str) -> Self {
        Self::invalid(detail)
    }
}

impl From<String> for AudioError {
    fn from(detail: String) -> Self {
        Self::invalid(detail)
    }
}

impl From<std::collections::TryReserveError> for AudioError {
    fn from(error: std::collections::TryReserveError) -> Self {
        Self::with_source(AudioErrorKind::Capacity, error.to_string(), error.into())
    }
}

impl From<std::num::TryFromIntError> for AudioError {
    fn from(error: std::num::TryFromIntError) -> Self {
        Self::with_source(AudioErrorKind::Capacity, error.to_string(), error.into())
    }
}

impl From<std::array::TryFromSliceError> for AudioError {
    fn from(error: std::array::TryFromSliceError) -> Self {
        Self::with_source(
            AudioErrorKind::InvalidInput,
            error.to_string(),
            error.into(),
        )
    }
}
