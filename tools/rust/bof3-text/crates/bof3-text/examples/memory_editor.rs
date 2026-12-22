use bof3_text::{
    Result, analysis,
    catalog::{Selector, Source, select},
    interchange::{export, repack, validate},
    search::{SearchOptions, search},
    verification::verify,
};

fn main() -> Result<()> {
    let mut original = vec![0; 4096];
    original[0] = 1;
    original[8..16].copy_from_slice(b"MATH_TBL");
    original[16] = 10;
    original[20..24].copy_from_slice(&0x8001_0000u32.to_le_bytes());
    original[2048..2058].copy_from_slice(&[4, 0, 8, 0, b'C', b'a', b't', 0, b'B', 0]);
    let source = Source::new("memory.EMI", &original)?;
    let selector = Selector {
        entry: Some(0),
        bank: Some(0),
        row: Some(1),
        ..Default::default()
    };
    let selected = select(&[source], &selector)?;
    let report = analysis::analyze(&selected)?;
    let row = &report.rows[0];
    assert_eq!(row.file_offset, Some(2052));
    let options = SearchOptions {
        grep: "Cat".into(),
        selector,
        ..Default::default()
    };
    let hits = search(&[source], &options)?;
    assert_eq!(hits[0].hit.literal_spans[0].offset, 2052);

    let mut document: serde_json::Value = serde_json::from_slice(&export(&selected)?)?;
    document["banks"][0][0]["text"] = "Dog{end}".into();
    let edited = serde_json::to_vec(&document)?;
    validate(source, &edited)?;
    let rebuilt = repack(source, &edited)?;
    assert!(verify(source, &edited, &rebuilt)?.matches);
    assert_eq!(&rebuilt[2052..2056], b"Dog\0");
    assert_eq!(&original[2052..2056], b"Cat\0");
    Ok(())
}
