use crate::{codec::mp3, interchange::wave::Wave};

#[path = "mp3/stream.rs"]
mod stream;

#[test]
fn encoding_is_deterministic_and_identifies_the_actual_encoder() {
    let wave = Wave::new(2, 44100, vec![0; 2306]).unwrap();
    let first = mp3::encode(&wave, 256).unwrap();
    let second = mp3::encode(&wave, 256).unwrap();
    assert_eq!(first.bytes, second.bytes);
    assert!(first.bytes.windows(9).any(|s| s == b"OxAV0.1.3"));
    assert!(!first.bytes.windows(4).any(|s| s == b"LAME"));
    assert_eq!(first.timing.input_frames, 1153);
}

#[test]
fn oversized_granule_budgets_are_rejected_without_changing_the_bitrate() {
    let wave = Wave::new(1, 32000, vec![22000]).unwrap();
    for (bitrate, budget) in [(256, 4508), (320, 5660)] {
        let error = mp3::encode(&wave, bitrate).unwrap_err().to_string();
        assert!(error.contains("oxideav-mp3 0.1.3"), "{error}");
        assert!(error.contains(&format!("{bitrate} kbit/s")), "{error}");
        assert!(error.contains(&format!("{budget}-bit")), "{error}");
        assert!(error.contains("4095-bit length field"), "{error}");
    }
}

#[test]
fn unsupported_rates_and_incomplete_pcm_are_rejected_before_encoding() {
    let wave = Wave::new(1, 37800, vec![1]).unwrap();
    assert!(
        mp3::encode(&wave, 192)
            .unwrap_err()
            .to_string()
            .contains("rate conversion")
    );
    let mut wave = Wave::new(1, 44100, vec![1]).unwrap();
    assert!(mp3::encode(&wave, 64).is_err());
    wave.channels = 2;
    assert!(mp3::encode(&wave, 192).is_err());
    wave.channels = 3;
    assert!(mp3::encode(&wave, 192).is_err());
    wave.channels = 1;
    wave.pcm.clear();
    assert!(mp3::encode(&wave, 192).is_err());
}
