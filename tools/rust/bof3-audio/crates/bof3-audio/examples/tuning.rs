//! Diagnostic comparison of isolated pitch calls in EXE and initialized audio RAM.
//! This does not establish stable scheduling contexts or independent PCM fidelity.
type Result<T> = std::result::Result<T, Box<dyn std::error::Error + Send + Sync>>;
#[path = "support/corpus.rs"]
mod corpus;
fn main() -> Result<()> {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    if !(4..=5).contains(&args.len()) {
        return Err("usage: tuning US_EXE BIOS BGM_EMI CORPUS_ROOT [PLAYBACK_FRAMES]".into());
    }
    let playback_frames = args
        .get(4)
        .map(|v| v.to_string_lossy().parse::<u64>())
        .transpose()?
        .unwrap_or(0);
    let media = corpus::archives(std::path::Path::new(&args[3]))?;
    let inputs: Vec<_> = media
        .iter()
        .map(bof3_audio::interchange::Member::input)
        .collect();
    let report = bof3_audio::examples::tuning(
        bof3_audio::examples::Runtime {
            executable: std::fs::read(&args[0])?,
            firmware: std::fs::read(&args[1])?,
            archive: std::fs::read(&args[2])?,
        },
        playback_frames,
        &inputs,
    )?;
    println!("{}", serde_json::to_string_pretty(&report)?);
    Ok(())
}
