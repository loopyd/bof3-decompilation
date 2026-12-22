//! Original US executable or explicitly selected sound-routine diagnostic after
//! the BIOS shell-load handoff. No HLE BIOS dispatch or invented kernel tables.
type Result<T> = std::result::Result<T, Box<dyn std::error::Error + Send + Sync>>;
use std::{io::Read, path::Path};
fn read(path: &Path, limit: usize) -> Result<Vec<u8>> {
    let mut bytes = Vec::new();
    std::fs::File::open(path)?
        .take(limit as u64 + 1)
        .read_to_end(&mut bytes)?;
    if bytes.len() > limit {
        return Err("runtime probe input exceeds size limit".into());
    }
    Ok(bytes)
}

fn main() -> Result<()> {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    if args.len() != 3 {
        return Err("usage: runtime BIOS EXE entry|callback-init|sound-init".into());
    }
    let report = bof3_audio::examples::runtime(
        read(Path::new(&args[0]), 512 * 1024)?,
        read(Path::new(&args[1]), 4 * 1024 * 1024)?,
        args[2].to_str().ok_or("non-UTF8 probe mode")?,
    )?;
    println!("{}", serde_json::to_string_pretty(&report)?);
    Ok(())
}
