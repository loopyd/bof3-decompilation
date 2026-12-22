use super::Image;
use crate::digest::sha256_hex;

const IMAGE: &[u8] = include_bytes!(concat!(env!("OUT_DIR"), "/kernel.bin"));
const SYMBOLS: &str = include_str!(concat!(env!("OUT_DIR"), "/kernel.sym"));
const MANIFEST: &str = include_str!(concat!(env!("OUT_DIR"), "/kernel.json"));

#[test]
fn embedded_guest_identifies_all_three_artifacts() {
    let image = Image::embedded().unwrap();
    let evidence = image.evidence();
    assert_eq!(evidence.image_sha256, sha256_hex(IMAGE));
    assert_eq!(evidence.symbols_sha256, sha256_hex(SYMBOLS.as_bytes()));
    assert_eq!(evidence.manifest_sha256, sha256_hex(MANIFEST.as_bytes()));
    assert_eq!(evidence.entry, 0x8002_0000);
    assert_eq!(evidence.image_end - evidence.entry, IMAGE.len() as u32);
    assert!(evidence.allocation_end <= 0x8005_0000);
}

#[test]
fn rejects_missing_mismatched_or_unrecognized_guest_inputs() {
    let mut changed = IMAGE.to_vec();
    changed[0] ^= 1;
    assert!(Image::parse(changed, SYMBOLS, MANIFEST).is_err());
    assert!(Image::parse(Vec::new(), SYMBOLS, MANIFEST).is_err());
    assert!(Image::parse(IMAGE.to_vec(), "", MANIFEST).is_err());
    assert!(Image::parse(IMAGE.to_vec(), SYMBOLS, "").is_err());
    for field in ["bof3.audio-driver/v1", "mips1-le-o32"] {
        assert!(
            Image::parse(IMAGE.to_vec(), SYMBOLS, &MANIFEST.replace(field, "unknown")).is_err()
        );
    }
}

#[test]
fn matching_digests_cannot_hide_invalid_symbols_or_bounds() {
    for name in [
        "audio_calls_start",
        "audio_sound_initialize",
        "audio_kernel_bss_end",
        "audio_sequence_scheduler",
        "audio_staging_transfer",
        "audio_reset_payload",
        "audio_exception_stack_end",
        "audio_xa_tick",
    ] {
        let row = SYMBOLS
            .lines()
            .find(|line| line.ends_with(&format!(" {name}")))
            .unwrap();
        let symbols = SYMBOLS.replace(row, &format!("ffffffff T {name}"));
        let manifest = MANIFEST.replace(
            &sha256_hex(SYMBOLS.as_bytes()),
            &sha256_hex(symbols.as_bytes()),
        );
        assert!(
            Image::parse(IMAGE.to_vec(), &symbols, &manifest).is_err(),
            "{name}"
        );
    }
}
