//! Build the C89 player with the canonical repository compiler and original US runtime.
mod graphics;
mod vocal;
use crate::{
    Result,
    cli::value,
    inputs,
    publication::{self, Publication},
};
use bof3_audio::{
    development::{self, Player},
    interchange::{Delivery, Member},
};
use std::{ffi::OsString, fs, path::PathBuf, process::Command};

pub const HELP: &str = "
  Development compiler (uses the original US runtime):
  compile --mode music --archive EMI --executable PSX_EXE --sequence INDEX
    --output NEW_DIR [--layout 0|1|2] [--repo-root REPOSITORY] [--disc-root ROOT] [--json]
  compile --mode sfx --archive EMI [--archive EMI ...] --executable PSX_EXE
    --output NEW_DIR [--layout 0|1|2] [--repo-root REPOSITORY] [--disc-root ROOT] [--json]
  compile --mode vocal --disc CUE --executable PSX_EXE
    --output NEW_DIR [--repo-root REPOSITORY] [--disc-root ROOT] [--json]
  SFX mode loads banks without a SEP. Left/Right switches banks, Up/Down selects
  physical samples, Cross plays a uniquely bound SDK tone, and Square halts.
  Missing or ambiguous tone and cue bindings remain unresolved.
  Vocal mode plays the qualified Japanese XA cue 0x2000 from the original US disc.
  Mount the qualified CUE during playback. Cross plays or retriggers, Circle
  stops, and Square toggles repeat. --disc-root supplies graphics assets.
  Build player.exe with canonical GCC 2.7.2. Output includes the rebuildable C89
  project and supplied runtime/song bytes. The US runtime is retained in full.
  Up/Down select tracks, Cross toggles play/pause, and Square restarts. Left/Right
  seek backward/forward five seconds with muted playback up to the destination.
  L1 toggles controls help. BIOS is supplied by the console or emulator.
";

pub fn run(mut args: impl Iterator<Item = OsString>) -> Result<u8> {
    let (mut mode, mut executable, mut output) = (None, None, None);
    let mut archive_paths = Vec::new();
    let (mut sequence, mut layout, mut root, mut disc) = (None, None, None, None);
    let mut cue_sheet = None;
    let mut json = false;
    while let Some(arg) = args.next() {
        let flag = arg.to_str().ok_or("compile option must be UTF-8")?;
        match arg.to_str() {
            Some("--mode") if mode.is_none() => mode = Some(value(&mut args, flag)?),
            Some("--archive") => archive_paths.push(PathBuf::from(value(&mut args, flag)?)),
            Some("--executable") if executable.is_none() => {
                executable = Some(PathBuf::from(value(&mut args, flag)?))
            }
            Some("--output") if output.is_none() => {
                output = Some(PathBuf::from(value(&mut args, flag)?))
            }
            Some("--sequence") if sequence.is_none() => {
                sequence = Some(
                    value(&mut args, flag)?
                        .to_str()
                        .ok_or("invalid sequence")?
                        .parse::<usize>()?,
                )
            }
            Some("--layout") if layout.is_none() => {
                layout = Some(
                    value(&mut args, flag)?
                        .to_str()
                        .ok_or("invalid layout")?
                        .parse::<u8>()?,
                )
            }
            Some("--disc-root") if disc.is_none() => {
                disc = Some(PathBuf::from(value(&mut args, flag)?))
            }
            Some("--disc") if cue_sheet.is_none() => {
                cue_sheet = Some(PathBuf::from(value(&mut args, flag)?))
            }
            Some("--repo-root") if root.is_none() => {
                root = Some(PathBuf::from(value(&mut args, flag)?))
            }
            Some("--json") if !json => json = true,
            _ => return Err(format!("unknown or repeated compile option {arg:?}").into()),
        }
    }
    let mode = match mode.as_deref().and_then(|value| value.to_str()) {
        Some(mode @ ("music" | "sfx" | "vocal")) => mode,
        _ => return Err("compile requires --mode music, sfx or vocal".into()),
    };
    let music = mode == "music";
    if mode == "vocal" {
        if cue_sheet.is_none()
            || !archive_paths.is_empty()
            || sequence.is_some()
            || layout.is_some()
        {
            return Err(
                "compile vocal requires --disc CUE and rejects --archive, --sequence and --layout"
                    .into(),
            );
        }
    } else {
        if cue_sheet.is_some() {
            return Err("compile --disc is for vocal mode; use --disc-root for graphics".into());
        }
        if archive_paths.is_empty() || (music && archive_paths.len() != 1) {
            return Err("compile requires one music archive or one or more SFX archives".into());
        }
    }
    let sequence = if music {
        sequence.ok_or("compile music requires --sequence INDEX")?
    } else {
        if sequence.is_some() {
            return Err("compile SFX does not accept --sequence".into());
        }
        0
    };
    let output = output.ok_or("compile requires --output NEW_DIR")?;
    publication::require_absent(&output)?;
    let executable = executable.ok_or("compile requires --executable")?;
    let graphics = graphics::prepare(&disc.unwrap_or_else(|| {
        executable
            .parent()
            .unwrap_or(std::path::Path::new("."))
            .to_path_buf()
    }))?;
    let archive = |path: &PathBuf| -> Result<Member> {
        Ok(Member {
            name: source_name(path)?,
            bytes: inputs::read(path)?,
        })
    };
    let player = if let Some(cue) = cue_sheet {
        vocal::prepare(&cue)?
    } else if music {
        Player::Music {
            archive: archive(&archive_paths[0])?,
            sequence,
            layout,
        }
    } else {
        Player::Effects {
            archives: archive_paths.iter().map(archive).collect::<Result<_>>()?,
            layout,
        }
    };
    let Delivery { files, mut report } =
        development::prepare_player(inputs::read(&executable)?, player)?;
    let root = fs::canonicalize(
        root.unwrap_or_else(|| PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../../../..")),
    )?;
    let compiler = root.join("toolchains/gcc-2.7.2-psx/gcc");
    let version = Command::new(&compiler).arg("--version").output()?;
    if !version.status.success()
        || String::from_utf8_lossy(&version.stdout).lines().next() != Some("2.7.2")
    {
        return Err("compile requires the canonical GCC 2.7.2 PSX toolchain".into());
    }
    let transaction = Publication::new(&output)?;
    let path = &transaction.staging;
    for (name, bytes) in [
        (
            "player.c",
            include_bytes!("../../../../player/player.c").as_slice(),
        ),
        (
            "psx.h",
            include_bytes!("../../../../player/psx.h").as_slice(),
        ),
        (
            "audio.c",
            include_bytes!("../../../../player/audio.c").as_slice(),
        ),
        (
            "audio.h",
            include_bytes!("../../../../player/audio.h").as_slice(),
        ),
        (
            "bank.c",
            include_bytes!("../../../../player/bank.c").as_slice(),
        ),
        (
            "bank.h",
            include_bytes!("../../../../player/bank.h").as_slice(),
        ),
        (
            "sfx.c",
            include_bytes!("../../../../player/sfx.c").as_slice(),
        ),
        (
            "sfx.h",
            include_bytes!("../../../../player/sfx.h").as_slice(),
        ),
        (
            "vocal.c",
            include_bytes!("../../../../player/vocal.c").as_slice(),
        ),
        (
            "vocal.h",
            include_bytes!("../../../../player/vocal.h").as_slice(),
        ),
        (
            "controls.c",
            include_bytes!("../../../../player/controls.c").as_slice(),
        ),
        (
            "controls.h",
            include_bytes!("../../../../player/controls.h").as_slice(),
        ),
        (
            "graphics.c",
            include_bytes!("../../../../player/graphics.c").as_slice(),
        ),
        (
            "graphics.h",
            include_bytes!("../../../../player/graphics.h").as_slice(),
        ),
        (
            "hud.c",
            include_bytes!("../../../../player/hud.c").as_slice(),
        ),
        (
            "hud.h",
            include_bytes!("../../../../player/hud.h").as_slice(),
        ),
        (
            "start.s",
            include_bytes!("../../../../player/start.s").as_slice(),
        ),
        (
            "assets.s",
            include_bytes!("../../../../player/assets.s").as_slice(),
        ),
        (
            "player.ld",
            include_bytes!("../../../../player/player.ld").as_slice(),
        ),
        (
            "Makefile",
            include_bytes!("../../../../player/Makefile").as_slice(),
        ),
        (
            "README.md",
            include_bytes!("../../../../player/README.md").as_slice(),
        ),
        ("font.bin", graphics.font.as_slice()),
        ("palette.bin", graphics.palette.as_slice()),
        ("logo.bin", graphics.logo.as_slice()),
    ] {
        publication::write_new(&path.join(name), bytes)?;
    }
    for file in files {
        publication::write_new(&path.join(file.name), &file.bytes)?;
    }
    let build = Command::new("make")
        .current_dir(path)
        .arg(format!("REPO={}", root.display()))
        .arg("all")
        .output()?;
    if !build.status.success() {
        return Err(format!(
            "player build failed:\n{}{}",
            String::from_utf8_lossy(&build.stdout),
            String::from_utf8_lossy(&build.stderr)
        )
        .into());
    }
    publication::write_new(
        &path.join("build.log"),
        &[build.stdout.as_slice(), build.stderr.as_slice()].concat(),
    )?;
    let executable_sha256 = development::validate_player(inputs::read(&path.join("player.exe"))?)?;
    report["graphics"] = graphics.identity;
    report["executable_sha256"] = serde_json::Value::String(executable_sha256);
    publication::write_new(
        &path.join("player.json"),
        serde_json::to_string_pretty(&report)?.as_bytes(),
    )?;
    transaction.publish()?;
    if json {
        println!("{}", serde_json::to_string_pretty(&report)?);
    } else {
        println!("{}", output.join("player.exe").display());
    }
    Ok(0)
}

fn source_name(path: &std::path::Path) -> Result<String> {
    let name = path
        .file_name()
        .and_then(|name| name.to_str())
        .ok_or("archive filename must be UTF-8")?;
    if name.is_empty()
        || name.len() > 36
        || !name
            .bytes()
            .all(|b| b.is_ascii_alphanumeric() || b" ._-".contains(&b))
    {
        return Err(
            "archive filename must contain 1..36 ASCII letters, digits, spaces, '.', '_' or '-'"
                .into(),
        );
    }
    Ok(name.to_owned())
}
