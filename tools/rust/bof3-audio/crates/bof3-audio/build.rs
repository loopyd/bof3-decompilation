#![forbid(unsafe_code)]

#[path = "src/machine/driver/artifact.rs"]
pub mod artifact;
#[path = "src/digest.rs"]
mod digest;

use std::{env, fs, path::Path, process::Command};

type Result<T> = std::result::Result<T, Box<dyn std::error::Error + Send + Sync>>;

fn track_tool(tool: &str) -> Result<()> {
    let path = if Path::new(tool).components().count() > 1 {
        Path::new("../../driver").join(tool)
    } else {
        env::split_paths(&env::var_os("PATH").unwrap_or_default())
            .map(|directory| directory.join(tool))
            .find(|candidate| candidate.is_file())
            .ok_or_else(|| format!("missing audio driver tool {tool}"))?
    };
    println!("cargo::rerun-if-changed={}", path.display());
    Ok(())
}

fn main() -> Result<()> {
    for input in [
        "build.rs",
        "src/digest.rs",
        "src/machine/driver/artifact.rs",
        "../../driver/Makefile",
        "../../driver/audio",
        "../../driver/kernel",
    ] {
        println!("cargo::rerun-if-changed={input}");
    }
    for name in ["PATH", "CROSS_COMPILE", "AS", "LD", "NM", "OBJCOPY"] {
        println!("cargo::rerun-if-env-changed={name}");
    }
    track_tool("make")?;
    track_tool("sha256sum")?;
    let out = env::var("OUT_DIR")?;
    let mut make = Command::new("make");
    make.current_dir("../../driver")
        .args(["--always-make", "--silent", "bof3-audio-driver"])
        .arg(format!("OUT={out}"));
    let prefix = env::var("CROSS_COMPILE")
        .unwrap_or_else(|_| "../../../../toolchains/psyqo/bin/mipsel-none-elf-".to_owned());
    for tool in ["as", "ld", "nm", "objcopy"] {
        let name = tool.to_ascii_uppercase();
        let path = env::var(&name).unwrap_or_else(|_| format!("{prefix}{tool}"));
        track_tool(&path)?;
        make.arg(format!("{name}={path}"));
    }
    let status = make.status()?;
    if !status.success() {
        return Err(format!("bof3-audio-driver build failed ({status})").into());
    }
    let out = Path::new(&out);
    artifact::Image::parse(
        fs::read(out.join("kernel.bin"))?,
        &fs::read_to_string(out.join("kernel.sym"))?,
        &fs::read_to_string(out.join("kernel.json"))?,
    )?;
    Ok(())
}
