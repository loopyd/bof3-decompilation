//! Trace original note/pitch calls and SPU writes for an edited zero-step fixture.
type Result<T> = std::result::Result<T, Box<dyn std::error::Error + Send + Sync>>;
fn main() -> Result<()> {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    if args.len() != 3 {
        return Err("usage: silence US_EXE BIOS BGM000_EMI".into());
    }
    let report = bof3_audio::examples::silence(bof3_audio::examples::Runtime {
        executable: std::fs::read(&args[0])?,
        firmware: std::fs::read(&args[1])?,
        archive: std::fs::read(&args[2])?,
    })?;
    println!("{}", serde_json::to_string_pretty(&report)?);
    Ok(())
}
