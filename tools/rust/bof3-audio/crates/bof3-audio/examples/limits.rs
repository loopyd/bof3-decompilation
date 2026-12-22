//! Investigate rejected source cues by observing the bounded original runtime.
//! Compares direct dispatch with cue preflight; it is not a render fallback.
type Result<T> = std::result::Result<T, Box<dyn std::error::Error + Send + Sync>>;
#[path = "support/corpus.rs"]
mod corpus;
fn main() -> Result<()> {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    if args.len() != 4 {
        return Err("usage: limits US_EXE BIOS CORPUS_ROOT COVERAGE_JSON".into());
    }
    let media = corpus::archives(std::path::Path::new(&args[2]))?;
    let inputs: Vec<_> = media
        .iter()
        .map(bof3_audio::interchange::Member::input)
        .collect();
    let report = bof3_audio::examples::limits(
        std::fs::read(&args[0])?,
        std::fs::read(&args[1])?,
        &std::fs::read(&args[3])?,
        &inputs,
    )?;
    println!("{}", serde_json::to_string_pretty(&report)?);
    Ok(())
}
