use super::{bank, song};
use crate::AudioErrorKind;
use crate::digest::sha256_hex;
use crate::render::{
    self, ChannelOrder, Decoder, Encoding, MAX_BLOCK_FRAMES, PcOptions, Selection,
};

fn selection<'a>(midi: &'a [u8], soundfont: &'a [u8]) -> Selection<'a> {
    Selection::Midi {
        midi,
        soundfont,
        options: PcOptions {
            sample_rate: 32_000,
            repeats: 2,
            duration_frames: None,
            release_frames: 777,
            safety_frames: 100_000,
        },
    }
}

#[test]
fn variable_blocks_and_one_frame_reads_keep_tempo_repeats_and_effects() {
    let expected = "0b6915de6f137ed9e48eaf727ced08ce1e4549b49b2cef4011459b4204dc454a";
    let mut decoder = Decoder::open(selection(&song(), &bank(1))).unwrap();
    let format = decoder.format();
    assert_eq!(format.sample_rate, 32_000);
    assert_eq!(format.channels, 2);
    assert_eq!(format.order, ChannelOrder::LeftRight);
    assert_eq!(decoder.end(), Some(96_777));
    let mut pcm = Vec::new();
    for pattern in [&[1, 7, 9, 427, 1001, 13][..], &[1][..]] {
        decoder.restart().unwrap();
        pcm.clear();
        let mut output = vec![1234; 2002];
        for count in pattern.iter().copied().cycle() {
            let block = decoder.read(count, &mut output).unwrap();
            pcm.extend_from_slice(&output[..block.frames as usize * 2]);
            assert_eq!(decoder.position(), pcm.len() as u64 / 2);
            if block.end {
                break;
            }
            assert_eq!(block.frames, count);
        }
        let bytes = pcm.iter().flat_map(|s| s.to_le_bytes()).collect::<Vec<_>>();
        assert_eq!(sha256_hex(&bytes), expected);
    }
    let rendered = render::offline(selection(&song(), &bank(1))).unwrap();
    assert_eq!(rendered.wave.pcm, pcm);
    assert_eq!(rendered.report["started_repeats"], 2);
    assert_eq!(rendered.report["release_frames"], 777);
    let mut output = [321; 950];
    for position in [
        0, 7, 8, 9, 15999, 16000, 47999, 48000, 95999, 96000, 96776, 96777, 23,
    ] {
        decoder.seek(position).unwrap();
        assert_eq!(decoder.position(), position);
        let block = decoder.read(475, &mut output).unwrap();
        let start = position as usize * 2;
        let limit = (start + 950).min(pcm.len());
        assert_eq!(block.frames as usize * 2, limit - start);
        assert_eq!(&output[..limit - start], &pcm[start..limit]);
        assert_eq!(block.end, limit == pcm.len());
    }
}

#[test]
fn invalid_requests_and_empty_queries_leave_position_and_samples_unchanged() {
    fn assert_send<T: Send>() {}
    assert_send::<Decoder>();
    let mut decoder = Decoder::open(selection(&song(), &bank(1))).unwrap();
    let mut other = Decoder::open(selection(&song(), &bank(1))).unwrap();
    let mut output = [-33; 12];
    assert_eq!(decoder.read(0, &mut []).unwrap().frames, 0);
    assert_eq!(
        decoder.read(7, &mut output).unwrap_err().kind(),
        AudioErrorKind::Capacity
    );
    assert!(decoder.read(MAX_BLOCK_FRAMES + 1, &mut output).is_err());
    assert!(decoder.read(u64::MAX, &mut output).is_err());
    assert_eq!(output, [-33; 12]);
    assert_eq!(decoder.position(), 0);
    let mut expected = [0; 12];
    decoder.seek(1234).unwrap();
    other.seek(1234).unwrap();
    for invalid in [96_778, u64::MAX] {
        assert_eq!(
            decoder.seek(invalid).unwrap_err().kind(),
            AudioErrorKind::InvalidSeek
        );
        assert_eq!(decoder.position(), other.position());
        decoder.read(6, &mut output).unwrap();
        other.read(6, &mut expected).unwrap();
        assert_eq!(output, expected);
    }
    decoder.seek(96_776).unwrap();
    output.fill(-33);
    let block = decoder.read(6, &mut output).unwrap();
    assert_eq!(block.frames, 1);
    assert!(block.end);
    assert_eq!(output[2..], [-33; 10]);
    for _ in 0..2 {
        output.fill(41);
        let block = decoder.read(6, &mut output).unwrap();
        assert!(block.end);
        assert_eq!(block.frames, 0);
        assert_eq!(output, [41; 12]);
        assert_eq!(decoder.position(), 96_777);
    }
}

#[test]
fn lossless_and_encoded_delivery_preserve_timing_and_reject_altered_output() {
    for encoding in [Encoding::Wave, Encoding::Vorbis, Encoding::Mp3] {
        let rendered = render::offline(selection(&song(), &bank(1))).unwrap();
        let delivery = rendered.deliver(encoding).unwrap();
        let encoded = delivery.encoded.as_ref().map(|(_, bytes)| bytes.as_slice());
        delivery.verify(&delivery.wav, encoded).unwrap();
        assert!(delivery.verify(&delivery.wav[1..], encoded).is_err());
        if let Some(bytes) = encoded {
            assert!(delivery.verify(&delivery.wav, Some(&bytes[1..])).is_err());
            assert!(encoding.validate(22050).is_err());
            let report = &delivery.report["delivery"];
            match encoding {
                Encoding::Vorbis => assert_eq!(report["stream"]["frames"], 96_777),
                Encoding::Mp3 => assert_eq!(report["timing"]["input_frames"], 96_777),
                Encoding::Wave => unreachable!(),
            }
        }
    }
}
