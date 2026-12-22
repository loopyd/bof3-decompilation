use super::{Failure, Result, invalid};
use bof3_objects::{
    SCHEMA, catalog,
    interchange::{self, Error, Package},
    links, reconstruct, verification,
};
use std::collections::BTreeMap;

#[derive(Clone, Copy)]
pub(super) enum Operation {
    Index,
    Query,
    Export,
    Import,
    Verify,
}
type Files = BTreeMap<String, Vec<u8>>;

fn failure(e: Error) -> Failure {
    let code = match e {
        Error::Conflict { .. } => 5,
        Error::Stale(_) | Error::Catalog(catalog::Error::Unqualified) => 4,
        Error::Catalog(catalog::Error::Missing) => 3,
        _ => 2,
    };
    (code, e.to_string())
}

#[derive(Default)]
pub(super) struct Inputs<'a> {
    originals: BTreeMap<&'a str, &'a [u8]>,
    package: BTreeMap<&'a str, &'a [u8]>,
    candidates: BTreeMap<&'a str, &'a [u8]>,
    required: BTreeMap<&'a str, &'a [u8]>,
}

impl<'a> Inputs<'a> {
    pub fn add(&mut self, kind: u32, name: &'a str, bytes: &'a [u8]) -> Result<()> {
        let map = match kind {
            0 => &mut self.originals,
            1 => &mut self.package,
            2 => &mut self.candidates,
            3 if bytes.is_empty() => &mut self.required,
            _ => return Err(invalid("input kind")),
        };
        if map.insert(name, bytes).is_some() {
            return Err(invalid("duplicate input"));
        }
        Ok(())
    }

    pub fn run(mut self, op: Operation, query: &[u8]) -> Result<(Files, bool)> {
        use Operation::*;
        if self.originals.is_empty() {
            return Err((3, "missing originals".into()));
        }
        if (!matches!(op, Verify) && (!self.candidates.is_empty() || !self.required.is_empty()))
            || (!matches!(op, Import | Verify) && !self.package.is_empty())
            || (!matches!(op, Query) && !query.is_empty())
        {
            return Err(invalid("unexpected input"));
        }
        let originals: Vec<_> = self.originals.into_iter().collect();
        let mut files = Files::new();
        let mut accepted = true;
        match op {
            Index | Query => {
                let archives = originals
                    .iter()
                    .map(|(name, data)| catalog::inspect(name, data))
                    .collect::<std::result::Result<Vec<_>, _>>()
                    .map_err(|e| failure(Error::Catalog(e)))?;
                let graph =
                    links::dependencies(&archives).map_err(|e| failure(Error::Catalog(e)))?;
                let result = if matches!(op, Index) {
                    serde_json::json!({"schema":SCHEMA,"archives":archives,"dependencies":graph})
                } else {
                    let request: serde_json::Value =
                        serde_json::from_slice(query).map_err(|_| invalid("query JSON"))?;
                    if let Some(id) = request.get("material").or_else(|| request.get("anchor")) {
                        let record = id.as_str().ok_or_else(|| invalid("record identifier"))?;
                        if request.as_object().is_none_or(|map| map.len() != 2) {
                            return Err(invalid("record query fields"));
                        }
                        let name = request["source"]
                            .as_str()
                            .ok_or_else(|| invalid("record source"))?;
                        let (archive, (_, data)) = archives
                            .iter()
                            .zip(&originals)
                            .find(|(archive, _)| archive.name == name)
                            .ok_or((3, "missing source".into()))?;
                        if request.get("anchor").is_some() {
                            let anchor = catalog::anchor(archive, data, record)
                                .map_err(|e| failure(Error::Catalog(e)))?;
                            let result = serde_json::json!({"schema":SCHEMA,"anchor":anchor,"source_sha256":archive.sha256,"record":record});
                            files.insert("anchor.json".into(), result.to_string().into_bytes());
                            return Ok((files, true));
                        }
                        let page = catalog::material(archive, data, record)
                            .map_err(|e| failure(Error::Catalog(e)))?;
                        files.insert("area/indices.u8".into(), page.indices);
                        files.insert("area/palettes.le16".into(), page.palettes.into());
                        return Ok((files, true));
                    }
                    let map = request.as_object().ok_or_else(|| invalid("query object"))?;
                    if map
                        .keys()
                        .any(|k| !matches!(k.as_str(), "source" | "entry" | "object"))
                    {
                        return Err(invalid("query field"));
                    }
                    let name = map
                        .get("source")
                        .map(|v| v.as_str().ok_or_else(|| invalid("source name")))
                        .transpose()?;
                    let index = map
                        .get("entry")
                        .map(|v| {
                            v.as_u64()
                                .and_then(|i| usize::try_from(i).ok())
                                .ok_or_else(|| invalid("entry index"))
                        })
                        .transpose()?;
                    if let Some(selector) = map.get("object") {
                        let selector = selector
                            .as_u64()
                            .and_then(|n| u8::try_from(n).ok())
                            .ok_or_else(|| invalid("selector"))?;
                        let selection = catalog::select_object(&archives, selector, name, index)
                            .map_err(|e| failure(Error::Catalog(e)))?;
                        serde_json::json!({"schema":SCHEMA,"selection":selection})
                    } else {
                        let (archive, entry) = catalog::select_entry(
                            &archives,
                            index.ok_or_else(|| invalid("entry required"))?,
                            name,
                        )
                        .map_err(|e| failure(Error::Catalog(e)))?;
                        let id = format!(
                            "{}:{}#entry-{:03}",
                            archive.profile, archive.name, entry.index
                        );
                        serde_json::json!({"schema":SCHEMA,"entry":entry,"profile":archive.profile,"source_sha256":archive.sha256,"consumers":graph.consumers.get(id.as_str()).map_or(&[][..],Vec::as_slice)})
                    }
                };
                files.insert("catalog.json".into(), result.to_string().into_bytes());
            }
            Export => {
                let package = interchange::export(&originals).map_err(failure)?;
                files = package.blobs;
                files.insert("objects.json".into(), package.manifest);
            }
            Import | Verify => {
                let manifest = self
                    .package
                    .remove("objects.json")
                    .ok_or((3, "missing objects.json".into()))?;
                let edits = self
                    .package
                    .remove("edits.json")
                    .ok_or((3, "missing edits.json".into()))?;
                let package = Package {
                    manifest: manifest.to_vec(),
                    blobs: self
                        .package
                        .into_iter()
                        .map(|(k, v)| (k.into(), v.to_vec()))
                        .collect(),
                };
                if matches!(op, Import) {
                    files = reconstruct::import(&originals, &package, edits)
                        .map_err(failure)?
                        .into_iter()
                        .map(|(name, r)| (name, r.bytes))
                        .collect();
                } else {
                    let outputs = self
                        .candidates
                        .into_iter()
                        .map(|(k, v)| (k.into(), v))
                        .collect();
                    let required: Vec<_> = self.required.keys().map(|k| k.to_string()).collect();
                    let report =
                        verification::verify(&originals, &package, edits, &outputs, &required)
                            .map_err(failure)?;
                    accepted = report.accepted;
                    files.insert(
                        "verification.json".into(),
                        serde_json::to_vec(&report).map_err(|_| invalid("report"))?,
                    );
                }
            }
        }
        Ok((files, accepted))
    }
}
