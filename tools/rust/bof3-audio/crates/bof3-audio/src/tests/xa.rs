#[path = "xa/cases.rs"]
mod cases;
#[path = "xa/consumer.rs"]
mod consumer;
#[path = "xa/cue.rs"]
mod cue;
#[path = "reference/xa.rs"]
mod reference;

#[path = "xa/coding.rs"]
mod coding;

#[path = "xa/corpus.rs"]
mod corpus;

#[path = "xa/encoder.rs"]
mod encoder;

#[path = "xa/extraction.rs"]
mod extraction;

#[path = "xa/packing.rs"]
mod packing;

#[path = "xa/reconstruction.rs"]
mod reconstruction;

#[path = "xa/selection.rs"]
mod selection;

fn truncated_source(directory: &std::path::Path, name: &str, sectors: usize) -> std::path::PathBuf {
    use std::{env, fs, path::PathBuf};
    let original = PathBuf::from(env::var_os("BOF3_AUDIO_CORPUS").unwrap()).join(name);
    let data = fs::read(&original).unwrap();
    let path = directory.join(original.file_name().unwrap());
    let end = sectors * crate::archive::XA_SECTOR_BYTES;
    assert!(end < data.len());
    fs::write(&path, &data[..end]).unwrap();
    path
}
