//! CD-to-SPU sample processing at caller-selected boundaries; no drive scheduler.
use crate::machine::cd::filter::ZIGZAG;
use crate::{
    Result,
    xa::{Arithmetic, Decoder, Format, Histories, Stream},
};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Model {
    /// Published 37.8 kHz indexing. No published 18.9 kHz algorithm is established.
    Published37800,
    /// Native ring alignment and 18.9 kHz midpoint insertion. Like the native
    /// decoder, this model accepts emphasis bit 6 without de-emphasis filtering.
    EmulatorReference,
}

impl Model {
    fn decoder(
        self,
        stream: Stream,
        arithmetic: Arithmetic,
        histories: Histories,
    ) -> crate::AudioResult<Decoder> {
        match self {
            Self::Published37800 => Decoder::new(stream, arithmetic, histories),
            Self::EmulatorReference => {
                Decoder::new_emulator_reference(stream, arithmetic, histories)
            }
        }
    }
}

#[derive(Clone)]
pub struct Resampler {
    format: Format,
    model: Model,
    ring: [[i16; 32]; 2],
    position: usize,
    phase: u8,
    previous: [i16; 2],
}

impl Resampler {
    /// Zero history, position zero and phase six are an explicit reset context,
    /// not evidence that an original seek/channel transition resets the device.
    pub fn new(format: Format, model: Model) -> Result<Self> {
        if format.emphasis() && model == Model::Published37800 {
            return Err("XA emphasis filtering is not implemented".into());
        }
        if format.sample_rate() == 18900 && model == Model::Published37800 {
            return Err(
                "published XA resampling model has no established 18.9 kHz algorithm".into(),
            );
        }
        Ok(Self {
            format,
            model,
            ring: [[0; 32]; 2],
            position: 0,
            phase: 6,
            previous: [0; 2],
        })
    }
    #[cfg(test)]
    pub fn pending_phase(&self) -> u8 {
        self.phase
    }

    fn change_format(&mut self, format: Format) -> Result<()> {
        if format == self.format {
            return Ok(());
        }
        if self.model != Model::EmulatorReference {
            return Err("XA coding transitions require the emulator-reference resampler".into());
        }
        // The reference device shares its ring, cursor and phase between
        // coding modes; changing the sector format is not a decoder reset.
        self.format = format;
        Ok(())
    }

    /// Preserve phase/history across chunks. No automatic end padding or tail
    /// flushing: the caller owns stream timing and subsequent input samples.
    pub fn process(&mut self, pcm: &[i16]) -> Result<Vec<[i16; 2]>> {
        let channels = usize::from(self.format.channels());
        if !pcm.len().is_multiple_of(channels) {
            return Err("XA resampling input ends within a stereo frame".into());
        }
        let mut output = Vec::new();
        for frame in pcm.chunks_exact(channels) {
            let stereo = [frame[0], frame[channels - 1]];
            if self.format.sample_rate() == 18900 {
                let midpoint = std::array::from_fn(|channel| {
                    ((i32::from(self.previous[channel]) + i32::from(stereo[channel])) >> 1) as i16
                });
                self.push(midpoint, &mut output);
            }
            self.push(stereo, &mut output);
            self.previous = stereo;
        }
        Ok(output)
    }

    fn push(&mut self, frame: [i16; 2], output: &mut Vec<[i16; 2]>) {
        for (ring, sample) in self.ring.iter_mut().zip(frame) {
            ring[self.position] = sample;
        }
        self.position = (self.position + 1) & 31;
        self.phase -= 1;
        if self.phase != 0 {
            return;
        }
        self.phase = 6;
        for weights in ZIGZAG {
            output.push(std::array::from_fn(|channel| {
                let sum: i32 = weights
                    .iter()
                    .enumerate()
                    .map(|(tap, &weight)| {
                        let sample = self.ring[channel][(self.position + 63 - tap) & 31];
                        (i32::from(sample) * i32::from(weight)) >> 15
                    })
                    .sum();
                clip(sum)
            }));
        }
    }
}

#[derive(Clone)]
pub struct XaAudio {
    decoder: Decoder,
    resampler: Resampler,
}
impl XaAudio {
    /// Read and realtime-enable commands reset ADPCM predictors while the
    /// device-wide interpolation ring, phase and previous sample continue.
    pub(crate) fn reset_predictors(&mut self) {
        self.decoder.reset(Histories::default());
    }

    /// Configure the first selected sector after a runtime predictor reset.
    /// A changed frequency, depth or channel count resets both predictors.
    pub(crate) fn configure_stream(&mut self, stream: Stream) -> Result<()> {
        let mut decoder = self.resampler.model.decoder(
            stream,
            self.decoder.arithmetic(),
            self.decoder.histories(),
        )?;
        let previous = self.decoder.format();
        let next = decoder.format();
        if next.sample_rate() != previous.sample_rate()
            || next.bits_per_sample() != previous.bits_per_sample()
            || next.channels() != previous.channels()
        {
            decoder.reset(Histories::default());
        }
        self.resampler.change_format(decoder.format())?;
        self.decoder = decoder;
        Ok(())
    }

    pub fn new(
        stream: Stream,
        arithmetic: Arithmetic,
        histories: Histories,
        model: Model,
    ) -> Result<Self> {
        let decoder = model.decoder(stream, arithmetic, histories)?;
        let resampler = Resampler::new(decoder.format(), model)?;
        Ok(Self { decoder, resampler })
    }
    /// Only already-selected sectors enter here. Decoder errors preserve both
    /// predictor and filter state; file/channel/coding switches require a new context.
    #[cfg(test)]
    pub fn sector(&mut self, bytes: &[u8]) -> Result<Vec<[i16; 2]>> {
        let pcm = self.decoder.decode_sector(bytes)?;
        self.resampler.process(&pcm)
    }
    /// Runtime selection ignores later coding bytes. Mute advances predictors
    /// while preserving interpolation state and queued output.
    pub(crate) fn selected_sector(&mut self, bytes: &[u8], muted: bool) -> Result<Vec<[i16; 2]>> {
        let pcm = self.decoder.decode_selected(bytes)?;
        if muted {
            Ok(Vec::new())
        } else {
            self.resampler.process(&pcm)
        }
    }
}

/// Drive attenuation, distinct from SPU CD gain. Ports use ATV0/1/2/3 order:
/// left->left, left->right, right->right, right->left.
pub struct Volume {
    pending: [u8; 4],
    active: [u8; 4],
    xa_muted: bool,
}
impl Volume {
    pub fn new(initial: [u8; 4]) -> Result<Self> {
        validate_gain(initial)?;
        Ok(Self {
            pending: initial,
            active: initial,
            xa_muted: false,
        })
    }
    #[cfg(test)]
    pub fn active(&self) -> [u8; 4] {
        self.active
    }
    pub fn xa_muted(&self) -> bool {
        self.xa_muted
    }
    /// Bank/offset are already decoded by the CD host register owner.
    /// Only audio attenuation/control writes are implemented here.
    pub fn write(&mut self, bank: u8, offset: u8, value: u8) -> Result<()> {
        match (bank, offset) {
            (2, 2) => self.pending[0] = value,
            (2, 3) => self.pending[1] = value,
            (3, 1) => self.pending[2] = value,
            (3, 2) => self.pending[3] = value,
            (3, 3) => {
                if value & !0x21 != 0 {
                    return Err("CD audio control reserved bits are unsupported".into());
                }
                if value & 0x20 != 0 {
                    validate_gain(self.pending)?;
                    self.active = self.pending;
                }
                self.xa_muted = value & 1 != 0;
            }
            _ => return Err("unsupported CD audio register write".into()),
        }
        Ok(())
    }
    /// Native XA gain at sector admission, after interpolation. The queue
    /// owner handles mute before interpolation; queued samples retain this gain.
    pub fn apply_xa(&self, frame: [i16; 2]) -> [i16; 2] {
        self.apply_matrix(frame, 33617)
    }

    /// Native CDDA attenuation before its 44.1 kHz bypass. Command mute belongs
    /// to the queue owner; the XA-only mute bit does not suppress CDDA.
    pub fn apply_cdda(&self, frame: [i16; 2]) -> [i16; 2] {
        self.apply_matrix(frame, 31130)
    }

    fn apply_matrix(&self, frame: [i16; 2], coefficient: i64) -> [i16; 2] {
        let part = |sample, volume| i64::from(sample) * i64::from(volume);
        let scale = |sum: i64| {
            let clipped = ((sum * coefficient) >> 22).clamp(-32768, 32767);
            ((clipped * 31880) >> 15) as i16
        };
        [
            scale(part(frame[0], self.active[0]) + part(frame[1], self.active[3])),
            scale(part(frame[0], self.active[1]) + part(frame[1], self.active[2])),
        ]
    }
}
fn validate_gain(values: [u8; 4]) -> Result<()> {
    if u16::from(values[0]) + u16::from(values[3]) > 256
        || u16::from(values[1]) + u16::from(values[2]) > 256
    {
        return Err("CD matrix gain above double volume has unverified hardware saturation".into());
    }
    Ok(())
}
fn clip(value: i32) -> i16 {
    value.clamp(-32768, 32767) as i16
}
