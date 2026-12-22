#![cfg(target_os = "linux")]

use bof3_audio::{codecs::Wave, examples::mp3};

#[path = "mp3/consumer.rs"]
mod consumer;

#[test]
#[ignore = "requires installed mpg123 library; independent delivery acceptance check"]
fn mpg123_preserves_duration_channel_layout_and_boundary_impulses() {
    check_boundary_impulses(&[192]);
}

#[test]
#[ignore = "requires installed mpg123; expanded codec conformance gate"]
fn mpg123_supported_bitrates_preserve_boundary_impulses() {
    check_boundary_impulses(&[128, 192, 256, 320]);
}

fn check_boundary_impulses(bitrates: &[u32]) {
    use std::{
        fs,
        time::{SystemTime, UNIX_EPOCH},
    };
    let root = std::env::temp_dir().join(format!(
        "bof3-mp3-{}-{}",
        std::process::id(),
        SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .unwrap()
            .as_nanos()
    ));
    fs::create_dir(&root).unwrap();
    let mut failures = Vec::new();
    let mut decoded_cases = 0;
    let mut rejected_cases = 0;
    for rate in [32000, 44100, 48000] {
        for channels in [1u16, 2] {
            for (frames, bitrate) in
                [1usize, 100, 576, 1152, 1153, 8193]
                    .into_iter()
                    .flat_map(|frames| {
                        bitrates
                            .iter()
                            .copied()
                            .map(move |bitrate| (frames, bitrate))
                    })
            {
                let count = usize::from(channels);
                let mut pcm = vec![0i16; frames * count];
                for ch in 0..count {
                    pcm[ch] = 22000 - ch as i16 * 6000;
                    pcm[(frames - 1) * count + ch] = pcm[ch];
                }
                let wave = Wave::new(channels, rate, pcm).unwrap();
                if rate == 32000 && channels == 1 && bitrate >= 256 {
                    let error = mp3::encode(&wave, bitrate).unwrap_err().to_string();
                    assert!(error.contains("4095-bit length field"), "{error}");
                    rejected_cases += 1;
                    continue;
                }
                let encoded = mp3::encode(&wave, bitrate).unwrap();
                let name = format!("{rate}-{channels}-{frames}-{bitrate}");
                let input = root.join(format!("{name}.mp3"));
                fs::write(&input, encoded).unwrap();
                let decoded = consumer::decode(&input);
                assert_eq!(decoded.rate, rate, "{name}");
                assert_eq!(decoded.channels, channels, "{name}");
                let pcm = decoded.pcm;
                assert_eq!(pcm.len(), frames * count, "{name}");
                // A correct duration alone can conceal truncation or a shifted
                // signal. Both retained boundary impulses must also survive.
                for ch in 0..count {
                    let expected = i32::from(wave.pcm[ch]);
                    for (boundary, value) in
                        [("first", pcm[ch]), ("last", pcm[(frames - 1) * count + ch])]
                    {
                        if i32::from(value) <= expected / 2 {
                            failures.push(format!(
                                "{name} channel {ch}: {boundary} impulse {value}, expected > {}",
                                expected / 2
                            ));
                        }
                    }
                }
                decoded_cases += 1;
            }
        }
    }
    assert!(
        failures.is_empty(),
        "{decoded_cases} decoded cases, {rejected_cases} rejected configurations; fixtures in {}: {}",
        root.display(),
        failures.join("; ")
    );
    fs::remove_dir_all(root).unwrap();
}
