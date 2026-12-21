use std::io::ErrorKind;
use std::path::Path;

use bof3_textures::{
    Error, Result,
    interchange::{Stage, read_member},
    targets::{self, Archive, Request, Selector, Still, View, files::read_bounded},
};
use serde::Serialize;

use crate::arguments::{Format, ImageOptions};

const COMPANION: &str = "texture.bof3tex";

fn request(options: ImageOptions) -> Result<Request> {
    let (Some(target), Some(format)) = (options.target, options.image) else {
        return Err(Error::Invalid(
            "supply --target and --image together".into(),
        ));
    };
    let selector = Selector::parse(target, options.entry, options.offset, options.length)?;
    let view = match (format, options.context) {
        (Format::Png, None) => View::Png(Still::default()),
        (Format::Png, Some(path)) => View::Png(serde_json::from_slice(&read_bounded(
            &path,
            targets::MAX_REQUEST_BYTES as u64,
        )?)?),
        (Format::Apng, Some(path)) => View::Apng(serde_json::from_slice(&read_bounded(
            &path,
            targets::MAX_REQUEST_BYTES as u64,
        )?)?),
        (Format::Apng, None) => {
            return Err(Error::Invalid(
                "APNG requires --context <animation bindings JSON>".into(),
            ));
        }
    };
    Ok(Request { selector, view })
}

fn originals(input: &Path, request: &Request) -> Result<Vec<Archive>> {
    let names = request.source_names()?;
    let tree = input.is_dir();
    if !tree && names.len() > 1 {
        return Err(Error::MissingSource(format!(
            "supply an extracted root containing {}",
            names.join(", ")
        )));
    }
    let inventory = targets::inventory()?;
    names
        .into_iter()
        .map(|name| {
            let file = inventory
                .iter()
                .find(|file| file.path == name)
                .ok_or_else(|| {
                    Error::UnsupportedRelease(format!("unknown original US source {name}"))
                })?;
            let bytes = if tree {
                read_member(input, &file.path, file.size).map_err(|error| match error {
                    Error::Io(cause) if cause.kind() == ErrorKind::NotFound => {
                        Error::MissingSource(format!("missing original {}", file.path))
                    }
                    other => other,
                })?
            } else {
                read_bounded(input, file.size)?
            };
            Ok(Archive {
                name: file.path.clone(),
                bytes,
            })
        })
        .collect()
}

pub(crate) fn unpack(input: &Path, output: &Path, options: ImageOptions) -> Result<impl Serialize> {
    let stage = match options.context.as_deref() {
        Some(context) => Stage::with_inputs(output, &[input, context])?,
        None => Stage::new(output, input)?,
    };
    let request = request(options)?;
    let archives = originals(input, &request)?;
    let sources: Vec<_> = archives.iter().map(Archive::as_source).collect();
    let export = targets::export(&sources, &request)?;
    let image = format!("texture.{}", request.view.extension());
    stage.write(&image, &export.image)?;
    stage.write(COMPANION, &export.companion)?;
    stage.publish()?;
    Ok(serde_json::json!({
        "output": output.to_string_lossy(),
        "image": image,
        "companion": COMPANION,
        "target": export.resolved,
    }))
}

pub(crate) fn pack(companion: &Path, image: &Path, output: &Path) -> Result<impl Serialize> {
    let stage = Stage::with_inputs(output, &[companion, image])?;
    if companion.is_dir() {
        return Err(Error::Invalid(
            "--image requires a .bof3tex companion as INPUT".into(),
        ));
    }
    let image = read_bounded(image, targets::MAX_IMAGE_BYTES as u64)?;
    let companion = read_bounded(companion, targets::MAX_COMPANION_BYTES as u64)?;
    let archives = targets::repack(&image, &companion)?;
    let sources: Vec<_> = archives.iter().map(Archive::as_source).collect();
    let report = targets::verify(&image, &companion, &sources)?;
    for archive in &archives {
        stage.write(&archive.name, &archive.bytes)?;
    }
    stage.publish()?;
    Ok(report)
}
