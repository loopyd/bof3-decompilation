use crate::{inputs, publication::Directory};
use bof3_text::{
    Error, Result,
    catalog::{self, Layout, Source},
    interchange,
};
use serde::Serialize;
use serde_json::{Value, json};
use std::{fs, path::Path};

#[derive(Serialize)]
pub struct Export {
    schema: &'static str,
    scope: &'static str,
    exported: usize,
    pub failures: usize,
    sources: Vec<Value>,
}

pub fn extract(root: &Path, output: &Path) -> Result<Export> {
    if root.to_str().is_none() {
        return Err(Error::invalid("corpus paths must be UTF-8".into()));
    }
    let inputs = inputs::files_under(root)?;
    let parent = output
        .parent()
        .filter(|path| !path.as_os_str().is_empty())
        .unwrap_or(Path::new("."));
    if fs::canonicalize(parent)?.starts_with(fs::canonicalize(root)?) {
        return Err(Error::invalid(
            "corpus output must be outside the source tree".into(),
        ));
    }
    let mut directory = Directory::new(output)?;
    let mut report = Export {
        schema: "bof3.text-export/v1",
        scope: "verified EMI banks, supported inline strings, record names and executable ASCII; use coverage for unresolved consumers",
        exported: 0,
        failures: 0,
        sources: Vec::new(),
    };
    for path in inputs {
        let name = inputs::relative(root, &path)?;
        match export_archive(&path, &name, &mut directory) {
            Ok(rows) => {
                report.exported += rows.len();
                report.sources.extend(rows);
            }
            Err(error) => {
                report.failures += 1;
                report
                    .sources
                    .push(json!({"archive":name,"status":"failed","error":error.to_string()}));
            }
        }
    }
    if report.failures == 0 {
        directory.member(
            Path::new("manifest.json"),
            &serde_json::to_vec_pretty(&report)?,
            |staged| {
                let _: Value = serde_json::from_slice(staged)?;
                Ok(())
            },
        )?;
        directory.publish()?;
    } else {
        report.exported = 0;
        for row in &mut report.sources {
            if row["status"] == "exported" {
                row["status"] = json!("not-published");
            }
        }
    }
    Ok(report)
}

fn export_archive(path: &Path, name: &str, directory: &mut Directory<'_>) -> Result<Vec<Value>> {
    if !inputs::indexed(path)? {
        return Ok(Vec::new());
    }
    let data = fs::read(path)?;
    let label = path
        .to_str()
        .ok_or_else(|| Error::invalid("corpus paths must be UTF-8".into()))?
        .replace('\\', "/");
    let source = Source::new(&label, &data)?;
    let mut rows = Vec::new();
    let hash = source.sha256();
    for selection in catalog::layouts(source)? {
        let relative = match (selection.layout(), selection.entry()) {
            (Layout::RecordNames, _) => format!("{name}/records.json"),
            (_, Some(entry)) => format!("{name}/{entry}.json"),
            (_, None) => format!("{name}.json"),
        };
        let body = interchange::export(&selection)?;
        directory.member(Path::new(&relative), &body, |bytes| {
            validate_export(source, bytes)
        })?;
        let mut row = json!({"archive":name,"archive_sha256":hash,"document":relative,
            "class":selection.layout().class(),"status":"exported","round_trip":true});
        if let Some(entry) = selection.entry() {
            row["entry"] = json!(entry);
        }
        rows.push(row);
    }
    Ok(rows)
}

pub fn validate_export(source: Source<'_>, bytes: &[u8]) -> Result<()> {
    if interchange::repack(source, bytes)? != source.bytes() {
        return Err(Error::invalid(format!(
            "{} does not round-trip",
            source.name()
        )));
    }
    Ok(())
}
