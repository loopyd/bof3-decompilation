use super::{Cli, invalid, read};
use crate::{inputs, publication, storage};
use bof3_text::{
    Error, Result,
    catalog::{Source, TextClass},
    discovery::{self, judge_text},
    sha256_hex,
};
use log::info;
use std::path::{Path, PathBuf};

pub(super) fn run_prepare(cli: &Cli, root: &Path, targets: &Path, out_dir: &Path) -> Result<()> {
    if cli.no_payloads
        || cli.no_readable
        || cli.no_vocabulary
        || cli.payloads != Path::new("out/text-payloads/inventory.json")
        || cli.vocabulary != Path::new("out/text-vocabulary/vocabulary.json")
    {
        return invalid(
            "prepare uses all filters and its --out-dir artifact paths; use search or build-index for filter comparisons",
        );
    }
    let root = anchored(root);
    let archives = inputs::archives(&root)?;
    if archives.is_empty() {
        return invalid(
            "no extracted EMI archives found; supply --root with the extracted US corpus",
        );
    }
    // Derive vocabulary only from structurally verified bank rows. No heuristic
    // scan or existing generated vocabulary/index participates in this bootstrap.
    let mut readings = Vec::new();
    for archive in &archives {
        let data = read(archive, "archive")?;
        readings.extend(discovery::verified_readings(Source::new(
            &archive.to_string_lossy(),
            &data,
        )?)?);
    }
    let vocabulary_path = out_dir.join("text-vocabulary/vocabulary.json");
    write_vocabulary(
        readings.iter().map(String::as_str),
        &root,
        &vocabulary_path,
        false,
    )?;
    let payload_path = out_dir.join("text-payloads/inventory.json");
    if !payload_path.try_exists()? {
        publication::file(&payload_path, bof3_text::coverage::POLICY, |bytes| {
            discovery::KnownPayload::parse(bytes).map(drop)
        })?;
    }
    let windows_path = out_dir.join("text-windows/registry.json");
    run_windows(&root, targets, &windows_path, &payload_path, false, true)?;
    let vocabulary = vocabulary(&vocabulary_path, false)?;
    let payloads = known_payloads(&payload_path, false)?;
    let windows = window_index(&windows_path, false)?;
    let index_path = out_dir.join("text-index/index.json");
    let corpus = inputs::Corpus::load(&root)?;
    let filters = discovery::compose(&windows, &payloads, &vocabulary, discovery::Readability::On);
    let (index, regenerated) =
        storage::fresh_index(&index_path, &root, &corpus.sources()?, &filters)?;
    if !index.skipped.is_empty() {
        return invalid(format!(
            "text preparation skipped subfiles: {}",
            index.skipped.join("; ")
        ));
    }
    if cli.json {
        println!(
            "{}",
            serde_json::json!({
                "root": root, "index": index_path, "windows": windows_path,
                "payloads": payload_path, "vocabulary": vocabulary_path,
                "archives": index.inputs.archives, "executables": index.inputs.executables, "instances": index.instance_count(),
                "regenerated": regenerated,
            })
        );
    } else {
        println!(
            "prepared {}: {} instance(s) over {} archive(s)",
            index_path.display(),
            index.instance_count(),
            index.inputs.archives
        );
    }
    Ok(())
}

pub(super) fn run_vocabulary(index_path: &Path, out: &Path) -> Result<()> {
    let index = storage::load(index_path)?;
    write_vocabulary(
        index
            .instances
            .iter()
            .filter(|instance| matches!(instance.class, TextClass::Dialogue | TextClass::Battle))
            .map(|instance| instance.reading.as_str()),
        index_path,
        out,
        true,
    )
}

fn write_vocabulary<'a>(
    readings: impl IntoIterator<Item = &'a str>,
    source: &Path,
    out: &Path,
    report: bool,
) -> Result<()> {
    let (verified, words) = discovery::vocabulary_words(readings);
    if verified == 0 {
        return Err(Error::invalid(format!(
            "{}: no verified rows to derive a vocabulary from; build the index first",
            source.display()
        )));
    }
    if words.is_empty() {
        return Err(Error::invalid(format!(
            "{}: the verified rows yielded no words; refusing an empty vocabulary",
            source.display()
        )));
    }
    // Written in the shape the artifact already had (one-space indent, keys in order), so the file stays
    // byte-identical and the rule's attestations cannot shift underneath it.
    let mut text = String::from("{\n \"schema\": \"bof3.text-vocabulary/v1\",\n \"sources\": {\n");
    text.push_str(&format!("  \"bank_words\": {},\n", words.len()));
    text.push_str("  \"document_words_only\": 0,\n  \"documents\": 0,\n");
    text.push_str(&format!(
        "  \"verified_instances\": {verified}\n }},\n \"words\": [\n"
    ));
    let last = words.len() - 1;
    for (position, word) in words.iter().enumerate() {
        let comma = if position == last { "" } else { "," };
        text.push_str(&format!("  \"{word}\"{comma}\n"));
    }
    text.push_str(" ]\n}\n");
    publication::cache(out, text.as_bytes(), |bytes| {
        discovery::Vocabulary::parse(bytes).map(drop)
    })?;
    info!(
        "{}: {} word(s) from {verified} verified row(s)",
        out.display(),
        words.len()
    );
    if !report {
        return Ok(());
    }
    let shown = out
        .strip_prefix(repository_root())
        .map(|path| path.to_path_buf())
        .unwrap_or_else(|_| out.to_path_buf());
    // The sentence the pre-port builder printed, word for word, including its two zeroes: the builder
    // never scanned documentation, and the artifact's sources block records that choice.
    println!(
        "{}: {} word(s) ({} from {verified} verified instances, 0 only from 0 documents)",
        shown.display(),
        words.len(),
        words.len()
    );
    Ok(())
}

/// Report the readability verdict for text, or for every verified row when none is given.
pub(super) fn run_readability(cli: &Cli, text: &[String], index_path: &Path) -> Result<()> {
    let vocabulary = vocabulary(&cli.vocabulary, cli.no_vocabulary)?;
    let mut rows: Vec<(String, discovery::Verdict)> = Vec::new();
    if text.is_empty() {
        let index = storage::load(index_path)?;
        if index.instances.is_empty() {
            return Err(Error::invalid(format!(
                "{}: no instances to judge",
                index_path.display()
            )));
        }
        for instance in &index.instances {
            if !matches!(instance.class, TextClass::Dialogue | TextClass::Battle) {
                continue;
            }
            rows.push((
                instance.reading.clone(),
                judge_text(&instance.reading, &vocabulary),
            ));
        }
        if rows.is_empty() {
            return Err(Error::invalid(format!(
                "{}: no verified rows to judge",
                index_path.display()
            )));
        }
    } else {
        for line in text {
            rows.push((line.clone(), judge_text(line, &vocabulary)));
        }
    }
    let shaped = rows.iter().filter(|(_, verdict)| verdict.shaped).count();
    let readable = rows.iter().filter(|(_, verdict)| verdict.readable).count();
    let attested = rows.iter().filter(|(_, verdict)| verdict.attested).count();
    let failures: Vec<serde_json::Value> = rows
        .iter()
        .filter(|(_, verdict)| !verdict.readable)
        .take(20)
        .map(|(text, verdict)| {
            serde_json::json!({
                "text": text.chars().take(60).collect::<String>(),
                "shaped": verdict.shaped,
                "attested": verdict.attested,
            })
        })
        .collect();
    info!(
        "{} row(s) judged: {shaped} shaped, {readable} readable, {attested} attested",
        rows.len()
    );
    println!(
        "{}",
        serde_json::to_string_pretty(&serde_json::json!({
            "rows": rows.len(),
            "shaped": shaped,
            "readable": readable,
            "attested": attested,
            "unshaped": rows.len() - shaped,
            "unattested": shaped - readable,
            "failures": failures,
        }))
        .map_err(|error| Error::invalid(error.to_string()))?
    );
    Ok(())
}

/// The `sha256:` digest of a file, the form the registry's owner records use.
fn sha256_of(path: &Path) -> Result<String> {
    let bytes = std::fs::read(path)
        .map_err(|error| Error::invalid(format!("{}: {error}", path.display())))?;
    Ok(format!("sha256:{}", sha256_hex(&bytes)))
}

/// The repository root, found the way artifacts are anchored: by walking up from the working directory
/// to the ancestor that holds both the build output and the crate.
fn repository_root() -> std::path::PathBuf {
    let Ok(cwd) = std::env::current_dir() else {
        return std::path::PathBuf::from(".");
    };
    for ancestor in cwd.ancestors().take(9) {
        if ancestor.join("out").is_dir() && ancestor.join("tools/rust/bof3-text").is_dir() {
            return ancestor.to_path_buf();
        }
    }
    cwd
}

/// The `(offset, kind, name)` triples of one splat file.
///
/// A splat entry is the line `- - <offset>`; the lines beneath it name the kind and the symbol.
fn splat_segments(splat: &Path) -> Vec<(usize, String, String)> {
    let Ok(text) = std::fs::read_to_string(splat) else {
        return Vec::new();
    };
    let mut segments: Vec<(usize, String, String)> = Vec::new();
    let mut current: Option<usize> = None;
    let mut body: Vec<String> = Vec::new();
    let flush = |current: &Option<usize>,
                 body: &Vec<String>,
                 segments: &mut Vec<(usize, String, String)>| {
        if let Some(offset) = current {
            segments.push((
                *offset,
                body.first().cloned().unwrap_or_default(),
                body.get(1).cloned().unwrap_or_default(),
            ));
        }
    };
    for line in text.lines() {
        let trimmed = line.trim_start();
        if let Some(rest) = trimmed.strip_prefix("- - ")
            && let Ok(offset) = rest.trim().parse::<usize>()
        {
            flush(&current, &body, &mut segments);
            current = Some(offset);
            body.clear();
            continue;
        }

        if current.is_some()
            && let Some(value) = trimmed.strip_prefix("- ")
        {
            let value = value
                .trim()
                .trim_matches(|character| character == '\'' || character == '"');
            if !value.is_empty() {
                body.push(value.to_string());
            }
        }
    }
    flush(&current, &body, &mut segments);
    segments
}

/// The `(archive, entry, load_address)` a target manifest names.
fn target_facts(target: &Path) -> Result<(String, usize, u64)> {
    let path = target.join("target.toml");
    let text = std::fs::read_to_string(&path)
        .map_err(|error| Error::invalid(format!("{}: {error}", path.display())))?;
    let mut disc: Option<String> = None;
    let mut load: Option<u64> = None;
    for line in text.lines() {
        // A multi-member manifest declares its own archive first and its member tables after it,
        // and member tables carry their own unindented `disc_id`/`load_address` lines. The first
        // well-formed match is therefore this target's identity; later ones belong to members.
        if disc.is_none()
            && let Some(rest) = line.strip_prefix("disc_id")
            && let Some(value) = rest.trim().strip_prefix('=')
        {
            disc = Some(value.trim().trim_matches('"').to_string());
        }

        if load.is_none()
            && let Some(rest) = line.strip_prefix("load_address")
            && let Some(value) = rest.trim().strip_prefix('=')
        {
            let value = value.trim();
            let hex = value
                .strip_prefix("0x")
                .or_else(|| value.strip_prefix("0X"));
            load = hex.and_then(|hex| u64::from_str_radix(hex, 16).ok());
        }
    }
    let (Some(identity), Some(load)) = (disc, load) else {
        return Err(Error::invalid(format!(
            "{}: no disc_id or load_address",
            path.display()
        )));
    };
    let identity = identity
        .strip_prefix("BIN/")
        .unwrap_or(&identity)
        .to_string();
    let (archive, entry) = identity.rsplit_once('#').unwrap_or((identity.as_str(), ""));
    if archive.is_empty() || entry.is_empty() || !entry.chars().all(|c| c.is_ascii_digit()) {
        return Err(Error::invalid(format!(
            "{}: disc_id is not `BIN/PATH.EMI#N`",
            path.display()
        )));
    }
    Ok((archive.to_string(), entry.parse().unwrap_or(0), load))
}

/// The reviewed `textbin` ranges, each bounded by the entry after it and naming its record.
///
/// A reviewed range must also name the runtime address its own offset and load address imply, so a
/// record that drifts from its address fails rather than registering a wrong window.
fn reviewed_windows(repo: &Path, targets: &Path) -> Result<Vec<serde_json::Value>> {
    let mut splats: Vec<std::path::PathBuf> = Vec::new();
    let mut pending = vec![targets.to_path_buf()];
    while let Some(directory) = pending.pop() {
        let entries = std::fs::read_dir(&directory)
            .map_err(|error| Error::invalid(format!("{}: {error}", directory.display())))?;
        for entry in entries {
            let path = entry
                .map_err(|error| Error::invalid(error.to_string()))?
                .path();
            if path.is_dir() {
                pending.push(path);
            } else if path.file_name().is_some_and(|name| name == "splat.yaml") {
                splats.push(path);
            }
        }
    }
    splats.sort();
    let mut windows = Vec::new();
    for splat in splats {
        let segments = splat_segments(&splat);
        for (position, (offset, kind, name)) in segments.iter().enumerate() {
            if kind != "textbin" {
                continue;
            }
            let Some((next, _, _)) = segments.get(position + 1) else {
                return Err(Error::invalid(format!(
                    "{}: textbin at {offset} has no following entry to bound it",
                    splat.display()
                )));
            };
            if *next <= *offset {
                return Err(Error::invalid(format!(
                    "{}: textbin at {offset} has a non-positive length",
                    splat.display()
                )));
            }
            let parent = splat.parent().unwrap_or(targets);
            let (archive, entry, load) = target_facts(parent)?;
            if name.starts_with("T_") {
                let expected = format!("T_{:08X}", load + *offset as u64);
                if name != &expected {
                    return Err(Error::invalid(format!(
                        "{}: {name} does not match load_address + offset ({expected})",
                        splat.display()
                    )));
                }
            }
            let record = splat
                .strip_prefix(repo)
                .unwrap_or(&splat)
                .to_string_lossy()
                .replace('\\', "/");
            windows.push(serde_json::json!({
                "archive": archive,
                "entry": entry,
                "start": offset,
                "length": next - offset,
                "kind": "reviewed_textbin",
                "owner": {
                    "kind": "reviewed-record",
                    "record": record,
                    "evidence": "out/text-format/boundary-review.md",
                    "hash": sha256_of(&splat)?,
                },
            }));
        }
    }
    if windows.is_empty() {
        return Err(Error::invalid(format!(
            "{}: no textbin ranges found; refusing to contribute no windows",
            targets.display()
        )));
    }
    // Every reviewed range the boundary record names must be present, so losing one is a failure rather
    // than a smaller registry.
    let expected: Vec<(&str, usize)> = vec![
        ("ETC/COMMU00.EMI", 0),
        ("SCENARIO/SCENA00.EMI", 0),
        ("WORLD00/AREA026.EMI", 13),
    ];
    let found: Vec<(String, usize)> = windows
        .iter()
        .map(|window| {
            (
                window["archive"].as_str().unwrap_or_default().to_string(),
                window["entry"].as_u64().unwrap_or_default() as usize,
            )
        })
        .collect();
    let missing: Vec<String> = expected
        .iter()
        .filter(|pair| !found.contains(&(pair.0.to_string(), pair.1)))
        .map(|pair| format!("{}#{}", pair.0, pair.1))
        .collect();
    if !missing.is_empty() {
        return Err(Error::invalid(format!(
            "{}: reviewed ranges missing for {missing:?}",
            targets.display()
        )));
    }
    Ok(windows)
}

/// The pointer-table and row-extent windows of every subfile that parses.
fn parsed_windows(
    repo: &Path,
    root: &Path,
    archives: &[std::path::PathBuf],
) -> Result<(Vec<serde_json::Value>, Vec<String>)> {
    let record = discovery::PARSER_RECORD;
    let owner = serde_json::json!({
        "kind": "parse",
        "record": record,
        "hash": sha256_of(&repo.join(record))?,
    });
    let mut windows = Vec::new();
    let mut inspected = Vec::new();
    for path in archives {
        let data = read(path, "archive")?;
        let name = path
            .strip_prefix(root)
            .map_err(|_| Error::invalid(format!("{}: outside {}", path.display(), root.display())))?
            .to_string_lossy()
            .replace('\\', "/");
        inspected.push(name.clone());
        windows.extend(discovery::parsed_windows(
            Source::new(&name, &data)?,
            &owner,
        )?);
    }
    Ok((windows, inspected))
}
/// Build the classified-window registry from the sources that already know: the parse, the payload
/// inventory and the reviewed records. Nothing is inferred from a byte pattern.
pub(super) fn run_windows(
    root_arg: &Path,
    targets_arg: &Path,
    out_arg: &Path,
    payload_path: &Path,
    as_json: bool,
    quiet: bool,
) -> Result<()> {
    let repo = repository_root();
    let root = anchored(root_arg);
    let root = root.as_path();
    let targets = anchored(targets_arg);
    let targets = targets.as_path();
    let archives = inputs::archives(root)?;
    if archives.is_empty() {
        return Err(Error::invalid(format!(
            "{}: no archives found; refusing to build an empty registry",
            root.display()
        )));
    }
    let (mut windows, inspected) = parsed_windows(&repo, root, &archives)?;
    let payload_path = anchored(payload_path);
    let payloads = inputs::load_payloads(&payload_path, false)?;
    let rows = identified_payloads(root, &archives, &payloads)?;
    if rows.is_empty() {
        return Err(Error::invalid(
            "no identified payloads; refusing a registry without them".to_string(),
        ));
    }
    let digest = sha256_of(&payload_path)?;
    for row in &rows {
        // Loader-specific exclusions must recheck the current archive bytes on every scan.
        if row["check"] == "original_us_vram_tiles" {
            continue;
        }
        let records = row["records"].as_array().cloned().unwrap_or_default();
        let Some(record) = records.first().and_then(|value| value.as_str()) else {
            return Err(Error::invalid(format!(
                "{}#{}: identified payload names no record; a known_payload window may not be registered without one",
                row["archive"].as_str().unwrap_or_default(),
                row["entry"]
            )));
        };
        // The registry records the magic and the check that confirmed it together — `pBAV vab_header_size`
        // — which is the form the artifact carried before the port and the form the `payloads` mode's two
        // separate fields combine into.
        // The label the artifact has carried since before the port: the magic and the check that
        // confirmed it, joined by a space. The pairing family has no magic of its own, so its label
        // begins with that space — a quirk of the artifact, reproduced rather than tidied, so the port
        // and the pre-port generator agree byte for byte.
        let magic = row["magic"].as_str().unwrap_or_default();
        let kind = row["check"].as_str().unwrap_or_default();
        let check = format!("{magic} {kind}");
        windows.push(serde_json::json!({
            "archive": row["archive"],
            "entry": row["entry"],
            "start": 0,
            "length": row["size"],
            "kind": "known_payload",
            "owner": {
                "kind": "payload-inventory",
                "record": record,
                "check": check,
                "hash": digest,
            },
        }));
    }
    windows.extend(reviewed_windows(&repo, targets)?);
    windows.sort_by_key(|window| {
        (
            window["archive"].as_str().unwrap_or_default().to_string(),
            window["entry"].as_u64().unwrap_or_default(),
            window["start"].as_u64().unwrap_or_default(),
            window["length"].as_u64().unwrap_or_default(),
            window["kind"].as_str().unwrap_or_default().to_string(),
        )
    });
    let mut counts: std::collections::BTreeMap<String, usize> = std::collections::BTreeMap::new();
    let mut covered: std::collections::BTreeMap<String, u64> = std::collections::BTreeMap::new();
    for window in &windows {
        let kind = window["kind"].as_str().unwrap_or_default().to_string();
        *counts.entry(kind.clone()).or_default() += 1;
        *covered.entry(kind).or_default() += window["length"].as_u64().unwrap_or_default();
    }
    let inputs = serde_json::json!({
        "root": root_arg.to_string_lossy(),
        "targets": targets_arg.to_string_lossy(),
        "archives": archives.len(),
        "inspected_archives": inspected,
        "windows": windows.len(),
        "kinds": counts,
        "bytes": covered,
    });
    let destination = anchored(out_arg);
    let mut text = Vec::new();
    let mut serializer = serde_json::Serializer::with_formatter(
        &mut text,
        serde_json::ser::PrettyFormatter::with_indent(b" "),
    );
    let document = serde_json::json!({
        "schema": "bof3.text-windows/v1",
        "version": 1,
        "inputs": inputs,
        "windows": windows,
    });
    use serde::Serialize;
    document
        .serialize(&mut serializer)
        .map_err(|error| Error::invalid(error.to_string()))?;
    text.push(b'\n');
    publication::cache(&destination, &text, |bytes| {
        discovery::WindowIndex::parse(bytes).map(drop)
    })?;
    info!(
        "{}: {} classified window(s) over {} archive(s)",
        destination.display(),
        document["windows"].as_array().map(Vec::len).unwrap_or(0),
        archives.len()
    );
    if quiet {
        return Ok(());
    }
    if as_json {
        // The same one-space, key-sorted shape the registry document uses, so the summary a caller reads
        // is byte-identical to the one the pre-port generator printed.
        let mut buffer = Vec::new();
        let mut serializer = serde_json::Serializer::with_formatter(
            &mut buffer,
            serde_json::ser::PrettyFormatter::with_indent(b" "),
        );
        use serde::Serialize;
        document["inputs"]
            .serialize(&mut serializer)
            .map_err(|error| Error::invalid(error.to_string()))?;
        buffer.push(b'\n');
        print!("{}", String::from_utf8_lossy(&buffer));
        return Ok(());
    }
    // Name the registry the way the caller named it: a path inside the repository is shown relative to it,
    // exactly as the pre-port generator showed it.
    let shown = destination
        .strip_prefix(&repo)
        .map(|path| path.to_path_buf())
        .unwrap_or_else(|_| destination.clone());
    println!(
        "{}: {} classified window(s) over {} archive(s)",
        shown.display(),
        document["windows"].as_array().map(Vec::len).unwrap_or(0),
        archives.len()
    );
    let no_kinds = serde_json::Map::new();
    let kinds = document["inputs"]["kinds"].as_object().unwrap_or(&no_kinds);
    for (kind, count) in kinds {
        // Plain integers, not Values: a `serde_json::Value`'s own Display ignores the width, which would
        // silently collapse the column the pre-port table had.
        let count = count.as_u64().unwrap_or(0);
        let bytes = document["inputs"]["bytes"][kind].as_u64().unwrap_or(0);
        println!("  {kind:<16} {count:>6}  {bytes:>10} bytes");
    }
    Ok(())
}

/// The payloads the inventory identifies over a corpus, one row per identified subfile.
///
/// The one implementation of that identification: `payloads` prints these rows and the window registry
/// turns them into `known_payload` windows, so the two cannot disagree about what is identified.
fn identified_payloads(
    root: &Path,
    archives: &[PathBuf],
    payloads: &discovery::KnownPayload,
) -> Result<Vec<serde_json::Value>> {
    let workers = std::thread::available_parallelism().map_or(1, |n| n.get().min(4));
    if workers == 1 || archives.len() < 2 {
        return identify_archives(root, archives, payloads);
    }
    std::thread::scope(|scope| {
        let mut handles = Vec::new();
        for chunk in archives.chunks(archives.len().div_ceil(workers)) {
            handles.push(
                std::thread::Builder::new()
                    .spawn_scoped(scope, move || identify_archives(root, chunk, payloads))?,
            );
        }
        let mut rows = Vec::new();
        for handle in handles {
            rows.extend(
                handle
                    .join()
                    .map_err(|_| Error::invalid("payload worker failed".into()))??,
            );
        }
        Ok(rows)
    })
}

fn identify_archives(
    base: &Path,
    archives: &[PathBuf],
    payloads: &discovery::KnownPayload,
) -> Result<Vec<serde_json::Value>> {
    let mut results = Vec::new();
    for path in archives {
        let data = read(path, "archive")?;
        let archive = inputs::relative(base, path)?;
        results.extend(discovery::identify(
            Source::new(&archive, &data)?,
            payloads,
        )?);
    }
    Ok(results)
}

pub(super) fn run_payloads(cli: &Cli, root: &Path) -> Result<()> {
    // The inventory is the only identification policy: this command reports what the filters decide,
    // including the pairing rule and its named records, and `--no-payloads` therefore reports nothing
    // rather than discovering payloads of its own.
    let payloads = known_payloads(&cli.payloads, cli.no_payloads)?;
    let results = identified_payloads(root, &inputs::archives(root)?, &payloads)?;
    info!(
        "{} identified payload(s) over the corpus in {}",
        results.len(),
        root.display()
    );
    println!(
        "{}",
        serde_json::to_string_pretty(&serde_json::json!({
            "schema": "bof3.identified-payloads/v1",
            "results": results,
        }))
        .map_err(|error| Error::invalid(error.to_string()))?
    );
    Ok(())
}

/// Anchor a relative artifact path (registry, payload inventory, vocabulary) at the repository root.
///
/// The defaults are relative, so a caller running the tool from a subdirectory — which the tests and
/// the generator both do — would otherwise fail closed on a file that exists. The path is tried as
/// given first, then against each ancestor of the working directory, and is returned unchanged when
/// nothing matches so the caller still fails closed with the path it was given.
fn anchored(path: &Path) -> std::path::PathBuf {
    if path.is_absolute() || path.exists() {
        return path.to_path_buf();
    }
    let Ok(cwd) = std::env::current_dir() else {
        return path.to_path_buf();
    };
    for ancestor in cwd.ancestors().skip(1).take(8) {
        let candidate = ancestor.join(path);
        if candidate.exists() {
            return candidate;
        }
    }
    path.to_path_buf()
}

/// The recorded per-family removal counts, from the inventory.
///
/// An excluded payload is never parsed, so these are the measurements recorded when the inventory was
/// built, reported **once per run** rather than counted per subfile.
pub(super) fn payload_totals(payloads: &discovery::KnownPayload) -> serde_json::Value {
    serde_json::json!(
        payloads
            .totals()
            .into_iter()
            .map(
                |(family, magic, removed, marginal, basis)| serde_json::json!({
                    "family": family,
                    "magic": magic,
                    "candidates_removed": removed,
                    "candidates_removed_marginal": marginal,
                    "basis": basis,
                })
            )
            .collect::<Vec<_>>()
    )
}

/// Print the recorded per-family removal counts, one line each.
pub(super) fn print_payload_totals(payloads: &discovery::KnownPayload) {
    for (family, magic, removed, marginal, _) in payloads.totals() {
        println!(
            "  payload exclusion `{magic}` ({family}): {removed} candidate(s) removed on its own, \
{marginal} more once unreadable runs are gone (recorded measurements; the payload is never parsed)"
        );
    }
}

/// Load the vocabulary the readability rule checks against, failing closed when it is absent.
pub(super) fn vocabulary(path: &Path, disabled: bool) -> Result<discovery::Vocabulary> {
    let path = anchored(path);
    let path = path.as_path();
    let words = inputs::load_vocabulary(path, disabled)?;
    info!(
        "{} vocabulary word(s) loaded from {}",
        words.len(),
        path.display()
    );
    Ok(words)
}

/// Load the payload inventory, or none when the caller explicitly opts out.
///
/// A missing inventory is an error on the searching path rather than "nothing is excluded": these
/// families are the whole reason the exclusion exists, and silently searching known audio would be a
/// quiet regression.
pub(super) fn known_payloads(path: &Path, disabled: bool) -> Result<discovery::KnownPayload> {
    let path = anchored(path);
    let path = path.as_path();
    let payloads = inputs::load_payloads(path, disabled)?;
    info!(
        "{} identified payload family(ies) loaded from {}",
        payloads.len(),
        path.display()
    );
    Ok(payloads)
}

/// Load the classified-window registry, or none when the caller opts out or it is absent.
pub(super) fn window_index(path: &Path, disabled: bool) -> Result<discovery::WindowIndex> {
    let path = anchored(path);
    let path = path.as_path();
    let index = inputs::load_windows(path, disabled)?;
    info!(
        "{} classified window(s) loaded from {}",
        index.len(),
        path.display()
    );
    Ok(index)
}
