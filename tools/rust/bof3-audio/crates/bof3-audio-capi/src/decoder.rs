use std::{ffi::c_void, mem::MaybeUninit, slice};

use bof3_audio::{
    AudioError, AudioResult,
    render::{self, ChannelOrder, Decoder},
};

use crate::{
    Buffer, Checked, Input, Outcome, Status, borrow_request, boundary,
    buffers::{Destination, Writes},
    complete, diagnostic,
};

/// The sample rate and interleaved PCM16 layout.
#[repr(C)]
pub struct Format {
    sample_rate: u32,
    channels: u16,
    order: u16,
}

/// The next frame and the exclusive end, when known.
#[repr(C)]
pub struct Position {
    frame: u64,
    end_frame: u64,
    end_known: u32,
}

/// Required capacity, complete frames returned and end-of-stream flag.
#[repr(C)]
pub struct Block {
    required_frames: u64,
    frames: u64,
    end: u32,
}

struct Session {
    decoder: Decoder,
    samples: Vec<i16>,
    last_error: Option<AudioError>,
}

impl Session {
    /// # Safety
    /// The caller supplies an exclusive, live handle from decoder_open for 'a.
    /// Register every other writable region before borrowing the handle.
    unsafe fn borrow<'a>(handle: *mut c_void, mut writes: Writes) -> Checked<&'a mut Self> {
        let ptr = handle.cast::<Self>();
        writes.add(ptr, 1)?;
        // SAFETY: The handle points to the original live box. The caller
        // excludes simultaneous access, and no output overlaps the box.
        Ok(unsafe { &mut *ptr })
    }

    fn fail(&mut self, error: AudioError) -> Outcome {
        let result = Outcome::error(&error);
        self.last_error = Some(error);
        result
    }

    fn move_to(&mut self, action: impl FnOnce(&mut Decoder) -> AudioResult<()>) -> Outcome {
        if let Err(error) = action(&mut self.decoder) {
            return self.fail(error);
        }
        self.last_error = None;
        Outcome::ok()
    }

    fn decode(&mut self, requested: u64, samples: usize) -> AudioResult<(Block, &[i16])> {
        self.samples.resize(samples, 0);
        let result = self.decoder.read(requested, &mut self.samples)?;
        self.last_error = None;
        let block = Block {
            required_frames: requested,
            frames: result.frames,
            end: u32::from(result.end),
        };
        Ok((
            block,
            &self.samples[..render::block_samples(result.frames)?],
        ))
    }
}

/// Open a new decoder with its own copy of the required media.
///
/// # Errors
/// Rejects invalid storage, unsupported options and media preparation errors.
///
/// # Safety
/// Keep all descriptors and inputs live and initialized until return. Provide
/// exclusive writable storage for the handle and optional diagnostic.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn bof3audio_v1_decoder_open(
    input: Input,
    decoder: *mut *mut c_void,
    error_json: *mut Buffer,
) -> Outcome {
    boundary(|| {
        let mut writes = Writes::default();
        writes.add(decoder, 1)?;
        // SAFETY: The caller keeps the input readable and the checked
        // handle destination was registered before borrowing the input.
        let (request, detail) = unsafe { borrow_request(&input, writes, error_json)? };
        Ok(complete(request.open(), detail, |player| {
            let session = Box::new(Session {
                decoder: player,
                samples: Vec::new(),
                last_error: None,
            });
            // SAFETY: The host grants one disjoint writable pointer slot.
            // The box remains live until decoder_release takes it back.
            unsafe { decoder.write(Box::into_raw(session).cast()) };
            Outcome::ok()
        }))
    })
}

/// # Safety
/// Provide a live, exclusively held handle and writable output for one T.
unsafe fn inspect<T>(
    handle: *mut c_void,
    output: *mut T,
    read: impl FnOnce(&Decoder) -> T,
) -> Checked<Outcome> {
    let mut writes = Writes::default();
    writes.add(output, 1)?;
    // SAFETY: This handle is live and exclusive. Its only other span is registered.
    let session = unsafe { Session::borrow(handle, writes)? };
    let value = read(&session.decoder);
    // SAFETY: The output is one checked writable slot disjoint from the handle.
    unsafe { output.write(value) };
    Ok(Outcome::ok())
}

/// Report PCM16 rate, channels and sample order.
///
/// # Errors
/// Rejects invalid or overlapping storage.
///
/// # Safety
/// Supply an exclusive live handle and a writable format descriptor.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn bof3audio_v1_decoder_format(
    decoder: *mut c_void,
    format: *mut Format,
) -> Outcome {
    boundary(|| {
        let read = |player: &Decoder| {
            let value = player.format();
            Format {
                sample_rate: value.sample_rate,
                channels: value.channels,
                order: match value.order {
                    ChannelOrder::LeftRight => 1,
                },
            }
        };
        // SAFETY: The caller supplies a live session and writable descriptor.
        unsafe { inspect(decoder, format, read) }
    })
}

/// Report the next output frame and known end.
///
/// # Errors
/// Rejects invalid or overlapping storage.
///
/// # Safety
/// Supply an exclusive live handle and a writable position descriptor.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn bof3audio_v1_decoder_position(
    decoder: *mut c_void,
    position: *mut Position,
) -> Outcome {
    boundary(|| {
        let read = |player: &Decoder| Position {
            frame: player.position(),
            end_frame: player.end().unwrap_or_default(),
            end_known: u32::from(player.end().is_some()),
        };
        // SAFETY: The caller supplies a live session and writable descriptor.
        unsafe { inspect(decoder, position, read) }
    })
}

/// Query or read a bounded block of interleaved PCM16 frames.
///
/// # Errors
/// Invalid storage, excessive requests and short capacity never advance the
/// stream. After a decoder fault, restart the session or release it.
///
/// # Safety
/// Supply an exclusive live handle, a writable block descriptor and disjoint
/// storage for two signed samples per capacity frame. Null PCM requires zero
/// capacity and queries the size without advancing.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn bof3audio_v1_decoder_read(
    decoder: *mut c_void,
    requested_frames: u64,
    pcm: *mut i16,
    capacity_frames: u64,
    block: *mut Block,
) -> Outcome {
    boundary(|| {
        let capacity = usize::try_from(capacity_frames)
            .ok()
            .and_then(|n| n.checked_mul(2))
            .ok_or("overflowing PCM capacity")?;
        let mut writes = Writes::default();
        writes.add(block, 1)?;
        writes.add(pcm, capacity)?;
        // SAFETY: Both output extents are registered. The caller grants
        // exclusive use of the live session until this call returns.
        let session = unsafe { Session::borrow(decoder, writes)? };
        let samples = match render::block_samples(requested_frames) {
            Ok(count) => count,
            Err(error) => return Ok(session.fail(error)),
        };
        if pcm.is_null() {
            let query = Block {
                required_frames: requested_frames,
                frames: 0,
                end: u32::from(session.decoder.is_finished()),
            };
            // SAFETY: The checked output descriptor is live and exclusive.
            unsafe { block.write(query) };
            return Ok(Outcome::ok());
        }
        if samples > capacity {
            // SAFETY: The registered block is aligned and covers this field.
            let required = unsafe { &raw mut (*block).required_frames };
            // SAFETY: The caller grants exclusive access to the uninitialized field.
            unsafe { required.write(requested_frames) };
            return Ok(Outcome::short());
        }
        let (result, data) = match session.decode(requested_frames, samples) {
            Ok(result) => result,
            Err(error) => return Ok(session.fail(error)),
        };
        if !data.is_empty() {
            // SAFETY: At most the requested complete frames are copied into
            // the checked, exclusive destination. The suffix stays untouched.
            let storage =
                unsafe { slice::from_raw_parts_mut(pcm.cast::<MaybeUninit<i16>>(), data.len()) };
            storage.write_copy_of_slice(data);
        }
        // SAFETY: The block descriptor is checked and disjoint from PCM.
        unsafe { block.write(result) };
        Ok(Outcome::ok())
    })
}

/// Seek to an absolute zero-based output frame.
///
/// # Errors
/// An invalid target, timeout or replay failure preserves the current stream.
///
/// # Safety
/// Supply an exclusive live decoder handle from this archive.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn bof3audio_v1_decoder_seek(decoder: *mut c_void, frame: u64) -> Outcome {
    boundary(|| {
        // SAFETY: The caller holds exclusive access. There are no output spans.
        let session = unsafe { Session::borrow(decoder, Writes::default())? };
        Ok(session.move_to(|player| player.seek(frame)))
    })
}

/// Restore the original selection at frame zero.
///
/// # Errors
/// Returns a decoder initialization error if the session cannot restart.
///
/// # Safety
/// Supply an exclusive live decoder handle from this archive.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn bof3audio_v1_decoder_restart(decoder: *mut c_void) -> Outcome {
    boundary(|| {
        // SAFETY: The caller holds exclusive access. There are no output spans.
        let session = unsafe { Session::borrow(decoder, Writes::default())? };
        Ok(session.move_to(Decoder::restart))
    })
}

/// Query or copy the latest decoder error without replaying a failed operation.
///
/// # Errors
/// Rejects invalid storage and short capacity without clearing the diagnostic.
///
/// # Safety
/// Supply an exclusive live decoder and an initialized, writable descriptor
/// with exclusive storage for its full capacity.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn bof3audio_v1_decoder_error(
    decoder: *mut c_void,
    error_json: *mut Buffer,
) -> Outcome {
    boundary(|| {
        let mut writes = Writes::default();
        let ptr = decoder.cast::<Session>();
        writes.add(ptr, 1)?;
        // SAFETY: The host initialized the descriptor and owns its storage.
        unsafe { writes.add_buffer(error_json)? };
        // SAFETY: The live handle is exclusive, aligned and separate from
        // the checked diagnostic descriptor and its payload.
        let session = unsafe { &*ptr };
        // SAFETY: The sole output passed all checks, including handle overlap.
        let detail = unsafe { Destination::borrow(error_json) };
        let bytes = match session.last_error.as_ref().map(diagnostic).transpose() {
            Ok(bytes) => bytes.unwrap_or_default(),
            Err(_) => {
                return Ok(Outcome::new(
                    Status::InternalError,
                    "cannot encode decoder diagnostic",
                ));
            }
        };
        Ok(if detail.publish(&bytes) {
            Outcome::ok()
        } else {
            Outcome::short()
        })
    })
}

/// Free the decoder and its owned media.
///
/// # Errors
/// Rejects a null or misaligned handle.
///
/// # Safety
/// Transfer the original live handle exactly once. No concurrent or subsequent
/// access to it is allowed.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn bof3audio_v1_decoder_release(decoder: *mut c_void) -> Outcome {
    boundary(|| {
        let ptr = decoder.cast::<Session>();
        Writes::default().add(ptr, 1)?;
        // SAFETY: The caller returns the original Box::into_raw pointer once,
        // exclusively. No caller-owned storage is part of the box.
        drop(unsafe { Box::from_raw(ptr) });
        Ok(Outcome::ok())
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn an_owned_session_can_transfer_to_a_worker() {
        fn require_send<T: Send>() {}
        require_send::<Session>();
    }
}
