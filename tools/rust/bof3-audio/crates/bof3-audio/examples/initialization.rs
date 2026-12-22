//! Development evidence for BIOS services used by original audio preparation.
type Result<T> = std::result::Result<T, Box<dyn std::error::Error + Send + Sync>>;
fn main() -> Result<()> {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    if args.len() != 3 {
        return Err("usage: initialization US_EXE BIOS EMI".into());
    }
    let report = bof3_audio::examples::initialization(bof3_audio::examples::Runtime {
        executable: std::fs::read(&args[0])?,
        firmware: std::fs::read(&args[1])?,
        archive: std::fs::read(&args[2])?,
    })?;
    println!("{}", serde_json::to_string_pretty(&report)?);
    Ok(())
}
