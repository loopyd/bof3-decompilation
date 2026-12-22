//! Evaluate delivery encoders against retained PCM; this is not a production renderer.
type Result<T> = std::result::Result<T, Box<dyn std::error::Error + Send + Sync>>;
use std::{fs, path::Path};
fn main() -> Result<()> {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    if !matches!(args.len(), 2 | 3) {
        return Err("usage: encoding INPUT_WAV NEW_OUTPUT_DIR [TARGET_RATE]".into());
    }
    let input = fs::read(&args[0])?;
    let target_rate = args
        .get(2)
        .map(|value| -> Result<u32> {
            Ok(value.to_str().ok_or("target rate must be UTF-8")?.parse()?)
        })
        .transpose()?;
    let delivery = bof3_audio::examples::encoding(input, target_rate)?;
    let output = Path::new(&args[1]);
    fs::create_dir(output)?;
    for file in delivery.files {
        fs::write(output.join(file.name), file.bytes)?;
    }
    let report = delivery.report;
    let failed = report["results"]
        .as_array()
        .ok_or("missing encoding report")?
        .iter()
        .any(|row| row.get("error").is_some());
    let report = serde_json::to_string_pretty(&report)?;
    fs::write(output.join("encoding.json"), &report)?;
    println!("{report}");
    if failed {
        return Err(
            "delivery encoder evaluation failed; retained diagnostics are not acceptance".into(),
        );
    }
    Ok(())
}
