//! Development-only direct closure, guest preparation and bounded playback coverage.
type Result<T> = std::result::Result<T, Box<dyn std::error::Error + Send + Sync>>;
fn main() -> Result<()> {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    if args.len() != 1 && args.len() != 5 {
        return Err("usage: closure US_EXE [BIOS EMI SEQUENCE FRAMES]".into());
    }
    let playback = if args.len() == 5 {
        Some(bof3_audio::examples::Playback {
            sequence: args[3].to_str().ok_or("sequence must be UTF-8")?.parse()?,
            frames: args[4].to_str().ok_or("frames must be UTF-8")?.parse()?,
            firmware: std::fs::read(&args[1])?,
            archive: std::fs::read(&args[2])?,
        })
    } else {
        None
    };
    let report = bof3_audio::examples::closure(std::fs::read(&args[0])?, playback)?;
    println!("{}", serde_json::to_string_pretty(&report)?);
    Ok(())
}
