#![doc = concat!("```c\n", include_str!("../include/bof3textures.h"), "\n```")]

use std::panic::{UnwindSafe, catch_unwind};

use bof3_textures::{
    Error,
    targets::{Request, export, repack, resolve, verify},
};

mod buffers;

pub use buffers::{Archive, Buffer, Bytes, SourceDescriptor, Sources};
use buffers::{Memory, Name, publish};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u32)]
pub enum Status {
    Ok = 0,
    InvalidInput = 1,
    MissingSource = 2,
    EditConflict = 3,
    InsufficientCapacity = 4,
    VerificationFailed = 5,
    UnsupportedRelease = 6,
    StaleIndex = 7,
    CodecError = 8,
    Incomplete = 9,
    InternalError = 10,
}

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

#[derive(Debug)]
struct Failure(Status, String);

impl Failure {
    fn invalid(detail: &str) -> Self {
        Self(Status::InvalidInput, detail.to_owned())
    }

    fn capacity() -> Self {
        Self(
            Status::InsufficientCapacity,
            "insufficient output capacity".to_owned(),
        )
    }
}

impl From<Error> for Failure {
    fn from(error: Error) -> Self {
        let status = match error {
            Error::Invalid(_) | Error::Archive(_) | Error::Json(_) => Status::InvalidInput,
            Error::MissingSource(_) => Status::MissingSource,
            Error::Conflict(detail) => return Self(Status::EditConflict, detail),
            Error::Verification(_) => Status::VerificationFailed,
            Error::UnsupportedRelease(_) => Status::UnsupportedRelease,
            Error::StaleIndex(_) => Status::StaleIndex,
            Error::Codec(_) => Status::CodecError,
            Error::Incomplete(_) => Status::Incomplete,
            Error::Io(_) => Status::InternalError,
        };
        Self(status, error.to_string())
    }
}

impl From<serde_json::Error> for Failure {
    fn from(error: serde_json::Error) -> Self {
        Self(Status::InvalidInput, error.to_string())
    }
}

type Result<T> = std::result::Result<T, Failure>;

fn boundary(action: impl FnOnce(&mut Memory<'_>) -> Result<()> + UnwindSafe) -> Outcome {
    match catch_unwind(|| action(&mut Memory::default())) {
        Ok(Ok(())) => Outcome::new(Status::Ok, ""),
        Ok(Err(Failure(status, message))) => Outcome::new(status, &message),
        Err(_) => Outcome::new(Status::InternalError, "internal texture error"),
    }
}

/// # Safety
/// Pass live initialized inputs and a writable output as specified in bof3textures.h.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn bof3textures_v1_resolve(
    sources: Sources,
    request: Bytes,
    target: *mut Buffer,
) -> Outcome {
    boundary(|memory| {
        // SAFETY: These descriptors borrow caller storage only within this call.
        let (sources, request, target) = unsafe {
            (
                memory.sources(sources)?,
                memory.bytes(request)?,
                memory.output(target)?,
            )
        };
        let request = Request::from_json(request)?;
        let result = serde_json::to_vec(&resolve(&sources, &request)?)?;
        publish(&mut [(target, &result)], 1)
    })
}

/// # Safety
/// Pass live initialized inputs and writable outputs as specified in bof3textures.h.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn bof3textures_v1_export(
    sources: Sources,
    request: Bytes,
    image: *mut Buffer,
    companion: *mut Buffer,
) -> Outcome {
    boundary(|memory| {
        // SAFETY: Both outputs and the borrowed inputs share one checked call scope.
        let (sources, request, image, companion) = unsafe {
            (
                memory.sources(sources)?,
                memory.bytes(request)?,
                memory.output(image)?,
                memory.output(companion)?,
            )
        };
        let request = Request::from_json(request)?;
        let pair = export(&sources, &request)?;
        publish(&mut [(image, &pair.image), (companion, &pair.companion)], 2)
    })
}

fn archive_name(name: &str) -> Result<Name> {
    let mut output: Name = [0; size_of::<Name>()];
    if name.len() >= output.len() || name.as_bytes().contains(&0) {
        return Err(Failure::invalid("unrepresentable archive name"));
    }
    output[..name.len()].copy_from_slice(name.as_bytes());
    Ok(output)
}

/// # Safety
/// Supply live image and companion bytes, writable count and initialized
/// descriptors with writable payloads as specified in bof3textures.h.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn bof3textures_v1_repack(
    image: Bytes,
    companion: Bytes,
    archives: *mut Archive,
    capacity: usize,
    count: *mut usize,
) -> Outcome {
    boundary(|memory| {
        // SAFETY: All nested pointers remain live and registered through the final copy.
        let (image, companion, outputs) = unsafe {
            (
                memory.bytes(image)?,
                memory.bytes(companion)?,
                memory.archives(archives, capacity, count)?,
            )
        };
        let files = repack(image, companion)?;
        outputs.count.write(files.len());
        if outputs.query_count {
            return Ok(());
        }
        let mut names = Vec::with_capacity(files.len());
        let mut payloads = Vec::with_capacity(files.len());
        for ((name, output), file) in outputs.slots.into_iter().zip(&files) {
            names.push((name, archive_name(&file.name)?));
            payloads.push((output, file.bytes.as_slice()));
        }
        publish(&mut payloads, files.len())?;
        for (slot, name) in names {
            slot.write(name);
        }
        Ok(())
    })
}

/// # Safety
/// Supply live image and companion bytes and writable diagnostic storage as
/// specified in bof3textures.h.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn bof3textures_v1_conflicts(
    image: Bytes,
    companion: Bytes,
    detail: *mut Buffer,
) -> Outcome {
    boundary(|memory| {
        // SAFETY: All input and output spans are live for this call and checked together.
        let (image, companion, detail) = unsafe {
            (
                memory.bytes(image)?,
                memory.bytes(companion)?,
                memory.output(detail)?,
            )
        };
        let message = match repack(image, companion) {
            Ok(_) => String::new(),
            Err(Error::Conflict(message)) => message,
            Err(error) => return Err(error.into()),
        };
        publish(&mut [(detail, message.as_bytes())], 1)
    })
}

/// # Safety
/// Supply live initialized inputs and writable report storage as specified in bof3textures.h.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn bof3textures_v1_verify(
    image: Bytes,
    companion: Bytes,
    archives: Sources,
    report: *mut Buffer,
) -> Outcome {
    boundary(|memory| {
        // SAFETY: The borrowed inputs and output are live for this call only.
        let (image, companion, archives, report) = unsafe {
            (
                memory.bytes(image)?,
                memory.bytes(companion)?,
                memory.sources(archives)?,
                memory.output(report)?,
            )
        };
        let result = serde_json::to_vec(&verify(image, companion, &archives)?)?;
        publish(&mut [(report, &result)], 1)
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn diagnostics_end_at_utf8_boundaries_and_calls_recover_after_unwinding() {
        let failed = boundary(|_| panic!("unexpected internal failure"));
        assert_eq!(failed.status, Status::InternalError);
        let detail = "é".repeat(512);
        let conflict = boundary(|_| Err(Error::Conflict(detail.clone()).into()));
        assert_eq!(conflict.status, Status::EditConflict);
        assert_eq!(conflict.message_size, detail.len());
        assert_eq!(&conflict.message[..1022], &detail.as_bytes()[..1022]);
        assert_eq!(conflict.message[1022..], [0, 0]);
        assert_eq!(boundary(|_| Ok(())).status, Status::Ok);
    }
}
