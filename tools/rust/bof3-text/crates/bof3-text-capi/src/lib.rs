#![doc = concat!("```c\n", include_str!("../include/bof3text.h"), "\n```")]

use std::panic::{UnwindSafe, catch_unwind};

use bof3_text::{
    ErrorKind,
    interchange::{Operation, execute},
};

mod buffers;

use buffers::Call;
pub use buffers::{Buffer, Bytes, Input, SourceDescriptor, Sources};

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
    Stale = 7,
    CodecError = 8,
    Incomplete = 9,
    InternalError = 10,
    Ambiguous = 11,
    EditCapacity = 12,
}

impl From<ErrorKind> for Status {
    fn from(kind: ErrorKind) -> Self {
        match kind {
            ErrorKind::InvalidInput => Self::InvalidInput,
            ErrorKind::MissingSource => Self::MissingSource,
            ErrorKind::Ambiguous => Self::Ambiguous,
            ErrorKind::Unverified => Self::Incomplete,
            ErrorKind::Unsupported => Self::Unsupported,
            ErrorKind::Stale => Self::Stale,
            ErrorKind::Conflict => Self::EditConflict,
            ErrorKind::Capacity => Self::EditCapacity,
            ErrorKind::Codec => Self::CodecError,
            ErrorKind::Verification => Self::VerificationFailed,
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
        let len = detail.floor_char_boundary(message.len() - 1);
        for (dest, byte) in message[..len].iter_mut().zip(detail.bytes()) {
            *dest = if byte == 0 { b'?' } else { byte };
        }
        Self {
            status,
            message_size: detail.len(),
            message,
        }
    }
}

fn boundary(action: impl FnOnce() -> Result<Outcome, &'static str> + UnwindSafe) -> Outcome {
    match catch_unwind(action) {
        Ok(Ok(outcome)) => outcome,
        Ok(Err(message)) => Outcome::new(Status::InvalidInput, message),
        Err(_) => Outcome::new(Status::InternalError, "internal text error"),
    }
}

fn run(operation: Operation, call: Call<'_>) -> Outcome {
    let result = execute(
        operation,
        &call.sources,
        call.request,
        call.document,
        call.rebuilt,
    );
    match result {
        Ok(bytes) => {
            if let Some(diagnostic) = call.diagnostic {
                diagnostic.publish(&[]);
            }
            if call.output.publish(&bytes) {
                Outcome::new(Status::Ok, "")
            } else {
                Outcome::new(Status::InsufficientCapacity, "insufficient output capacity")
            }
        }
        Err(error) => {
            if let Some(diagnostic) = call.diagnostic {
                let Ok(bytes) = serde_json::to_vec(error.diagnostic()) else {
                    return Outcome::new(Status::InternalError, "cannot encode text diagnostic");
                };
                diagnostic.publish(&bytes);
            }
            Outcome::new(error.kind().into(), &error.diagnostic().message)
        }
    }
}

/// Return the version implemented by this archive.
#[must_use]
#[unsafe(no_mangle)]
pub extern "C" fn bof3text_v1_abi_version() -> u32 {
    1
}

macro_rules! operation {
    ($name:ident, $operation:ident, $summary:literal) => {
        #[doc = $summary]
        ///
        /// # Errors
        /// See the status codes and diagnostic rules in the crate's C header.
        ///
        /// # Safety
        /// Keep initialized descriptors and input storage live, and writable
        /// buffers exclusive for this call, as specified in bof3text.h.
        #[unsafe(no_mangle)]
        pub unsafe extern "C" fn $name(
            input: Input,
            output: *mut Buffer,
            error_json: *mut Buffer,
        ) -> Outcome {
            boundary(|| {
                // SAFETY: The host provides live storage. All checked borrows
                // stay inside the synchronous operation and its final copy.
                let call = unsafe { input.borrow(output, error_json)? };
                Ok(run(Operation::$operation, call))
            })
        }
    };
}

operation!(bof3text_v1_select, Select, "Select one verified layout.");
operation!(
    bof3text_v1_search,
    Search,
    "Return matches and original byte spans."
);
operation!(
    bof3text_v1_analyze,
    Analyze,
    "Describe row allocations and commands."
);
operation!(
    bof3text_v1_export,
    Export,
    "Export the complete editable JSON document."
);
operation!(
    bof3text_v1_validate,
    Validate,
    "Check a document against its original."
);
operation!(
    bof3text_v1_repack,
    Repack,
    "Rebuild the complete original with authorized edits."
);
operation!(
    bof3text_v1_verify,
    Verify,
    "Compare supplied bytes with the authorized edit."
);

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn summary_preserves_utf8_and_the_original_message_length() {
        let message = format!("a\0{}", "é".repeat(512));
        let result = Outcome::new(Status::InvalidInput, &message);
        assert_eq!(result.message_size, 1026);
        assert_eq!(result.message[..2], *b"a?");
        assert_eq!(result.message[2..1022], message.as_bytes()[2..1022]);
        assert_eq!(result.message[1022..], [0; 2]);
    }

    #[test]
    fn the_next_call_recovers_after_an_unwind() {
        assert_eq!(
            boundary(|| panic!("test failure")).status,
            Status::InternalError
        );
        assert_eq!(
            boundary(|| Ok(Outcome::new(Status::Ok, ""))).status,
            Status::Ok
        );
    }
}
