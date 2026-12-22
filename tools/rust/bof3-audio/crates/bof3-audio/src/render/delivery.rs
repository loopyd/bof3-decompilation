use super::{Rendered, Wave};
use crate::{
    AudioError, AudioErrorKind, AudioResult, Result,
    codec::{mp3, vorbis},
    digest::sha256_hex,
};
use serde_json::{Value, json};

/// Delivery always includes the reference WAV and the renderer report.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Encoding {
    /// PCM16 RIFF/WAVE only.
    Wave,
    /// Additional Ogg Vorbis file at quality 0.7 without coupling.
    Vorbis,
    /// Additional MP3 file at 192 kbit/s after timing and quality checks.
    Mp3,
}

impl Encoding {
    /// Check whether the selected encoder accepts this rate without resampling.
    ///
    /// # Errors
    /// Returns [`AudioErrorKind::Unsupported`] for unsupported compressed rates.
    pub fn validate(self, rate: u32) -> AudioResult<()> {
        let codec = match self {
            Self::Wave => return Ok(()),
            Self::Vorbis => "Vorbis",
            Self::Mp3 => "MP3",
        };
        if matches!(rate, 32_000 | 44_100 | 48_000) {
            Ok(())
        } else {
            Err(AudioError::new(
                AudioErrorKind::Unsupported,
                format!(
                    "render: {codec} delivery supports 32000, 44100 or 48000 Hz without implicit rate conversion"
                ),
            ))
        }
    }
}

/// Complete render files and the metadata used to verify a publication.
pub struct Delivery {
    /// Bytes of `render.wav`.
    pub wav: Vec<u8>,
    /// File name and bytes for the selected compressed format.
    pub encoded: Option<(&'static str, Vec<u8>)>,
    /// Versioned renderer report with optional lossy delivery evidence.
    pub report: Value,
}

impl Rendered {
    /// Encode the selected output and validate its presentation timing.
    ///
    /// # Errors
    /// Unsupported rates, invalid WAV, encoder or quality failures return no files.
    pub fn deliver(self, encoding: Encoding) -> AudioResult<Delivery> {
        encoding.validate(self.wave.sample_rate)?;
        encode(self, encoding).map_err(codec_error)
    }
}

fn encode(rendered: Rendered, encoding: Encoding) -> Result<Delivery> {
    let Rendered { wave, mut report } = rendered;
    let wav = wave.to_bytes()?;
    if Wave::from_bytes(&wav)? != wave {
        return Err("render: reference WAV did not verify".into());
    }
    let (name, bytes, mut evidence) = match encoding {
        Encoding::Wave => {
            return Ok(Delivery {
                wav,
                encoded: None,
                report,
            });
        }
        Encoding::Vorbis => {
            let encoded = vorbis::encode(&wave, 0.7)?;
            (
                "render.ogg",
                encoded.bytes,
                json!({
                    "format":"ogg",
                    "encoder":"oxideav-vorbis 0.0.12",
                    "quality":0.7,
                    "coupling":false,
                    "stream":encoded.stream,
                    "decoded_error":"not measured for this output; representative independent-consumer quality accepted"
                }),
            )
        }
        Encoding::Mp3 => {
            let delivery = mp3::delivery(&wave)?;
            let stream = mp3::stream::inspect(&delivery.encoded.bytes)?;
            (
                "render.mp3",
                delivery.encoded.bytes,
                json!({
                    "format":"mp3",
                    "encoder":"oxideav-mp3 0.1.3",
                    "bitrate_kbps":192,
                    "timing":delivery.encoded.timing,
                    "stream":stream,
                    "validation":delivery.validation
                }),
            )
        }
    };
    evidence["schema"] = json!("bof3.audio.delivery/v1");
    evidence["lossy"] = json!(true);
    evidence["reference_wav_sha256"] = json!(sha256_hex(&wav));
    evidence["encoded_sha256"] = json!(sha256_hex(&bytes));
    evidence["encoded_bytes"] = json!(bytes.len());
    report
        .as_object_mut()
        .ok_or("render: invalid renderer report")?
        .insert("delivery".to_owned(), evidence);
    Ok(Delivery {
        wav,
        encoded: Some((name, bytes)),
        report,
    })
}

impl Delivery {
    /// Verify the reopened WAV and optional compressed file before publication.
    ///
    /// # Errors
    /// Rejects changed bytes, missing or extra output, and inconsistent stream metadata.
    pub fn verify(&self, wav: &[u8], encoded: Option<&[u8]>) -> AudioResult<()> {
        if wav != self.wav {
            return Err(AudioError::new(
                AudioErrorKind::Integrity,
                "render: written WAV did not verify; output not published",
            ));
        }
        Wave::from_bytes(wav)?;
        let valid = match (&self.encoded, encoded) {
            (None, None) => true,
            (Some((name, original)), Some(bytes)) if bytes == original => {
                let stream = inspect(name, bytes).map_err(codec_error)?;
                stream == self.report["delivery"]["stream"]
            }
            _ => false,
        };
        if !valid {
            return Err(AudioError::new(
                AudioErrorKind::Integrity,
                "render: written encoded audio did not verify; output not published",
            ));
        }
        Ok(())
    }
}

fn inspect(name: &str, bytes: &[u8]) -> Result<Value> {
    Ok(match name {
        "render.ogg" => serde_json::to_value(vorbis::inspect(bytes)?)?,
        "render.mp3" => serde_json::to_value(mp3::stream::inspect(bytes)?)?,
        _ => return Err("render: unsupported encoded output".into()),
    })
}

fn codec_error(cause: Box<dyn std::error::Error + Send + Sync>) -> AudioError {
    AudioError::with_source(AudioErrorKind::Codec, cause.to_string(), cause)
}
