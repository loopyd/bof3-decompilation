#![doc = concat!("```c\n", include_str!("../include/bof3audio.h"), "\n```")]

use std::{
    error::Error,
    panic::{UnwindSafe, catch_unwind},
};

use bof3_audio::{AudioError, AudioErrorKind};
use serde::Serialize;

mod buffers;
mod decoder;
mod workflow;

pub use buffers::{Buffer, Bytes, File, Input, Output, Source, Sources};
use buffers::{Destination, Request, Writes};
pub use decoder::{
    Block, Format, Position, bof3audio_v1_decoder_error, bof3audio_v1_decoder_format,
    bof3audio_v1_decoder_open, bof3audio_v1_decoder_position, bof3audio_v1_decoder_read,
    bof3audio_v1_decoder_release, bof3audio_v1_decoder_restart, bof3audio_v1_decoder_seek,
};

type Checked<T> = Result<T, &'static str>;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u32)]
enum Status {
    Ok = 0,
    InvalidInput = 1,
    MissingSource = 2,
    EditConflict = 3,
    InsufficientCapacity = 4,
    VerificationFailed = 5,
    Unsupported = 6,
    CodecError = 8,
    InternalError = 10,
    Ambiguous = 11,
    EditCapacity = 12,
    InvalidSeek = 13,
    Timeout = 14,
}

impl From<AudioErrorKind> for Status {
    fn from(kind: AudioErrorKind) -> Self {
        match kind {
            AudioErrorKind::InvalidInput => Self::InvalidInput,
            AudioErrorKind::NotFound => Self::MissingSource,
            AudioErrorKind::Conflict => Self::EditConflict,
            AudioErrorKind::Integrity => Self::VerificationFailed,
            AudioErrorKind::Unsupported => Self::Unsupported,
            AudioErrorKind::Codec => Self::CodecError,
            AudioErrorKind::Ambiguous => Self::Ambiguous,
            AudioErrorKind::Capacity => Self::EditCapacity,
            AudioErrorKind::InvalidSeek => Self::InvalidSeek,
            AudioErrorKind::Timeout => Self::Timeout,
            AudioErrorKind::Internal => Self::InternalError,
            _ => Self::InternalError,
        }
    }
}

/// A fixed-width status and a NUL-terminated UTF-8 summary.
#[must_use]
#[repr(C)]
pub struct Outcome {
    status: Status,
    message_size: usize,
    message: [u8; 1024],
}

impl Outcome {
    fn new(status: Status, detail: &str) -> Self {
        let mut message = [0; 1024];
        let length = detail.floor_char_boundary(message.len() - 1);
        for (destination, byte) in message[..length].iter_mut().zip(detail.bytes()) {
            *destination = if byte == 0 { b'?' } else { byte };
        }
        Self {
            status,
            message_size: detail.len(),
            message,
        }
    }

    fn ok() -> Self {
        Self::new(Status::Ok, "")
    }

    fn short() -> Self {
        Self::new(
            Status::InsufficientCapacity,
            "insufficient caller buffer capacity",
        )
    }

    fn error(error: &AudioError) -> Self {
        Self::new(error.kind().into(), &error.to_string())
    }
}

#[derive(Serialize)]
struct Diagnostic<'a> {
    schema: &'static str,
    #[serde(flatten)]
    error: &'a AudioError,
    causes: Vec<String>,
}

fn diagnostic(error: &AudioError) -> Result<Vec<u8>, serde_json::Error> {
    let mut causes = Vec::new();
    let mut cause = error.source();
    while let Some(next) = cause {
        causes.push(next.to_string());
        cause = next.source();
    }
    serde_json::to_vec(&Diagnostic {
        schema: "bof3.audio-error/v1",
        error,
        causes,
    })
}

fn complete<T>(
    result: bof3_audio::AudioResult<T>,
    detail: Option<Destination<'_>>,
    success: impl FnOnce(T) -> Outcome,
) -> Outcome {
    match result {
        Ok(value) => {
            if let Some(output) = detail {
                output.publish(&[]);
            }
            success(value)
        }
        Err(error) => {
            if let Some(output) = detail {
                let Ok(bytes) = diagnostic(&error) else {
                    return Outcome::new(Status::InternalError, "cannot encode audio diagnostic");
                };
                output.publish(&bytes);
            }
            Outcome::error(&error)
        }
    }
}

fn boundary(action: impl FnOnce() -> Checked<Outcome> + UnwindSafe) -> Outcome {
    match catch_unwind(action) {
        Ok(Ok(outcome)) => outcome,
        Ok(Err(message)) => Outcome::new(Status::InvalidInput, message),
        Err(_) => Outcome::new(Status::InternalError, "internal audio error"),
    }
}

/// # Safety
/// Keep all referenced buffers live and inputs stable for 'a. Register every
/// writable span except the optional diagnostic descriptor and its payload.
unsafe fn borrow_request<'a>(
    input: &'a Input,
    mut writes: Writes,
    error_json: *mut Buffer,
) -> Checked<(Request<'a>, Option<Destination<'a>>)> {
    if !error_json.is_null() {
        // SAFETY: The host initialized the descriptor and its storage is live.
        unsafe { writes.add_buffer(error_json)? };
    }
    // SAFETY: All writable spans are registered and the input storage is
    // readable through the end of the synchronous operation.
    let request = unsafe { input.borrow(&writes)? };
    let diagnostic = (!error_json.is_null()).then(|| {
        // SAFETY: The optional output passed every overlap and length check.
        unsafe { Destination::borrow(error_json) }
    });
    Ok((request, diagnostic))
}

/// Return the version implemented by this archive.
#[must_use]
#[unsafe(no_mangle)]
pub extern "C" fn bof3audio_v1_abi_version() -> u32 {
    1
}

macro_rules! operation {
    ($symbol:ident, $method:ident, $description:literal) => {
        #[doc = $description]
        ///
        /// # Errors
        /// Returns the status and optional domain diagnostic defined in bof3audio.h.
        ///
        /// # Safety
        /// Keep descriptors initialized, inputs readable and destinations
        /// exclusively writable until return, as specified by bof3audio.h.
        #[unsafe(no_mangle)]
        pub unsafe extern "C" fn $symbol(
            input: Input,
            output: *mut Output,
            error_json: *mut Buffer,
        ) -> Outcome {
            boundary(|| {
                let mut writes = Writes::default();
                // SAFETY: The caller provides initialized descriptors and live spans.
                unsafe { Output::register(output, &mut writes)? };
                // SAFETY: The output set is registered before checking all
                // remaining spans. Nothing escapes this call.
                let (request, detail) = unsafe { borrow_request(&input, writes, error_json)? };
                // SAFETY: Every input and writable span passed the alias checks.
                let destinations = unsafe { Output::borrow(output) };
                Ok(complete(request.$method(), detail, |delivery| {
                    destinations.publish(delivery)
                }))
            })
        }
    };
}

operation!(
    bof3audio_v1_catalog,
    catalog,
    "Inventory supplied EMI and STR sources."
);
operation!(
    bof3audio_v1_select,
    select,
    "Resolve one qualified asset or music cue."
);
operation!(
    bof3audio_v1_export,
    export,
    "Export the selected editable file set."
);
operation!(
    bof3audio_v1_repack,
    repack,
    "Rebuild all sources and return edit reports."
);
operation!(
    bof3audio_v1_render,
    render,
    "Render offline PCM and optional compressed files."
);
operation!(
    bof3audio_v1_verify,
    verify,
    "Check a file against optional original bytes."
);

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn caught_panic_returns_internal_error_and_does_not_affect_the_next_call() {
        assert_eq!(
            boundary(|| panic!("simulated failure")).status,
            Status::InternalError
        );
        assert_eq!(boundary(|| Ok(Outcome::ok())).status, Status::Ok);
    }

    #[test]
    fn summary_keeps_utf8_boundaries_and_full_diagnostic_size() {
        let text = format!("x\0{}", "é".repeat(600));
        let error = AudioError::new(AudioErrorKind::Conflict, &text);
        let outcome = Outcome::error(&error);
        assert_eq!(outcome.status, Status::EditConflict);
        assert_eq!(outcome.message_size, 1202);
        assert_eq!(outcome.message[..2], *b"x?");
        assert_eq!(outcome.message[1022..], [0; 2]);
        let full: serde_json::Value = serde_json::from_slice(&diagnostic(&error).unwrap()).unwrap();
        assert_eq!(full["detail"], text);
    }
}
