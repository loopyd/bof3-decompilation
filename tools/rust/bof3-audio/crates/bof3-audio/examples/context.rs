//! Convert an independently supplied original RAM capture to a frozen pitch context.

fn main() -> Result<(), Box<dyn std::error::Error + Send + Sync>> {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    if args.len() != 2 {
        return Err(
            "usage: context US_EXE ORIGINAL_RAM; writes pitch-context JSON to stdout".into(),
        );
    }
    let context = bof3_audio::development::pitch_context(
        std::fs::read(&args[0])?,
        &std::fs::read(&args[1])?,
    )?;
    println!("{}", String::from_utf8(context)?);
    Ok(())
}
