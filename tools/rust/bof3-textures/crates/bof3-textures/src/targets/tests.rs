use serde_json::{Value, json};

use super::{companion::Opened, coordinates::check_changes, pixels::Pixels, *};
use crate::{
    Error,
    catalog::{self, CoordinateSpace},
    codecs::{self, WordImage, bank, lzss},
    digest::sha256_hex,
    interchange::edits::ByteEdits,
};

fn words(values: &[u16]) -> Pixels {
    Pixels::Direct(WordImage {
        width: values.len(),
        height: 1,
        words: values.to_vec(),
    })
}

#[test]
fn indexed_and_truecolor_resaves_preserve_source_slots() {
    let palette = [0, 0x8000, 0x7fff, 0x7fff];
    let source = Pixels::indexed(4, 1, vec![0, 1, 2, 3], &palette).unwrap();
    let direct = words(&palette);
    let saved = direct.encode().unwrap();
    assert_eq!(source.edited(&source.encode().unwrap()).unwrap(), source);
    assert_eq!(source.edited(&saved).unwrap(), source);
    assert_eq!(direct.edited(&saved).unwrap(), direct);
    let changed = words(&[0x8000, 0, 0x7fff, 0x7fff]).encode().unwrap();
    assert_eq!(
        source.edited(&changed).unwrap(),
        Pixels::indexed(4, 1, vec![1, 0, 2, 3], &palette).unwrap()
    );
    let ambiguous = words(&[0x7fff, 0, 0, 0]).encode().unwrap();
    assert!(
        source
            .edited(&ambiguous)
            .unwrap_err()
            .to_string()
            .contains("ambiguous")
    );
    assert!(
        source
            .edited(&words(&[0, 0, 0, 31]).encode().unwrap())
            .is_err()
    );
    assert!(direct.edited(&words(&[0]).encode().unwrap()).is_err());
    assert!(codecs::rgba_word([1, 0, 0, 255]).is_err());
    assert_ne!(codecs::word_rgba(0), codecs::word_rgba(0x8000));
    for bits in [4, 8] {
        let plane = codecs::indices(&palette, bits).unwrap();
        assert_eq!(codecs::words_from_indices(&plane, bits).unwrap(), palette);
    }
}

#[test]
fn stored_bank_indices_preserve_values_outside_the_color_table() {
    let bytes = vec![0, 31, 33, 64, 165, 167, 255];
    assert!(Pixels::indexed(7, 1, bytes.clone(), &[0; 32]).is_err());
    let original = Pixels::indices(7, 1, bytes).unwrap();
    let edited = Pixels::indices(7, 1, vec![1, 31, 33, 64, 165, 167, 255]).unwrap();
    for valid in [&original, &edited] {
        assert_eq!(original.edited(&valid.encode().unwrap()).unwrap(), *valid);
    }
    assert!(original.edited(&words(&[31; 7]).encode().unwrap()).is_err());
}

#[test]
fn compressed_round_trip_keeps_original_tokens_header_and_padding() {
    let original = [
        3, 0, 0, 0, 0x11, 0x22, 0x1f, 1, 0x1e, 2, 3, 0xff, 0xda, 0xff,
    ];
    let decoded = bank::decode(&original).unwrap();
    assert_eq!(decoded.bytes, [1, 2, 3]);
    assert_eq!(bank::encode(&decoded.bytes, &original).unwrap(), original);
    assert!(bank::encode(&[1, 2, 3, 4], &original).is_err());
    let strip = [8, 0, 0, 0, 5, 1, 0xee, 0x10, 0, 0xf1, 0x10];
    let mut pixels = lzss::decode(&strip, 8).unwrap().bytes;
    assert_eq!(pixels, [1, 1, 1, 1, 0, 1, 0, 1]);
    pixels[1] = 0;
    let edited = lzss::encode(&pixels, &strip).unwrap();
    assert_eq!(edited.len(), strip.len());
    assert_eq!(lzss::decode(&edited, 8).unwrap().bytes, pixels);
    assert!(lzss::encode(&[1, 2, 3, 4, 5, 6, 7, 8], &strip).is_err());
    let overshooting = [5, 0, 0, 0, 3, 3, 7, 0, 1];
    let edited = lzss::encode(&[4, 7, 0, 0, 0], &overshooting).unwrap();
    let reopened = lzss::decode(&edited, 5).unwrap();
    assert_eq!(reopened.bytes, [4, 7, 0, 0, 0]);
    assert_eq!(reopened.overshoot, [0]);
    let tightly_packed = [8, 0, 0, 0, 1, 2, 0x1f, 0x11, 0xe4, 0xff, 0xff];
    assert_eq!(bank::decode(&tightly_packed).unwrap().bytes, [0x11; 8]);
    assert!(bank::encode(&[0, 1, 2, 3, 4, 5, 6, 7], &tightly_packed).is_err());
}

#[test]
fn edits_respect_the_original_coordinate_space_and_all_shared_uses() {
    let original = [0, 1, 2, 3];
    let mut edits = ByteEdits::new(&original);
    edits.add("a", vec![0, 7, 2, 3]).unwrap();
    edits.add("b", vec![0, 7, 2, 3]).unwrap();
    let changed = edits.finish().unwrap();
    let extent = Extent::file(11, 1);
    check_changes(
        "entry",
        Some(10),
        [&extent].into_iter(),
        &original,
        &changed,
    )
    .unwrap();
    for base in [Some(11), None] {
        assert!(check_changes("entry", base, [&extent].into_iter(), &original, &changed).is_err());
    }
    let decoded = Extent {
        space: CoordinateSpace::DecodedBank,
        offset: 1,
        length: 1,
    };
    check_changes("bank", None, [&decoded].into_iter(), &original, &changed).unwrap();
    let mut conflict = ByteEdits::new(&original);
    conflict.add("a", changed).unwrap();
    conflict.add("b", vec![0, 6, 2, 3]).unwrap();
    assert!(matches!(conflict.finish(), Err(Error::Conflict(_))));
    assert!(Extent::file(u64::MAX, 1).checked(4).is_err());
    assert!(Extent::file(0, 0).checked(4).is_err());
    assert!(Extent::file(3, 2).checked(4).is_err());
}

const BODY: &[u8] = b"fixture";

fn description() -> Value {
    json!({"resolved":{
        "request":{"target":"SLUS_004.22:BIN/FIXTURE.EMI#entry-001","image":"png"},
        "sources":[{"path":"BIN/FIXTURE.EMI","size":BODY.len(),"sha256":sha256_hex(BODY),"emi_entries":2}],
        "interpretation_sha256":catalog::interpretation_hash(),
        "editable":[{"offset":1,"length":1}]
    }})
}

fn companion_bytes(metadata: &Value) -> Vec<u8> {
    let json = serde_json::to_vec(metadata).unwrap();
    let mut bytes = b"BOF3TEX\0".to_vec();
    bytes.extend(1u32.to_le_bytes());
    bytes.extend((json.len() as u32).to_le_bytes());
    bytes.extend(json);
    bytes.extend(BODY);
    bytes
}

fn inspect(bytes: &[u8], expected: &[u8]) -> crate::Result<()> {
    let opened = Opened::read(bytes)?;
    opened.sources()?;
    opened.check(expected)
}

#[test]
fn companion_rejects_bad_framing_and_corrupt_members() {
    let baseline = description();
    let expected = serde_json::to_vec(&baseline).unwrap();
    let pair = companion_bytes(&baseline);
    inspect(&pair, &expected).unwrap();
    let open = Opened::read(&pair).unwrap();
    assert!(matches!(
        Inputs::new(&open.sources().unwrap(), open.request()),
        Err(Error::UnsupportedRelease(_))
    ));
    for size in [0, 7, 8, 15, 16, pair.len() - 1] {
        assert!(inspect(&pair[..size], &expected).is_err());
    }
    for at in [0, 8, 12, 15, pair.len() - 1] {
        let mut copy = pair.clone();
        copy[at] ^= 0xff;
        assert!(inspect(&copy, &expected).is_err());
    }
    let mut extra = pair;
    extra.push(0);
    assert!(inspect(&extra, &expected).is_err());
}

#[test]
fn companion_rejects_duplicate_overlapping_and_forged_bindings() {
    let baseline = description();
    let expected = serde_json::to_vec(&baseline).unwrap();
    let reject = |value: &Value| inspect(&companion_bytes(value), &expected).unwrap_err();
    let mut copy = baseline.clone();
    copy["resolved"]["interpretation_sha256"] = json!("old");
    assert!(matches!(reject(&copy), Error::StaleIndex(_)));
    let mut copy = baseline.clone();
    let file = baseline["resolved"]["sources"][0].clone();
    copy["resolved"]["sources"] = json!([file, file]);
    assert!(matches!(reject(&copy), Error::Invalid(_)));
    let mut copy = baseline.clone();
    copy["resolved"]["sources"][0]["offset"] = json!(0);
    assert!(matches!(reject(&copy), Error::Json(_)));
    let mut copy = baseline.clone();
    copy["resolved"]["sources"][0]["size"] = json!(u64::MAX);
    assert!(matches!(reject(&copy), Error::Invalid(_)));
    let mut copy = baseline.clone();
    copy["resolved"]["editable"][0]["length"] = json!(BODY.len());
    assert!(matches!(reject(&copy), Error::Invalid(_)));
    let mut copy = baseline;
    copy["resolved"]["request"]["target"] = json!("SLUS_004.22:BIN/FIXTURE.EMI#entry-002");
    assert!(matches!(reject(&copy), Error::Invalid(_)));
}
