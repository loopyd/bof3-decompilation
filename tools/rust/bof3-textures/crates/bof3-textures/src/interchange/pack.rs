use super::manifest::load;
use super::publication::Stage;
use super::reconstruct::reconstruct;
use crate::catalog::{Dependency, Index};
use crate::{Error, Result};
use serde::Serialize;
use std::collections::{BTreeMap, BTreeSet};
use std::fs;
use std::path::Path;

#[derive(Serialize)]
pub struct PackedFile {
    pub source: String,
    pub original_sha256: String,
    pub output_sha256: String,
    pub edited_entries: Vec<usize>,
    pub edited_resources: Vec<String>,
}

#[derive(Serialize)]
pub struct ResourceImpact {
    pub resource: String,
    pub uses: Vec<String>,
    pub dependencies: Vec<Dependency>,
}

#[derive(Serialize)]
pub struct PackReport {
    pub schema: String,
    pub complete: bool,
    pub files: Vec<PackedFile>,
    pub potential_impact: Vec<ResourceImpact>,
    pub impact_complete: bool,
    pub unchanged_reconstruction: String,
    pub edited_reconstruction: String,
    pub unrelated_bytes: String,
    pub runtime: String,
}

pub fn pack(root: &Path, destination: &Path) -> Result<PackReport> {
    let root = fs::canonicalize(root)?;
    let manifest = load(&root)?;
    let stage = Stage::new(destination, &root)?;
    let reports = manifest.map_files(|source, snapshot| {
        let reconstructed = reconstruct(&root, &manifest, source, snapshot)?;
        stage.write(&source.path, &reconstructed.output)?;
        Ok(reconstructed.report)
    })?;
    let edited = reports.iter().any(|file| !file.edited_resources.is_empty());
    let (potential_impact, impact_complete) = edit_impact(&manifest.index, &reports)?;
    let report = PackReport {
        schema: "bof3.textures-pack-report/v3".into(),
        complete: true,
        files: reports,
        potential_impact,
        impact_complete,
        unchanged_reconstruction: if edited {
            "not-applicable-to-edited-files"
        } else {
            "byte-identical"
        }
        .into(),
        edited_reconstruction: if edited {
            "source-bytes-and-editable-views-verified"
        } else {
            "unobserved"
        }
        .into(),
        unrelated_bytes: "byte-identical".into(),
        runtime: "unobserved".into(),
    };
    stage.write(
        "textures-pack-report.json",
        &serde_json::to_vec_pretty(&report)?,
    )?;
    stage.publish()?;
    Ok(report)
}

fn edit_impact(index: &Index, files: &[PackedFile]) -> Result<(Vec<ResourceImpact>, bool)> {
    let nodes: BTreeMap<_, _> = index
        .resources
        .iter()
        .map(|resource| {
            (
                resource.id.as_str(),
                (
                    resource.dependencies.as_slice(),
                    resource.uses.as_slice(),
                    None,
                    resource.kind.as_str(),
                ),
            )
        })
        .chain(index.records.iter().map(|record| {
            (
                record.id.as_str(),
                (
                    record.dependencies.as_slice(),
                    record.uses.as_slice(),
                    Some(record.parent.as_str()),
                    record.kind.as_str(),
                ),
            )
        }))
        .collect();
    let mut children: BTreeMap<&str, Vec<&str>> = BTreeMap::new();
    for record in &index.records {
        children.entry(&record.parent).or_default().push(&record.id);
    }
    let mut affected: BTreeSet<_> = files
        .iter()
        .flat_map(|file| file.edited_resources.iter().map(String::as_str))
        .collect();
    let mut pending: Vec<_> = affected.iter().copied().collect();
    while let Some(resource) = pending.pop() {
        let Some((_, uses, _, _)) = nodes.get(resource) else {
            return Err(Error::Invalid(format!(
                "edited resource {resource} is missing from the catalog"
            )));
        };
        for user in uses
            .iter()
            .map(String::as_str)
            .chain(children.get(resource).into_iter().flatten().copied())
        {
            if nodes.contains_key(user) && affected.insert(user) {
                pending.push(user);
            }
        }
    }
    let mut complete = true;
    let mut impact = Vec::with_capacity(affected.len());
    for resource in affected {
        let (dependencies, uses, parent, kind) = nodes[resource];
        let mut dependencies = dependencies.to_vec();
        if let Some(parent) = parent {
            dependencies.push(Dependency {
                kind: "source".into(),
                target: Some((*parent).into()),
                status: "verified".into(),
                reason: "Physical parent".into(),
            });
        }
        complete &= dependencies.iter().all(|edge| {
            edge.status == "verified"
                && edge
                    .target
                    .as_deref()
                    .is_some_and(|target| nodes.contains_key(target) || edge.external_owner(kind))
        });
        impact.push(ResourceImpact {
            resource: resource.into(),
            uses: uses.to_vec(),
            dependencies,
        });
    }
    Ok((impact, complete))
}
