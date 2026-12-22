use bof3_audio::render::{Body, Decoder, PsxOptions, SAMPLE_RATE, Selection};
use std::{env, error::Error, fs, path::PathBuf};

fn main() -> Result<(), Box<dyn Error>> {
    let path = PathBuf::from(env::args_os().nth(1).ok_or("supply a music EMI path")?);
    let source = path
        .file_name()
        .and_then(|name| name.to_str())
        .ok_or("expected a UTF-8 filename")?;
    let bytes = fs::read(&path)?;
    let mut decoder = Decoder::open(Selection::Psx {
        source,
        archive: &bytes,
        options: PsxOptions {
            sequence: 0,
            layout: None,
            body: Body::Duration(u64::from(SAMPLE_RATE)),
            release_frames: 4410,
            safety_frames: u64::from(SAMPLE_RATE) * 2,
        },
    })?;
    drop(bytes);

    let mut first = [0; 2048];
    let block = decoder.read(1024, &mut first)?;
    assert_eq!(block.frames, 1024);
    decoder.seek(440)?;
    let mut replay = [0; 512];
    let block = decoder.read(256, &mut replay)?;
    assert_eq!(block.frames, 256);
    assert_eq!(replay, first[880..1392]);
    println!(
        "{} Hz, {} channels, next frame {}",
        decoder.format().sample_rate,
        decoder.format().channels,
        decoder.position()
    );
    Ok(())
}
