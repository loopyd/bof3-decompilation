use super::{
    Cli, archive_label, executable_selection, invalid, parse_selection, read, resolve_class,
};
use crate::{corpus::validate_export, logging, publication};
use bof3_text::{
    Error, Result,
    catalog::{self, Layout, Selector, Source},
    interchange::{self, DocumentInfo},
};
use log::info;
use serde_json::json;
use std::path::Path;

/// A `--latch ENTRY:OFFSET+LENGTH` selector.
fn parse_latch(spec: &str) -> Result<(usize, interchange::Extent)> {
    let (entry, rest) = spec
        .split_once(':')
        .ok_or_else(|| Error::invalid(format!("latch {spec:?} must be ENTRY:OFFSET+LENGTH")))?;
    let (offset, length) = rest
        .split_once('+')
        .ok_or_else(|| Error::invalid(format!("latch {spec:?} must be ENTRY:OFFSET+LENGTH")))?;
    let number = |text: &str, what: &str| -> Result<usize> {
        let value = text.trim();
        let parsed = match value.strip_prefix("0x") {
            Some(hex) => usize::from_str_radix(hex, 16),
            None => value.parse::<usize>(),
        };
        parsed.map_err(|_| Error::invalid(format!("latch {what} {value:?} is not a number")))
    };
    Ok((
        number(entry, "entry")?,
        interchange::Extent {
            offset: number(offset, "offset")?,
            length: number(length, "length")?,
        },
    ))
}

fn row_key(layout: Layout) -> &'static str {
    if matches!(layout, Layout::MonsterNames | Layout::RecordNames) {
        "names"
    } else {
        "strings"
    }
}

pub(super) fn run_extract(
    cli: &Cli,
    archive: &Path,
    output: &Path,
    entry_spec: &str,
    class_filter: Option<&str>,
    latch: Option<&str>,
    layout: Option<&str>,
) -> Result<()> {
    let data = read(archive, "archive")?;
    let label = archive_label(archive);
    let source = Source::new(&label, &data)?;
    let class = resolve_class(class_filter)?;
    if source.is_executable() {
        executable_selection(entry_spec, class_filter, latch)?;
    }
    if let Some(spec) = latch {
        let (entry, extent) = parse_latch(spec)?;
        if layout.is_some()
            || class.is_some_and(|class| Layout::from(class) != Layout::Heuristic)
            || (entry_spec != "all" && parse_selection(entry_spec)? != [entry])
        {
            return invalid("latch extent disagrees with requested entry or class");
        }
        let body = interchange::export_latch(source, entry, extent)?;
        publication::file(output, &body, |bytes| validate_export(source, bytes))?;
        let document = interchange::inspect(&body, false)?;
        info!(
            "latched {} ({} bytes) -> {}",
            document.source,
            extent.length,
            output.display()
        );
        if !cli.json {
            println!(
                "{} raw-text instance {} ({} byte(s)) -> {}",
                logging::success("extracted"),
                document.source,
                extent.length,
                output.display()
            );
        }
        return Ok(());
    }
    let entries = parse_selection(entry_spec)?;
    let selection = match layout {
        Some("inline") => {
            if entries.len() != 1 || class.is_some() {
                return invalid("inline layout requires one entry index and no class selector");
            }
            Some(Layout::Inline)
        }
        Some("record-names") => {
            if !(entries.is_empty() || entries == [0]) || class.is_some() {
                return invalid("record names use entry 0 and no class or latch selector");
            }
            Some(Layout::RecordNames)
        }
        Some(_) => return invalid("unknown extraction layout"),
        None if source.is_executable() => Some(Layout::ExecutableAscii),
        None => None,
    };
    let selections = if selection.is_some() || entries.len() == 1 {
        let selector = Selector {
            entry: entries.first().copied(),
            layout: selection.or_else(|| class.map(Layout::from)),
            ..Default::default()
        };
        vec![catalog::select(&[source], &selector)?]
    } else {
        if layout.is_none()
            && catalog::layouts(source)?
                .iter()
                .any(|entry| entry.layout() == Layout::RecordNames)
        {
            return invalid(
                "entry 0 contains record names and inline labels; select --layout record-names or --layout inline",
            );
        }
        catalog::matching(source, &entries, class, true)?
    };
    let mut staged = if selections.len() > 1 {
        Some(publication::Directory::new(output)?)
    } else {
        None
    };
    let mut notices = Vec::new();
    for selection in selections {
        let body = interchange::export(&selection)?;
        let destination = if let Some(group) = &mut staged {
            let entry = selection
                .entry()
                .ok_or_else(|| Error::invalid("missing entry in batch export".into()))?;
            let member = format!("{entry}.json");
            group.member(Path::new(&member), &body, |bytes| {
                validate_export(source, bytes)
            })?;
            output.join(member)
        } else {
            publication::file(output, &body, |bytes| validate_export(source, bytes))?;
            output.to_owned()
        };
        let document = interchange::inspect(&body, false)?;
        if selection.layout().bank_class().is_some() {
            if !cli.json {
                notices.push(format!(
                    "{} {} ({} bank(s), {} rows, {} used) -> {}",
                    logging::success("extracted"),
                    document.source,
                    document.banks.len(),
                    document.rows,
                    document.used,
                    destination.display()
                ));
            }
        } else {
            let kind = match selection.layout() {
                Layout::Inline => "inline strings",
                Layout::ExecutableAscii => "executable ASCII allocations",
                Layout::MonsterNames => "monster names",
                Layout::RecordNames => "record names",
                _ => return invalid("unrecognized literal layout"),
            };
            notices.push(format!(
                "extracted {} {kind} -> {}",
                document.rows,
                destination.display()
            ));
        }
    }
    if let Some(group) = staged {
        group.publish()?;
    }
    for line in notices {
        println!("{line}");
    }
    Ok(())
}

pub(super) fn run_validate(cli: &Cli, path: &Path, commands: bool) -> Result<()> {
    let bytes = read(path, "document")?;
    let document = interchange::inspect(&bytes, commands)?;
    if document.banks.is_empty() {
        let usage = if document.glyphs == 0 {
            json!([])
        } else {
            json!([{"command":"glyph","count":document.glyphs}])
        };
        println!(
            "{}",
            json!({"document":path,"schema":document.schema,(row_key(document.layout)):document.rows,"commands":usage})
        );
        return Ok(());
    }
    let summaries = &document.summaries;
    if cli.json {
        let value = serde_json::json!({
            "document": archive_label(path),
            "source": document.source.to_string(),
            "class": document.layout.class(),
            "fingerprint": document.fingerprint,
            "banks": document.banks,
            "rows": document.rows,
            "used": document.used,
            "summaries": summaries,
        });
        println!(
            "{}",
            serde_json::to_string_pretty(&value)
                .map_err(|error| Error::invalid(error.to_string()))?
        );
        return Ok(());
    }
    println!(
        "{} {}: {} bank(s), {} rows, {} non-empty, from {}",
        logging::success("ok"),
        path.display(),
        document.banks.len(),
        document.rows,
        document.used,
        document.source
    );
    for summary in summaries {
        println!("{summary}");
    }
    Ok(())
}

fn check_selector(
    document: &DocumentInfo,
    entry_spec: &str,
    class_filter: Option<&str>,
    latch: Option<&str>,
) -> Result<()> {
    if document.layout == Layout::ExecutableAscii {
        return executable_selection(entry_spec, class_filter, latch);
    }
    let entries = parse_selection(entry_spec)?;
    if !entries.is_empty() && (entries.len() != 1 || entries.first().copied() != document.entry) {
        return invalid("document source does not match requested entry");
    }
    if let Some(class) = resolve_class(class_filter)?
        && document.layout != Layout::from(class)
    {
        return invalid("document source does not match requested class");
    }
    if let Some(spec) = latch {
        let (entry, extent) = parse_latch(spec)?;
        if document.entry != Some(entry) || document.latch != Some(extent) {
            return invalid("requested latch extent does not match the document");
        }
    }
    Ok(())
}

pub(super) fn run_pack(
    cli: &Cli,
    original: &Path,
    text_path: &Path,
    output: &Path,
    entry_spec: &str,
    class_filter: Option<&str>,
    latch: Option<&str>,
) -> Result<()> {
    if output == original {
        return invalid("pack refuses to overwrite the original archive");
    }
    let data = read(original, "archive")?;
    let label = archive_label(original);
    let source = Source::new(&label, &data)?;
    let mut documents = Vec::new();
    let mut areas = Vec::new();
    let mut single = None;
    if text_path.is_dir() {
        if latch.is_some() {
            return invalid("raw text requires one document");
        }
        let selected = catalog::matching(
            source,
            &parse_selection(entry_spec)?,
            resolve_class(class_filter)?,
            true,
        )?;
        for selection in selected {
            let entry = selection
                .entry()
                .ok_or_else(|| Error::invalid("batch repack requires a bank entry".into()))?;
            let path = text_path.join(format!("{entry}.json"));
            let body = read(&path, "document")?;
            let info = interchange::inspect(&body, false)?;
            if info.layout != selection.layout() || info.entry != Some(entry) {
                return invalid(format!(
                    "{}: document source does not match selected archive entry",
                    path.display()
                ));
            }
            areas.push(info.source);
            documents.push(body);
        }
    } else {
        let body = read(text_path, "document")?;
        let info = interchange::inspect(&body, false)?;
        check_selector(&info, entry_spec, class_filter, latch)?;
        areas.push(info.source.clone());
        documents.push(body);
        single = Some(info);
    }
    let borrowed = documents.iter().map(Vec::as_slice).collect::<Vec<_>>();
    let packed = interchange::repack_all(source, &borrowed)?;
    publication::file(output, &packed, |staged| {
        if interchange::repack_all(source, &borrowed)? != staged {
            return invalid("staged bytes did not verify");
        }
        Ok(())
    })?;
    if let Some(document) = single {
        if let Some(extent) = document.latch {
            info!("patched {} ({} byte(s))", document.source, extent.length);
            if cli.json {
                println!(
                    "{}",
                    serde_json::to_string_pretty(&serde_json::json!({
                        "source": document.source.to_string(),
                        "extent": {"offset": extent.offset, "length": extent.length},
                        "output": archive_label(output),
                        "bytes": packed.len(),
                    }))
                    .map_err(|error| Error::invalid(error.to_string()))?
                );
            } else {
                println!(
                    "{} raw-text instance {} -> {} ({} bytes, unchanged size)",
                    logging::success("packed"),
                    document.source,
                    output.display(),
                    packed.len()
                );
            }
            return Ok(());
        }
        if document.banks.is_empty() {
            println!(
                "{}",
                json!({"output":output,"bytes":packed.len(),(row_key(document.layout)):document.rows})
            );
            return Ok(());
        }
    }
    if cli.json {
        println!(
            "{}",
            serde_json::to_string_pretty(&serde_json::json!({
                "sources": areas,
                "output": archive_label(output),
                "bytes": packed.len(),
            }))
            .map_err(|error| Error::invalid(error.to_string()))?
        );
    } else {
        println!(
            "{} {} -> {} ({} bytes, unchanged size)",
            logging::success("packed"),
            areas.join(", "),
            output.display(),
            packed.len()
        );
    }
    Ok(())
}
