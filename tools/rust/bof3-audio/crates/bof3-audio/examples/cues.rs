//! Original game SFX dispatcher probe with source-qualified auxiliary data.
type Result<T> = std::result::Result<T, Box<dyn std::error::Error + Send + Sync>>;
fn main() -> Result<()> {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    if args.len() != 10 {
        return Err("usage: cues US_EXE BIOS EMI VH VB AUX EVENTS FRAMES TAIL_FRAMES WAV".into());
    }
    let number =
        |i: usize| -> Result<u32> { Ok(args[i].to_str().ok_or("non-UTF8 number")?.parse()?) };
    let frames = number(7)?;
    let tail = number(8)?;
    let runtime = bof3_audio::examples::Runtime {
        executable: std::fs::read(&args[0])?,
        firmware: std::fs::read(&args[1])?,
        archive: std::fs::read(&args[2])?,
    };
    let probe = bof3_audio::examples::BankProbe {
        header: number(3)? as usize,
        body: number(4)? as usize,
        frames,
        tail,
    };
    let (report, wav) = bof3_audio::examples::cues(
        runtime,
        probe,
        number(5)? as usize,
        args[6].to_str().ok_or("non-UTF8 events")?,
    )?;
    std::fs::write(&args[9], wav)?;
    println!("{}", serde_json::to_string_pretty(&report)?);
    Ok(())
}
