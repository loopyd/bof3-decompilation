use bof3_textures::{
    Error, Result,
    interchange::{Stage, read_member},
};
use std::{
    fs,
    path::{Path, PathBuf},
    process::Command,
};

/// Package authored build inputs. Archive publication never replaces a file.
pub fn source_package(root: &Path, destination: &Path) -> Result<usize> {
    let root = fs::canonicalize(root)?;
    let crate_root = root.join("tools/rust/bof3-textures");
    let stage = Stage::new(destination, &crate_root)?;
    if stage
        .destination()
        .starts_with(root.join("tools/rust/emi-ex"))
    {
        return Err(Error::Invalid(
            "source-package destination overlaps the EMI crate".into(),
        ));
    }
    let mut members = vec![
        PathBuf::from("config/original-us-disc.json"),
        PathBuf::from("tools/rust/bof3-disk/README.md"),
    ];
    let texture = Path::new("tools/rust/bof3-textures");
    let emi = Path::new("tools/rust/emi-ex");
    for root_path in [texture, emi] {
        for file in ["Cargo.toml", "Cargo.lock", "README.md"] {
            members.push(root_path.join(file));
        }
    }
    collect_rust(&root, &emi.join("src"), &mut members)?;
    for package in ["bof3-textures", "bof3-textures-cli", "bof3-textures-capi"] {
        let member = texture.join("crates").join(package);
        members.push(member.join("Cargo.toml"));
        collect_rust(&root, &member.join("src"), &mut members)?;
    }
    for file in [
        "LICENSE",
        "mise.toml",
        "rust-toolchain.toml",
        "crates/bof3-textures-capi/include/bof3textures.h",
        "crates/bof3-textures-capi/examples/roundtrip.c",
        "crates/bof3-textures-capi/examples/roundtrip.cpp",
        "crates/bof3-textures-capi/tests/buffers.c",
        "crates/bof3-textures-capi/tests/check.sh",
        "crates/bof3-textures-capi/README.md",
        "crates/bof3-textures/examples/roundtrip.rs",
        "docs/bank-image-edit.md",
        "docs/byte-ranges.md",
        "docs/catalog.md",
        "docs/composition.md",
        "docs/glyph-edit.md",
        "docs/graphics.md",
        "docs/palette-edit.md",
        "docs/reopen-edits.md",
        "docs/selection.md",
        "docs/source-paths.md",
        "docs/terrain-edit.md",
        "docs/targets.md",
        "docs/animation.md",
        "docs/animation-context.json",
    ] {
        members.push(texture.join(file));
    }
    members.sort();
    let content = stage.directory().join("content");
    fs::create_dir(&content)?;
    for member in &members {
        let bytes = read_member(&root, &member.to_string_lossy(), 16 * 1024 * 1024)?;
        let path = content.join("bof3-textures").join(member);
        if let Some(parent) = path.parent() {
            fs::create_dir_all(parent)?;
        }
        fs::write(path, bytes)?;
    }
    let archive = stage.directory().join("source.zip");
    let files: Vec<_> = members
        .iter()
        .map(|member| Path::new("bof3-textures").join(member))
        .collect();
    run_archive_tool(
        Command::new("zip")
            .args(["-X", "-q"])
            .arg(&archive)
            .args(&files)
            .current_dir(&content),
    )?;
    run_archive_tool(Command::new("unzip").args(["-t", "-qq"]).arg(&archive))?;
    stage.publish_file("source.zip")?;
    Ok(members.len())
}

fn run_archive_tool(command: &mut Command) -> Result<()> {
    let tool = command.get_program().to_string_lossy().into_owned();
    let output = command.output().map_err(|error| {
        std::io::Error::new(
            error.kind(),
            format!("source packaging requires {tool}: {error}"),
        )
    })?;
    if !output.status.success() {
        return Err(Error::Invalid(format!(
            "source packaging failed with {tool} ({}): {}",
            output.status,
            String::from_utf8_lossy(&output.stderr).trim()
        )));
    }
    Ok(())
}

fn collect_rust(root: &Path, relative: &Path, members: &mut Vec<PathBuf>) -> Result<()> {
    let path = root.join(relative);
    if fs::symlink_metadata(&path)?.file_type().is_symlink() {
        return Err(Error::Invalid(format!(
            "source input {} is a symlink",
            path.display()
        )));
    }
    for entry in fs::read_dir(path)? {
        let entry = entry?;
        let relative = relative.join(entry.file_name());
        let kind = entry.file_type()?;
        if kind.is_symlink() {
            return Err(Error::Invalid(format!(
                "source input {} is a symlink",
                relative.display()
            )));
        }
        if kind.is_dir() {
            collect_rust(root, &relative, members)?;
        }
        if kind.is_file()
            && relative
                .extension()
                .is_some_and(|extension| extension == "rs")
        {
            members.push(relative);
        }
    }
    Ok(())
}
