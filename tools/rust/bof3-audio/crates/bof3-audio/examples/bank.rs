//! Host-fed archive buffers, original US SDK bank open/transfer/SEP routines.
//! This is a bounded runtime diagnostic, not yet a renderer or disc scheduler.
type Result<T> = std::result::Result<T, Box<dyn std::error::Error + Send + Sync>>;
fn publish_wave(path: &std::path::Path, pcm: Vec<i16>) -> Result<()> {
    use std::io::Write;
    let wave = bof3_audio::codecs::Wave::new(2, 44100, pcm)?;
    let bytes = wave.to_bytes()?;
    let parent = path
        .parent()
        .filter(|p| !p.as_os_str().is_empty())
        .unwrap_or_else(|| std::path::Path::new("."));
    let temporary = parent.join(format!(".bof3-bank-probe-{}.wav.tmp", std::process::id()));
    let mut file = std::fs::OpenOptions::new()
        .write(true)
        .create_new(true)
        .open(&temporary)?;
    let result = (|| -> Result<()> {
        file.write_all(&bytes)?;
        file.sync_all()?;
        let restored = bof3_audio::codecs::Wave::from_bytes(&std::fs::read(&temporary)?)?;
        if restored != wave {
            return Err("diagnostic WAV did not verify".into());
        }
        std::fs::hard_link(&temporary, path)?;
        Ok(())
    })();
    drop(file);
    let cleanup = std::fs::remove_file(&temporary);
    result?;
    cleanup?;
    Ok(())
}

fn main() -> Result<()> {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    if !matches!(args.len(), 2 | 4 | 5) {
        return Err("usage: bank US_EXE BGM_EMI [SEQUENCE TICKS [WAV]]".into());
    }
    let playback = if args.len() >= 4 {
        let sequence: u32 = args[2].to_str().ok_or("invalid sequence")?.parse()?;
        let ticks: u32 = args[3].to_str().ok_or("invalid ticks")?.parse()?;
        Some((sequence, ticks))
    } else {
        None
    };
    let (mut report, pcm) = bof3_audio::examples::bank(
        std::fs::read(&args[0])?,
        std::fs::read(&args[1])?,
        playback,
        args.len() == 5,
    )?;
    if let Some(output) = args.get(4)
        && report["outcome"] == "complete"
        && let Err(error) = publish_wave(std::path::Path::new(output), pcm)
    {
        report["stage"] = "wav_publish".into();
        report["outcome"] = error.to_string().into();
    }
    println!("{}", serde_json::to_string_pretty(&report)?);
    Ok(())
}
