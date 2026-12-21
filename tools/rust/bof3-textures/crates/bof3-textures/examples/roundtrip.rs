use std::{env, io, path::Path};

use bof3_textures::{
    Error, Result,
    targets::{self, Archive, files::read_bounded},
};

fn main() -> Result<()> {
    let args = env::args_os().skip(1).collect::<Vec<_>>();
    let [image, companion] = args.as_slice() else {
        return Err(Error::Invalid("usage: roundtrip IMAGE COMPANION".into()));
    };
    let image = read_bounded(Path::new(image), targets::MAX_IMAGE_BYTES as u64)?;
    let companion = read_bounded(Path::new(companion), targets::MAX_COMPANION_BYTES as u64)?;
    let archives = targets::repack(&image, &companion)?;
    let files = archives.iter().map(Archive::as_source).collect::<Vec<_>>();
    let report = targets::verify(&image, &companion, &files)?;
    serde_json::to_writer(io::stdout().lock(), &report)?;
    Ok(())
}
