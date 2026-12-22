//! Bounded ROM execution with explicit RAM/register inputs; no HLE BIOS dispatch.
type Result<T> = std::result::Result<T, Box<dyn std::error::Error + Send + Sync>>;
use std::{io::Read, path::PathBuf};
fn read_bounded(path: &std::path::Path, limit: usize) -> Result<Vec<u8>> {
    let mut bytes = Vec::new();
    std::fs::File::open(path)?
        .take(limit as u64 + 1)
        .read_to_end(&mut bytes)?;
    if bytes.len() > limit {
        return Err(format!("input exceeds {limit} bytes: {}", path.display()).into());
    }
    Ok(bytes)
}
fn main() -> Result<()> {
    let mut args = std::env::args_os().skip(1);
    let rom_path = PathBuf::from(args.next().ok_or("usage: firmware BIOS CONTEXT_JSON")?);
    let context_path = PathBuf::from(args.next().ok_or("missing context JSON")?);
    if args.next().is_some() {
        return Err("usage: firmware BIOS CONTEXT_JSON".into());
    }
    let context_bytes = read_bounded(&context_path, 65536)?;
    let context: serde_json::Value = serde_json::from_slice(&context_bytes)?;
    let ram = context["ram"]
        .as_str()
        .map(|name| read_bounded(&context_path.with_file_name(name), 2 * 1024 * 1024))
        .transpose()?;
    let report =
        bof3_audio::examples::firmware(read_bounded(&rom_path, 512 * 1024)?, &context_bytes, ram)?;
    println!("{}", serde_json::to_string_pretty(&report)?);
    Ok(())
}
