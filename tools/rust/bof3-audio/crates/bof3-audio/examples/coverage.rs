//! Local auxiliary corpus audit; original dispatch only, not PCM fidelity.
type Result<T> = std::result::Result<T, Box<dyn std::error::Error + Send + Sync>>;
#[path = "support/corpus.rs"]
mod corpus;
fn main() -> Result<()> {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    if args.len() != 3 {
        return Err("usage: coverage US_EXE BIOS CORPUS_ROOT".into());
    }
    let media = corpus::archives(std::path::Path::new(&args[2]))?;
    let inputs: Vec<_> = media
        .iter()
        .map(bof3_audio::interchange::Member::input)
        .collect();
    let report = bof3_audio::examples::coverage(
        std::fs::read(&args[0])?,
        std::fs::read(&args[1])?,
        &inputs,
    )?;
    println!("{}", serde_json::to_string_pretty(&report)?);
    if report["dispatch_coverage_passed"] != true {
        return Err("cue corpus coverage incomplete; see JSON report".into());
    }
    Ok(())
}
