//! Diagnose note-on zero-step sample values; no SF2 acceptance follows automatically.
type Result<T> = std::result::Result<T, Box<dyn std::error::Error + Send + Sync>>;
#[path = "support/corpus.rs"]
mod corpus;
fn main() -> Result<()> {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    if args.len() != 2 {
        return Err("usage: pitch US_EXE CORPUS_ROOT".into());
    }
    let media = corpus::archives(std::path::Path::new(&args[1]))?;
    let inputs: Vec<_> = media
        .iter()
        .map(bof3_audio::interchange::Member::input)
        .collect();
    let report = bof3_audio::examples::pitch(std::fs::read(&args[0])?, &inputs)?;
    println!("{}", serde_json::to_string_pretty(&report)?);
    Ok(())
}
