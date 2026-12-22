use super::{Engine, Format, MAX_BLOCK_FRAMES, Prepared, Selection, context};
use crate::{AudioError, AudioErrorKind, AudioResult};

/// Complete frames returned by one read.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Block {
    /// Number of frames written. Each frame occupies two i16 samples.
    pub frames: u64,
    /// True when there are no more frames after this block.
    pub end: bool,
}

/// Calculate the required PCM16 destination length without advancing playback.
///
/// # Examples
/// ```
/// # fn main() -> bof3_audio::AudioResult<()> {
/// use bof3_audio::render::block_samples;
/// assert_eq!(block_samples(441)?, 882);
/// assert!(block_samples(u64::MAX).is_err());
/// # Ok(())
/// # }
/// ```
///
/// # Errors
/// Rejects arithmetic overflow and requests larger than [`MAX_BLOCK_FRAMES`].
pub fn block_samples(frames: u64) -> AudioResult<usize> {
    let samples = frames
        .checked_mul(2)
        .and_then(|n| usize::try_from(n).ok())
        .filter(|n| {
            n.checked_mul(size_of::<i16>())
                .is_some_and(|bytes| bytes <= isize::MAX as usize)
        })
        .ok_or_else(|| AudioError::invalid("render: frame count overflows PCM buffer size"))?;
    if frames > MAX_BLOCK_FRAMES {
        return Err(AudioError::invalid(format!(
            "render: requested {frames} frames, maximum {MAX_BLOCK_FRAMES}"
        )));
    }
    Ok(samples)
}

/// Owned, frame-addressed playback for one active caller.
///
/// Read and seek on a worker thread. A seek creates a fresh renderer and
/// replays the immutable selection up to its destination.
pub struct Decoder {
    prepared: Prepared,
    player: Option<Engine>,
    position: u64,
    end: Option<u64>,
    scratch: Vec<i16>,
}

impl Prepared {
    /// Initialize the guest or synthesizer and start at output frame zero.
    ///
    /// # Errors
    /// Returns an error if playback cannot initialize the selected media.
    pub fn open(self) -> AudioResult<Decoder> {
        let mut player = self.start()?;
        let end = player.playback().end();
        Ok(Decoder {
            prepared: self,
            player: Some(player),
            position: 0,
            end,
            scratch: Vec::new(),
        })
    }

    fn start(&self) -> AudioResult<Engine> {
        self.plan.start().map_err(|e| context(&self.source, e))
    }
}

impl Decoder {
    /// Parse the supplied buffers and open a self-contained session.
    ///
    /// # Errors
    /// Returns an error for invalid media, options, missing context or startup failure.
    pub fn open(selection: Selection<'_>) -> AudioResult<Self> {
        Prepared::try_from(selection)?.open()
    }

    /// Rate, channel count and sample order for every read.
    #[must_use]
    pub fn format(&self) -> Format {
        self.prepared.format
    }

    /// Absolute index of the next output frame.
    #[must_use]
    pub fn position(&self) -> u64 {
        self.position
    }

    /// Exclusive end when known, including release frames.
    #[must_use]
    pub fn end(&self) -> Option<u64> {
        self.end
    }

    /// Whether the final frame has already been returned.
    #[must_use]
    pub fn is_finished(&self) -> bool {
        self.end == Some(self.position)
    }

    /// Read up to the requested frame count into an interleaved PCM16 slice.
    ///
    /// Provide [`block_samples`] samples. A zero request leaves playback unchanged.
    /// Only the returned complete frames are written. At end, later reads
    /// return zero frames until a successful seek or restart.
    ///
    /// # Errors
    /// Invalid sizes and short buffers leave the session usable. A timeout or
    /// engine failure leaves the destination unchanged and requires a restart.
    pub fn read(&mut self, requested: u64, output: &mut [i16]) -> AudioResult<Block> {
        let samples = block_samples(requested)?;
        if output.len() < samples {
            return Err(AudioError::new(
                AudioErrorKind::Capacity,
                format!(
                    "render: {requested} frames require {samples} samples, received {}",
                    output.len()
                ),
            ));
        }
        let player = self.player.as_mut().ok_or_else(fault)?;
        if requested == 0 || self.end == Some(self.position) {
            return Ok(Block {
                frames: 0,
                end: self.is_finished(),
            });
        }
        self.scratch.clear();
        self.scratch.try_reserve_exact(samples)?;
        let playback = player.playback();
        if let Err(cause) = playback.append(requested, &mut self.scratch, &mut |_| Ok(())) {
            self.player = None;
            return Err(context(&self.prepared.source, cause));
        }
        let frames = (self.scratch.len() / 2) as u64;
        let reached = self.position + frames;
        let end = playback.end().or(self.end);
        if !self.scratch.len().is_multiple_of(2)
            || frames > requested
            || end.is_some_and(|limit| reached > limit)
            || (frames < requested && end != Some(reached))
        {
            self.player = None;
            return Err(AudioError::new(
                AudioErrorKind::Internal,
                "render: inconsistent PCM frame count",
            ));
        }
        output[..self.scratch.len()].copy_from_slice(&self.scratch);
        self.position = reached;
        self.end = end;
        Ok(Block {
            frames,
            end: self.is_finished(),
        })
    }

    /// Seek to an absolute output frame. The exclusive end is valid.
    ///
    /// # Errors
    /// An invalid position, timeout or failed replay leaves the original session
    /// unchanged. Restart after a failed engine read before seeking again.
    pub fn seek(&mut self, frame: u64) -> AudioResult<()> {
        if self.player.is_none() {
            return Err(fault());
        }
        let limit = self.end.unwrap_or(self.prepared.safety_frames);
        if frame > limit {
            return Err(self.invalid_seek(frame, limit));
        }
        if frame == self.position {
            return Ok(());
        }
        let mut candidate = self.prepared.start()?;
        let playback = candidate.playback();
        let mut reached = 0;
        while reached < frame {
            let count = (frame - reached).min(4096);
            self.scratch.clear();
            let samples = block_samples(count)?;
            self.scratch.try_reserve_exact(samples)?;
            playback
                .append(count, &mut self.scratch, &mut |_| Ok(()))
                .map_err(|e| context(&self.prepared.source, e))?;
            if self.scratch.len() != samples {
                return Err(self.invalid_seek(frame, playback.end().unwrap_or(limit)));
            }
            reached += count;
        }
        self.end = playback.end().or(self.end);
        self.player = Some(candidate);
        self.position = frame;
        Ok(())
    }

    /// Restore the initial renderer and output position, including after a fault.
    ///
    /// # Errors
    /// Returns an error if initialization fails. The previous state is preserved.
    pub fn restart(&mut self) -> AudioResult<()> {
        let player = self.prepared.start()?;
        self.player = Some(player);
        self.position = 0;
        self.scratch.clear();
        Ok(())
    }

    fn invalid_seek(&self, frame: u64, limit: u64) -> AudioError {
        AudioError::new(
            AudioErrorKind::InvalidSeek,
            format!(
                "{}: frame {frame} exceeds the selection or safety limit {limit}",
                self.prepared.source
            ),
        )
    }
}

fn fault() -> AudioError {
    AudioError::new(
        AudioErrorKind::Internal,
        "render: restart the decoder after a playback failure",
    )
}
