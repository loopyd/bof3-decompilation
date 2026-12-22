//! Deliver only requested stereo frames while the machine runs complete guest calls.
use super::{Native, Playback};
use crate::{Result, interchange::wave};
use serde::Serialize;
use std::vec::IntoIter;

pub(super) trait Guest {
    fn end(&self) -> Option<u64>;
    fn next(&mut self) -> Result<Option<Vec<[f32; 2]>>>;
}

pub(super) struct Stream<G> {
    pub guest: G,
    pub delivery: Conversion,
    pub peak_magnitude: u16,
    pending: IntoIter<[f32; 2]>,
    delivered: u64,
    finished: bool,
}

#[derive(Debug, Serialize)]
pub(crate) struct Conversion {
    pub encoding: &'static str,
    pub normalized_units: u32,
    pub clipped_samples: u64,
    pub peak: f32,
}

impl<G: Guest> Stream<G> {
    pub fn new(guest: G) -> Self {
        Self {
            guest,
            delivery: Conversion {
                encoding: "signed_pcm16",
                normalized_units: 32767,
                clipped_samples: 0,
                peak: 0.0,
            },
            peak_magnitude: 0,
            pending: Vec::new().into_iter(),
            delivered: 0,
            finished: false,
        }
    }

    fn refill(&mut self, native: &mut Native<'_>) -> Result<()> {
        if let Some(frames) = self.guest.next()? {
            native(&frames)?;
            self.pending = frames.into_iter();
        } else {
            self.finished = true;
            if self.end() != Some(self.delivered) {
                return Err("guest stopped before delivering its full body and tail".into());
            }
        }
        Ok(())
    }
}

impl<G: Guest> Playback for Stream<G> {
    fn end(&self) -> Option<u64> {
        self.guest.end()
    }

    fn append(
        &mut self,
        frames: u64,
        output: &mut Vec<i16>,
        native: &mut Native<'_>,
    ) -> Result<()> {
        let target = self.delivered + frames;
        while !self.finished {
            let end = self.end();
            if end == Some(self.delivered) {
                self.refill(native)?;
                continue;
            }
            if self.delivered == target && (self.pending.len() != 0 || end.is_some()) {
                break;
            }
            if self.pending.len() == 0 {
                self.refill(native)?;
                continue;
            }
            let limit = end.map_or(target, |last| last.min(target));
            let count = limit
                .checked_sub(self.delivered)
                .ok_or("guest output exceeded the stop frame")?;
            for frame in self.pending.by_ref().take(usize::try_from(count)?) {
                self.delivery.clipped_samples += wave::pcm16_clipped(frame);
                self.delivery.peak = self.delivery.peak.max(frame[0].abs()).max(frame[1].abs());
                let pair = wave::pcm16(frame);
                self.peak_magnitude = self
                    .peak_magnitude
                    .max(pair[0].unsigned_abs())
                    .max(pair[1].unsigned_abs());
                output.extend(pair);
                self.delivered += 1;
            }
        }
        Ok(())
    }
}
