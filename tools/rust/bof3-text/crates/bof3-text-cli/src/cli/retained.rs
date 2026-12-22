use super::{Cli, invalid};
use crate::{inputs, logging, storage};
use bof3_text::{
    Error, Result, discovery,
    search::{self, SearchQuery, SearchReport},
};
use log::info;
use std::path::Path;

pub(super) fn run_search(
    cli: &Cli,
    index_path: &Path,
    root: &Path,
    query: &SearchQuery<'_>,
    windows: &discovery::WindowIndex,
    payloads: &discovery::KnownPayload,
    vocabulary: &discovery::Vocabulary,
) -> Result<()> {
    let corpus = inputs::Corpus::load(root)?;
    let sources = corpus.sources()?;
    let filters = discovery::compose(
        windows,
        payloads,
        vocabulary,
        discovery::Readability::of_opt_out(cli.no_readable),
    );
    let (index, regenerated) = storage::fresh_index(index_path, root, &sources, &filters)?;
    let SearchReport {
        total,
        results,
        selected_instances,
        verified_instances,
    } = search::search_index(&index, &sources, &filters, query)?;
    info!(
        "{} of {} indexed instance(s) matched ({} shown) from {}",
        total,
        index.instance_count(),
        results.len(),
        index_path.display()
    );
    if query.verify_entries {
        if cli.json {
            println!(
                "{}",
                serde_json::to_string_pretty(&serde_json::json!({
                    "index": index_path.display().to_string(),
                    "root": root.display().to_string(),
                    "verified": verified_instances,
                    "groups": results.len(),
                    "of_selected": selected_instances,
                    "indexed": index.instance_count(),
                    "regenerated": regenerated,
                }))
                .map_err(|error| Error::invalid(error.to_string()))?
            );
        } else {
            println!(
                "{} {}: {} of {} selected instance(s) reproduced from their archives ({} window group(s))",
                logging::success("verified"),
                index_path.display(),
                verified_instances,
                selected_instances,
                results.len()
            );
        }
        return Ok(());
    }
    if cli.json {
        println!(
            "{}",
            serde_json::to_string_pretty(&serde_json::json!({
                "index": index_path.display().to_string(),
                "root": root.display().to_string(),
                "indexed": index.instance_count(),
                "regenerated": regenerated,
                "matched": total,
                "shown": results.len(),
                "results": results,
            }))
            .map_err(|error| Error::invalid(error.to_string()))?
        );
        return Ok(());
    }
    println!(
        "{} {}: {} of {} indexed instance(s) matched",
        logging::heading("search"),
        index_path.display(),
        total,
        index.instance_count()
    );
    for hit in &results {
        let anchor = if query.match_offset {
            hit["match_offset"]
                .as_u64()
                .or_else(|| hit["string_offset"].as_u64())
        } else {
            hit["string_offset"]
                .as_u64()
                .or_else(|| hit["offset"].as_u64())
        };
        println!(
            "  {} +{:#x} {}",
            hit["source"].as_str().unwrap_or(""),
            anchor.unwrap_or(0),
            hit["text"].as_str().unwrap_or("")
        );
    }
    Ok(())
}

pub(super) fn run_build_index(
    cli: &Cli,
    root: &Path,
    out: &Path,
    check: bool,
    force: bool,
    filters: &discovery::ScanFilters<'_>,
) -> Result<()> {
    let corpus = inputs::Corpus::load(root)?;
    let sources = corpus.sources()?;
    let current = search::current_hash(&root.to_string_lossy(), &sources)?;
    let filters_hash = filters.fingerprint()?;
    if check {
        let index = storage::load(out)?;
        let fresh = index.is_fresh(&current, &filters_hash);
        info!(
            "{} is {} ({} instance(s), {} archive(s))",
            out.display(),
            if fresh { "fresh" } else { "stale" },
            index.instance_count(),
            index.inputs.archives
        );
        if cli.json {
            println!(
                "{}",
                serde_json::to_string_pretty(&serde_json::json!({
                    "index": out.display().to_string(),
                    "fresh": fresh,
                    "indexed": {"executables": index.inputs.executables, "archives": index.inputs.archives, "instances": index.instance_count(), "hash": index.inputs.hash, "filters_hash": index.inputs.filters_hash},
                    "current": {"executables": current.executables, "archives": current.archives, "hash": current.hash, "filters_hash": filters_hash},
                }))
                .map_err(|error| Error::invalid(error.to_string()))?
            );
        } else if fresh {
            println!(
                "{} {}: inputs match ({} instance(s) over {} archive(s))",
                logging::success("fresh"),
                out.display(),
                index.instance_count(),
                index.inputs.archives
            );
        } else {
            println!(
                "{} {}: inputs changed (archive {} -> {}; filters {} -> {}); rebuild it",
                logging::heading("stale"),
                out.display(),
                index.inputs.hash,
                current.hash,
                index.inputs.filters_hash,
                filters_hash
            );
        }
        if fresh {
            return Ok(());
        }
        return invalid("the index is stale; rebuild it with `build-index` (or --force)");
    }
    if !force
        && out.is_file()
        && let Ok(existing) = storage::load(out)
        && existing.is_fresh(&current, &filters_hash)
    {
        info!("{} is already fresh; nothing to do", out.display());
        if cli.json {
            println!(
                "{}",
                serde_json::to_string_pretty(&serde_json::json!({
                    "index": out.display().to_string(),
                    "rebuilt": false,
                    "inputs": existing.inputs,
                    "counts": existing.counts,
                    "instances": existing.instance_count(),
                }))
                .map_err(|error| Error::invalid(error.to_string()))?
            );
        } else {
            println!(
                "{} {} already fresh: {} instance(s) over {} archive(s)",
                logging::success("index"),
                out.display(),
                existing.instance_count(),
                existing.inputs.archives
            );
        }
        return Ok(());
    }

    let index = search::build(&root.to_string_lossy(), &sources, filters)?;
    storage::write(&index, out)?;
    info!(
        "indexed {} instance(s) over {} archive(s) into {}",
        index.instance_count(),
        index.inputs.archives,
        out.display()
    );
    for (class, count) in &index.counts {
        info!("  {class}: {count}");
    }
    for entry in &index.skipped {
        info!("  skipped {entry}");
    }
    if cli.json {
        println!(
            "{}",
            serde_json::to_string_pretty(&serde_json::json!({
                "index": out.display().to_string(),
                "rebuilt": true,
                "inputs": index.inputs,
                "counts": index.counts,
                "skipped": index.skipped,
                "instances": index.instance_count(),
            }))
            .map_err(|error| Error::invalid(error.to_string()))?
        );
    } else {
        println!(
            "{} {}: {} instance(s) over {} archive(s), {} skipped",
            logging::success("indexed"),
            out.display(),
            index.instance_count(),
            index.inputs.archives,
            index.skipped.len()
        );
        for (class, count) in &index.counts {
            println!("  {class:<10} {count}");
        }
        println!(
            "  windows    {} barrier(s), {} byte(s) skipped, {} latch(es) removed, {} split",
            index.inputs.windows.windows,
            index.inputs.windows.bytes_skipped,
            index.inputs.windows.latches_removed,
            index.inputs.windows.latches_split
        );
    }
    Ok(())
}
