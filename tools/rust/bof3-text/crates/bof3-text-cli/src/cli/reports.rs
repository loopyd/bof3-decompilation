use super::{
    Cli, archive_label,
    artifacts::{payload_totals, print_payload_totals},
    executable_selection, invalid, parse_selection, read, resolve_class,
};
use crate::{inputs, logging, publication};
use bof3_text::{
    Error, Result,
    catalog::{self, Source, TextClass},
    discovery, search,
    verification::BankReport,
};
use log::info;
use std::path::Path;

fn query_latches(
    cli: &Cli,
    source: Source<'_>,
    options: &QueryOptions<'_>,
    windows: &discovery::WindowIndex,
    payloads: &discovery::KnownPayload,
    vocabulary: &discovery::Vocabulary,
) -> Result<()> {
    let filters = discovery::compose(
        windows,
        payloads,
        vocabulary,
        discovery::Readability::of_opt_out(cli.no_readable),
    );
    let discovery::Leads {
        hits,
        usage,
        total,
        tally,
    } = discovery::query_latches(
        source,
        &parse_selection(options.entry_spec)?,
        options.needle,
        options.ignore_case,
        options.match_offset,
        options.commands,
        &filters,
    )?;
    info!("scanned {total} heuristic latch(es) in {}", source.name());
    if cli.json {
        let mut report = serde_json::json!({
            "windows": tally,
            "archive": source.name(),
            "heuristic": true,
            "note": "scanner leads have no consumer-verified text layout",
            "scanned": total,
        });
        if options.commands {
            report["usage"] = usage
                .into_iter()
                .map(|(command, count)| serde_json::json!({"command":command, "count":count}))
                .collect();
        } else {
            report["matches"] = hits.into();
        }
        println!(
            "{}",
            serde_json::to_string_pretty(&report)
                .map_err(|error| Error::invalid(error.to_string()))?
        );
        return Ok(());
    }
    if options.commands {
        println!(
            "{} {}: {} distinct command(s) in heuristic leads",
            logging::heading("usage"),
            source.name(),
            usage.len()
        );
        for (command, count) in usage {
            println!("  {{{command}}}\t{count}");
        }
        return Ok(());
    }
    println!(
        "{} {}: {} group(s) matched across {total} heuristic latch(es)",
        logging::heading("query"),
        source.name(),
        hits.len()
    );
    for hit in hits.iter().take(20) {
        let anchor = hit["reported_offset"]
            .as_u64()
            .ok_or_else(|| Error::invalid("missing heuristic offset".into()))?;
        let span = &hit["reported_length"];
        println!("  {} +{anchor:#x} {span}B {}", hit["source"], hit["text"]);
    }
    Ok(())
}

pub(super) fn run_scan(
    cli: &Cli,
    archive: &Path,
    min_run: usize,
    class_filter: Option<&str>,
    entry_filter: Option<usize>,
    filters: &discovery::ScanFilters<'_>,
) -> Result<()> {
    let data = read(archive, "archive")?;
    let wanted = resolve_class(class_filter)?;
    let label = archive_label(archive);
    let mut scanned = discovery::scan(Source::new(&label, &data)?, min_run, filters)?;
    let mut tally = discovery::Tally::default();
    for entry in &scanned {
        tally.add(&entry.tally);
    }
    scanned.retain(|entry| {
        entry_filter.is_none_or(|index| entry.index == index)
            && wanted.is_none_or(|class| entry.class == Some(class))
    });
    let total: usize = scanned.iter().map(|entry| entry.latches.len()).sum();
    info!(
        "{} candidate raw-text run(s) across {} subfile(s) in {} ({} window(s) skipped, {} removed, {} split)",
        total,
        scanned.len(),
        archive.display(),
        tally.windows,
        tally.latches_removed,
        tally.latches_split
    );
    if cli.json {
        let results: Vec<serde_json::Value> = scanned
            .iter()
            .map(|entry| {
                serde_json::json!({
                    "source":entry.source,
                    "offset":entry.offset,
                    "size":entry.size,
                    "windows_detail":discovery::details(&label,entry.index,&entry.tally),
                    "latches":entry.latches,
                })
            })
            .collect();
        println!(
            "{}",
            serde_json::to_string_pretty(&serde_json::json!({
                "archive": archive_label(archive),
                "heuristic": true,
                "windows": tally,
                "payload_totals": payload_totals(filters.payloads),
                "note": "latches are leads from heuristics, not consumer-verified text",
                "totals": {"subfiles": scanned.len(), "latches": total},
                "results": results,
            }))
            .map_err(|error| Error::invalid(error.to_string()))?
        );
        return Ok(());
    }
    println!(
        "{} {}: {} heuristic latch(es) in {} subfile(s)",
        logging::heading("scan"),
        archive.display(),
        total,
        scanned.len()
    );
    print_payload_totals(filters.payloads);
    for entry in &scanned {
        for latch in entry.latches.iter().take(3) {
            println!(
                "  #{} +{:#06x} {}B ratio={:.2} {}",
                entry.index, latch.offset, latch.length, latch.ratio, latch.preview
            );
        }
    }
    Ok(())
}

/// Round-trip every subfile of a verified class across the corpus.
///
/// The gate for this tool: it proves the bytes it claims to understand are reproduced exactly,
/// and it lists offenders with their archive, entry and reason instead of hiding them behind a
/// summary count.
pub(super) fn run_verify(cli: &Cli, root: &Path) -> Result<()> {
    let paths = inputs::archives(root)?;
    let archives = paths.len();
    let mut report = BankReport::default();
    for path in paths {
        report.check(Source::new(
            &inputs::relative(root, &path)?,
            &read(&path, "archive")?,
        )?)?;
    }
    let BankReport {
        per_class,
        failures,
    } = report;
    let total: usize = per_class.values().map(|(total, _)| *total).sum();
    let identical: usize = per_class.values().map(|(_, identical)| *identical).sum();
    info!(
        "{identical} of {total} text subfile(s) over {archives} archive(s) round-trip byte-identically"
    );
    if cli.json {
        println!(
            "{}",
            serde_json::to_string_pretty(&serde_json::json!({
                "root": root.display().to_string(),
                "archives": archives,
                "subfiles": total,
                "identical": identical,
                "by_class": per_class.iter().map(|(class, (total, identical))| {
                    serde_json::json!({"class": class, "subfiles": total, "identical": identical})
                }).collect::<Vec<_>>(),
                "failures": failures,
            }))
            .map_err(|error| Error::invalid(error.to_string()))?
        );
    } else {
        println!(
            "{} {}: {identical} of {total} text subfile(s) over {archives} archive(s) round-trip byte-identically",
            if failures.is_empty() {
                logging::success("verified")
            } else {
                logging::heading("FAILED")
            },
            root.display()
        );
        for (class, (total, identical)) in &per_class {
            println!("  {class:<10} {identical}/{total}");
        }
        for failure in failures.iter().take(10) {
            println!("  {failure}");
        }
    }
    if !failures.is_empty() {
        return invalid(format!(
            "{} of {total} text subfile(s) did not round-trip; the first failures are listed above",
            failures.len()
        ));
    }
    Ok(())
}

/// Map text-versus-data roles across the corpus into a read-only report.
pub(super) fn run_map(
    cli: &Cli,
    root: &Path,
    out: &Path,
    windows: &discovery::WindowIndex,
    payloads: &discovery::KnownPayload,
    vocabulary: &discovery::Vocabulary,
) -> Result<()> {
    let corpus = inputs::Corpus::load(root)?;
    let filters = discovery::compose(
        windows,
        payloads,
        vocabulary,
        discovery::Readability::of_opt_out(cli.no_readable),
    );
    let report = discovery::map(&root.to_string_lossy(), &corpus.sources()?, &filters)?;
    let mut bytes = serde_json::to_vec_pretty(&report)?;
    bytes.push(b'\n');
    publication::cache(out, &bytes, |staged| {
        let _: discovery::Report = serde_json::from_slice(staged)?;
        Ok(())
    })?;
    let total = |key: &str| report.totals.get(key).copied().unwrap_or(0);
    info!(
        "mapped {} subfile(s) over {} archive(s) into {}",
        total("subfiles"),
        total("archives"),
        out.display()
    );
    if cli.json {
        println!(
            "{}",
            serde_json::to_string_pretty(&serde_json::json!({
                "report": out.display().to_string(),
                "root": root.display().to_string(),
                "totals": report.totals,
            }))
            .map_err(|error| Error::invalid(error.to_string()))?
        );
        return Ok(());
    }
    println!(
        "{} {}: {} subfile(s) over {} archive(s)",
        logging::success("mapped"),
        out.display(),
        total("subfiles"),
        total("archives")
    );
    println!("  verified text   {}", total("verified_text_subfiles"));
    println!("  data            {}", total("data_subfiles"));
    println!(
        "  identified data {} ({} by magic)",
        total("data_subfiles") - total("unidentified_data_subfiles"),
        total("magic:pBAV") + total("magic:pQES")
    );
    println!("  unidentified    {}", total("unidentified_data_subfiles"));
    println!(
        "  candidates      {} text-like run(s) in {} data subfile(s) (candidates only)",
        total("text_like_runs_in_data_subfiles"),
        total("subfiles_with_text_like_runs")
    );
    println!(
        "  in text banks   {} run(s) belonging to the verified text itself",
        total("text_like_runs_in_text_subfiles")
    );
    for (key, value) in &report.totals {
        if let Some(what) = key.strip_prefix("magic:") {
            println!("  magic           {value:>6}  {what}");
        }
    }
    println!("  this report proposes roles and changes nothing");
    Ok(())
}

/// Probe one archive for text-bank structure, independent of any known class.
///
/// This is the structural evidence a class promotion rests on: a candidate's subfile either
/// parses as a section (a pointer table whose rows tile the string region) and reproduces
/// itself on an unedited round trip, or it does not. Class membership is *not* consulted, so an
/// unknown load argument is probed on the same terms as `dialogue`.
pub(super) fn run_probe(cli: &Cli, archive: &Path, round_trip: bool) -> Result<()> {
    let data = read(archive, "archive")?;
    let discovery::Probe {
        results,
        parsed,
        reproduced,
    } = discovery::probe(Source::new(&archive_label(archive), &data)?, round_trip)?;
    info!(
        "{}: {} of {} subfile(s) parse{}",
        archive.display(),
        parsed,
        results.len(),
        if round_trip {
            format!(", {reproduced} reproduce byte-identically")
        } else {
            String::new()
        }
    );
    if cli.json {
        println!(
            "{}",
            serde_json::to_string_pretty(&serde_json::json!({
                "archive": archive_label(archive),
                "subfiles": results.len(),
                "parsed": parsed,
                "reproduced": if round_trip { serde_json::json!(reproduced) } else { serde_json::Value::Null },
                "results": results,
            }))
            .map_err(|error| Error::invalid(error.to_string()))?
        );
        return Ok(());
    }
    println!(
        "{} {}: {} of {} subfile(s) parse as a text section{}",
        logging::heading("probe"),
        archive.display(),
        parsed,
        results.len(),
        if round_trip {
            format!(", {reproduced} reproduce byte-identically")
        } else {
            String::new()
        }
    );
    for record in results.iter().filter(|record| record["parsed"] == true) {
        println!(
            "  #{} {} {} banks={} rows={} used={}{}",
            record["entry"],
            record["address"].as_str().unwrap_or(""),
            record["class"].as_str().unwrap_or("-"),
            record["banks"],
            record["rows"],
            record["used"],
            if round_trip {
                match record["round_trip"].as_bool() {
                    Some(true) => " round-trip=identical".to_string(),
                    Some(false) => " round-trip=DIFFERS".to_string(),
                    None => String::new(),
                }
            } else {
                String::new()
            }
        );
    }
    Ok(())
}

pub(super) fn run_index(
    cli: &Cli,
    archive: &Path,
    class_filter: Option<&str>,
    entry_filter: Option<usize>,
) -> Result<()> {
    let data = read(archive, "archive")?;
    let wanted = resolve_class(class_filter)?;
    let entry_spec = entry_filter.map_or_else(|| "all".into(), |index| index.to_string());
    let label = archive_label(archive);
    let source = Source::new(&label, &data)?;
    if source.is_executable() {
        executable_selection(&entry_spec, class_filter, None)?;
    }
    let mut entries = catalog::index(source)?;
    if cli.json && entries.is_empty() && wanted.is_none() && entry_filter.is_none() {
        println!(
            "{}",
            serde_json::json!({"archive":label,"archive_sha256":source.sha256(),"entries":[],"status":"no-verified-layout"})
        );
        return Ok(());
    }
    entries.retain(|entry| wanted.is_none_or(|class| entry.layout.bank_class() == Some(class)));
    entries.retain(|entry| entry_filter.is_none_or(|index| entry.entry == Some(index)));
    entries.sort_by_key(|entry| entry.entry);
    if entries.is_empty() {
        return invalid(match (wanted, entry_filter) {
            (Some(class), Some(index)) => {
                format!("archive has no {class} text subfile at entry #{index}")
            }
            (Some(class), None) => format!("archive has no {class} text subfile"),
            (None, Some(index)) => format!("archive has no text subfile at entry #{index}"),
            (None, None) => "archive has no supported verified text layout".into(),
        });
    }
    info!("{} text subfile(s) in {}", entries.len(), archive.display());
    if cli.json {
        let value = serde_json::json!({
            "archive": archive_label(archive),
            "entries": entries,
            "archive_sha256": source.sha256(),
        });
        println!(
            "{}",
            serde_json::to_string_pretty(&value)
                .map_err(|error| Error::invalid(error.to_string()))?
        );
        return Ok(());
    }
    println!(
        "{}",
        logging::heading(&format!(
            "{:<6} {:<10} {:<10} {:<10} {:<9} {:<6} {:<6} {:<6} {:<8} {}",
            "ENTRY",
            "OFFSET",
            "RAM_PTR",
            "SIZE",
            "CLASS",
            "BANKS",
            "ROWS",
            "USED",
            "OPTIONS",
            "STATUS"
        ))
    );
    for entry in &entries {
        let status = if entry.status == "ok" {
            logging::success(&entry.status)
        } else {
            logging::failure(&entry.status)
        };
        println!(
            "{:<6} {:#010x} {:<10} {:<10} {:<9} {:<6} {:<6} {:<6} {:<8} {}",
            entry
                .entry
                .map_or_else(|| "-".into(), |value| value.to_string()),
            entry.offset,
            entry.ram_ptr.as_deref().unwrap_or("-"),
            entry.size,
            entry.class,
            entry
                .banks
                .map_or_else(|| "-".into(), |value| value.to_string()),
            entry.rows,
            entry
                .used
                .map_or_else(|| "-".into(), |value| value.to_string()),
            entry
                .options
                .map_or_else(|| "-".into(), |value| value.to_string()),
            status
        );
    }
    Ok(())
}

/// Everything one `query` invocation selects and how it reports a hit.
pub(super) struct QueryOptions<'a> {
    pub(super) entry_spec: &'a str,
    pub(super) needle: Option<&'a str>,
    pub(super) commands: bool,
    pub(super) class_filter: Option<&'a str>,
    pub(super) ignore_case: bool,
    pub(super) match_offset: bool,
}
pub(super) fn run_query(
    cli: &Cli,
    archive: &Path,
    options: &QueryOptions<'_>,
    windows: &discovery::WindowIndex,
    payloads: &discovery::KnownPayload,
    vocabulary: &discovery::Vocabulary,
) -> Result<()> {
    let QueryOptions {
        entry_spec,
        needle,
        commands,
        class_filter,
        ignore_case,
        match_offset,
    } = *options;
    let data = read(archive, "archive")?;
    let class = resolve_class(class_filter)?;
    let label = archive_label(archive);
    let source = Source::new(&label, &data)?;
    if source.is_executable() {
        executable_selection(entry_spec, class_filter, None)?;
    }
    if class == Some(TextClass::Heuristic) {
        return query_latches(cli, source, options, windows, payloads, vocabulary);
    }
    let mut selections = catalog::matching(source, &parse_selection(entry_spec)?, class, false)?;
    selections.sort_by_key(|selection| selection.layout().bank_class().is_some());
    let mut report = Vec::new();
    for selection in selections {
        let result = search::query(&selection, needle, ignore_case, match_offset, commands)?;
        if !cli.json {
            print_query(archive, &result);
        }
        report.push(result);
    }
    if cli.json {
        println!(
            "{}",
            serde_json::to_string_pretty(&serde_json::json!({ "results": report }))
                .map_err(|error| Error::invalid(error.to_string()))?
        );
    }
    Ok(())
}

fn print_query(archive: &Path, result: &serde_json::Value) {
    let source = result["source"].as_str().unwrap_or_default();
    let literal = result["source_schema"].is_string();
    if literal {
        println!("query {}: {}", archive.display(), result["source_schema"]);
    }
    if let Some(usage) = result["usage"].as_array() {
        if !literal {
            println!(
                "{} {source}: {} distinct command(s)",
                logging::heading("usage"),
                usage.len()
            );
        } else if usage.is_empty() {
            println!("  no commands in literal allocations");
        }
        for item in usage {
            println!(
                "  {{{}}}\t{}",
                item["command"].as_str().unwrap_or(""),
                item["count"]
            );
        }
    }
    if let Some(matches) = result["matches"].as_array() {
        if !literal {
            println!(
                "{} {source}: {} of {} rows match",
                logging::heading("query"),
                matches.len(),
                result["rows"]
            );
        }
        for row in matches {
            let offset = row["reported_offset"]
                .as_u64()
                .or_else(|| row["string_offset"].as_u64())
                .unwrap_or(0);
            let span = &row["reported_length"];
            let text = row["text"].as_str().unwrap_or_default();
            if literal {
                println!("+{offset:#x}\t{span}B\t{text}");
            } else {
                let options = if row["options"] == true { "+opt" } else { "" };
                println!(
                    "b{}.{}\t+{offset:#x}\t{span}B{options}\t{text}",
                    row["bank"], row["number"]
                );
            }
        }
    }
}
