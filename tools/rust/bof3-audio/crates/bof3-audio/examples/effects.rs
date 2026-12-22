//! Development evidence for an explicit original-runtime SFX tone.
type Result<T> = std::result::Result<T, Box<dyn std::error::Error + Send + Sync>>;
fn main() -> Result<()> {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    if args.len() != 15 {
        return Err("usage: effects US_EXE BIOS EMI VH VB VOICE PROGRAM TONE KEY FINE LEFT RIGHT FRAMES TAIL_FRAMES WAV".into());
    }
    let number = |i: usize| -> Result<u32> {
        Ok(args[i]
            .to_str()
            .ok_or("non-UTF8 numeric argument")?
            .parse()?)
    };
    let note = bof3_audio::render::Note {
        voice: number(5)?.try_into()?,
        program: number(6)?.try_into()?,
        tone: number(7)?.try_into()?,
        key: number(8)?.try_into()?,
        fine: number(9)?.try_into()?,
        left: number(10)?.try_into()?,
        right: number(11)?.try_into()?,
    };
    let frames = number(12)?;
    let tail = number(13)?;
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
    let (report, wav) = bof3_audio::examples::effects(runtime, probe, note)?;
    std::fs::write(&args[14], wav)?;
    println!("{}", serde_json::to_string_pretty(&report)?);
    Ok(())
}
