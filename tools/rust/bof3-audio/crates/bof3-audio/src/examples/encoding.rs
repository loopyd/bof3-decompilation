//! Evaluate delivery encoders against retained PCM; this is not a production renderer.

use crate::interchange::{Delivery, Member};
use crate::{
    Result,
    codec::{mp3, rate, vorbis},
    digest::sha256_hex,
    interchange::wave::Wave,
};
use serde_json::{Value, json};
use std::time::Instant;

pub(super) fn run(input: Vec<u8>, target_rate: Option<u32>) -> Result<Delivery<Value>> {
    let source = Wave::from_bytes(&input)?;
    let converted = target_rate
        .map(|target| rate::convert(&source.pcm, source.channels, source.sample_rate, target))
        .transpose()?;
    let (wave, conversion) = match converted {
        Some(converted) => (
            Wave::new(source.channels, converted.report.output_rate, converted.pcm)?,
            Some(converted.report),
        ),
        None => (source, None),
    };
    if wave.frames() == 0 {
        return Err("encoder evaluation needs nonempty PCM".into());
    }
    let mut files = Vec::new();
    let reference = wave.to_bytes()?;
    let mut results = Vec::new();
    for codec in ["mp3", "ogg"] {
        let started = Instant::now();
        let encoded = match codec {
            "mp3" => mp3::encode(&wave, 192).map(|encoded| (encoded.bytes, json!(encoded.timing))),
            _ => vorbis::encode(&wave, 0.7).map(|encoded| (encoded.bytes, json!(encoded.stream))),
        };
        let row: Value = match encoded {
            Ok((bytes, timing)) => {
                let row = json!({"format": codec, "bytes": bytes.len(),
                    "sha256": sha256_hex(&bytes), "seconds": started.elapsed().as_secs_f64(),
                    "timing": timing});
                files.push(Member {
                    name: format!("encoded.{codec}"),
                    bytes,
                });
                row
            }
            Err(error) => json!({"format": codec, "error": error.to_string(),
                "seconds": started.elapsed().as_secs_f64()}),
        };
        results.push(row);
    }
    let report = json!({
        "schema": "bof3.audio.delivery-evaluation/v3",
        "source_sha256": sha256_hex(&input),
        "reference_sha256": sha256_hex(&reference), "conversion": conversion,
        "sample_rate": wave.sample_rate, "channels": wave.channels, "frames": wave.frames(),
        "mp3": {"version": "0.1.3", "bitrate_kbps": 192, "preset": "High",
            "delay_signaling": true, "extra_flush_frames": 1152,
            "encoder_identifier": "OxAV0.1.3"},
        "vorbis": {"version": "0.0.12", "quality": 0.7},
        "results": results, "production_acceptance": false,
        "remaining": ["independent decoding", "fidelity", "delay and padding", "presentation duration"]
    });
    files.push(Member {
        name: "source.wav".into(),
        bytes: input,
    });
    files.push(Member {
        name: "reference.wav".into(),
        bytes: reference,
    });
    Ok(Delivery { files, report })
}
