use serde::Serialize;
use std::fmt;

/// Failure categories shared by the editor, CLI and native interface.
#[derive(Clone, Copy, Debug, Eq, PartialEq, Serialize)]
#[serde(rename_all = "kebab-case")]
pub enum ErrorKind {
    /// The request, document or container is malformed.
    InvalidInput,
    /// A named original or entry is missing.
    MissingSource,
    /// More than one source or layout matches the selector.
    Ambiguous,
    /// The source has no supported verified layout.
    Unverified,
    /// The selection is outside the supported formats.
    Unsupported,
    /// Input bytes, policy or immutable metadata changed.
    Stale,
    /// Copies of an allocation disagree.
    Conflict,
    /// The encoded bytes exceed a field or violate a fixed length.
    Capacity,
    /// A command, operand or character cannot be represented.
    Codec,
    /// The supplied result failed a byte or layout check.
    Verification,
}

/// Structured details for a failed operation. Byte offsets refer to the full source.
#[derive(Debug, Serialize)]
pub struct Diagnostic {
    /// Diagnostic schema.
    pub schema: &'static str,
    /// Failure category.
    pub kind: ErrorKind,
    /// Human-readable explanation.
    pub message: String,
    /// Logical name supplied by the caller.
    pub source: Option<String>,
    /// EMI entry, when applicable.
    pub entry: Option<usize>,
    /// Zero-based bank.
    pub bank: Option<usize>,
    /// All affected row numbers, in document order.
    pub rows: Vec<usize>,
    /// File offset of the allocation.
    pub offset: Option<usize>,
    /// Encoded length required by the change.
    pub needed: Option<usize>,
    /// Encoded space available in the allocation.
    pub available: Option<usize>,
}

/// A text operation failure, including its original parsing or I/O error when available.
#[derive(Debug)]
pub struct Error {
    details: Box<Diagnostic>,
    cause: Option<Box<dyn std::error::Error + Send + Sync>>,
}

/// The result of a BOF3 text operation.
pub type Result<T> = std::result::Result<T, Error>;

impl Error {
    pub(crate) fn new(kind: ErrorKind, message: impl Into<String>) -> Self {
        Self {
            details: Box::new(Diagnostic {
                schema: "bof3.text-error/v1",
                kind,
                message: message.into(),
                source: None,
                entry: None,
                bank: None,
                rows: Vec::new(),
                offset: None,
                needed: None,
                available: None,
            }),
            cause: None,
        }
    }

    /// Describe an invalid request or an input reported by an adapter.
    #[must_use]
    pub fn invalid(message: String) -> Self {
        Self::new(ErrorKind::InvalidInput, message)
    }

    /// Return the category independent of the human-readable message.
    #[must_use]
    pub fn kind(&self) -> ErrorKind {
        self.details.kind
    }

    /// Return the structured failure details.
    #[must_use]
    pub fn diagnostic(&self) -> &Diagnostic {
        &self.details
    }

    pub(crate) fn at_source(mut self, name: &str, entry: Option<usize>) -> Self {
        self.details.source.get_or_insert_with(|| name.to_owned());
        self.details.entry = self.details.entry.or(entry);
        self
    }

    pub(crate) fn at_rows(
        mut self,
        bank: Option<usize>,
        rows: Vec<usize>,
        offset: Option<usize>,
    ) -> Self {
        self.details.bank = bank;
        self.details.rows = rows;
        self.details.offset = offset;
        self
    }

    pub(crate) fn capacity(needed: usize, available: usize, message: impl Into<String>) -> Self {
        let mut error = Self::new(ErrorKind::Capacity, message);
        error.details.needed = Some(needed);
        error.details.available = Some(available);
        error
    }

    pub(crate) fn codec(mut self) -> Self {
        if self.details.kind == ErrorKind::InvalidInput {
            self.details.kind = ErrorKind::Codec;
        }
        self
    }

    pub(crate) fn context(mut self, context: impl fmt::Display) -> Self {
        self.details.message = format!("{context}: {}", self.details.message);
        self
    }
}

impl fmt::Display for Error {
    fn fmt(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        formatter.write_str(&self.details.message)
    }
}

impl std::error::Error for Error {
    fn source(&self) -> Option<&(dyn std::error::Error + 'static)> {
        self.cause
            .as_deref()
            .map(|cause| cause as &(dyn std::error::Error + 'static))
    }
}

impl From<std::io::Error> for Error {
    fn from(cause: std::io::Error) -> Self {
        let mut error = Self::invalid(cause.to_string());
        error.cause = Some(Box::new(cause));
        error
    }
}

impl From<serde_json::Error> for Error {
    fn from(cause: serde_json::Error) -> Self {
        let mut error = Self::invalid(cause.to_string());
        error.cause = Some(Box::new(cause));
        error
    }
}
