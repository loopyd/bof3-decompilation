//! Reconstruct full US reference streams into a new directory, preserving inputs.

use std::{fs::OpenOptions, io::Write, path::PathBuf};

fn main() -> Result<(), Box<dyn std::error::Error + Send + Sync>> {
    let mut args = std::env::args_os().skip(1);
    let track = PathBuf::from(
        args.next()
            .ok_or("usage: recovery RAW_TRACK NEW_OUTPUT_DIRECTORY")?,
    );
    let output = PathBuf::from(args.next().ok_or("new output directory required")?);
    if args.next().is_some() {
        return Err("unexpected argument".into());
    }
    if output.exists() {
        return Err("output directory already exists; refusing to replace it".into());
    }
    let recovery = bof3_audio::development::recover_xa(std::fs::read(&track)?)?;
    std::fs::create_dir(&output)?;
    for member in recovery.files {
        let path = output.join(member.name);
        std::fs::create_dir_all(path.parent().ok_or("missing stream directory")?)?;
        let mut file = OpenOptions::new().write(true).create_new(true).open(path)?;
        file.write_all(&member.bytes)?;
        file.sync_all()?;
    }
    let mut manifest = OpenOptions::new()
        .write(true)
        .create_new(true)
        .open(output.join("streams.json"))?;
    let mut report = recovery.report;
    report["track"] = serde_json::to_value(track)?;
    serde_json::to_writer_pretty(&mut manifest, &report)?;
    manifest.write_all(b"\n")?;
    manifest.sync_all()?;
    println!(
        "Recovered four complete XA/STR extents into {}",
        output.display()
    );
    Ok(())
}
