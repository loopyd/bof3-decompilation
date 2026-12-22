use crate::interchange::members::{Inputs, Outputs, resolve};
use crate::{
    Result, archive::packing, archive::packing::ArchiveReport, archive::packing::Pending,
    catalog::loader, catalog::model::Catalog, digest::sha256_hex, document::manifest,
    document::manifest::Element, machine::driver::Image,
};
use serde::Serialize;
use serde_json::json;
use std::collections::{BTreeMap, BTreeSet};

#[derive(Debug, Serialize)]
pub struct Report {
    pub schema: &'static str,
    pub output: String,
    pub archives: Vec<ArchiveReport>,
    pub banks: Vec<BankReport>,
    pub limitations: Vec<&'static str>,
}

#[derive(Debug, Serialize)]
pub struct BankReport {
    pub id: String,
    pub body_entry: usize,
    pub samples: Vec<crate::bank::packing::Report>,
}

struct Documents {
    banks: Vec<(String, Option<Element>)>,
    pending: BTreeMap<String, Pending>,
}

pub(crate) fn banks(
    inputs: &mut Inputs<'_>,
    root: Option<Element>,
    files: &mut Outputs,
) -> Result<Report> {
    let Documents {
        banks: documents,
        mut pending,
    } = documents(root)?;
    let driver = Image::embedded()?;
    let mapping_data = crate::catalog::mapping::Mapping::read(&driver)?;
    let mut ids = BTreeSet::new();
    let mut report = Report {
        schema: "bof3.audio-pack-report/v1",
        output: String::new(),
        archives: Vec::new(),
        banks: Vec::new(),
        limitations: vec![
            "only bank PCM and forward smpl loop edits within existing allocations are supported; XML musical/runtime metadata is validated, not editable",
            "sample reference rates are export contexts; no resampling, tuning, program or allocation edits are inferred",
            "sample loss uses zero-history integer SPU decoding; complete original-runtime playback is not verified",
            "shared content at distinct archive identities is independent; only listed bank folders are edited; root snapshots without audio assets retain every original byte",
            "music folders use --mode music; disc image rebuilding is outside scope",
        ],
    };
    for (path, link) in documents {
        let node = inputs.xml(&path)?;
        let bytes =
            manifest::preservation(node.child("preservation")?, Some("entire_source_archive"))?;
        if let Some(link) = link {
            link.scalars(
                &json!({"id": node.attribute("id")?, "source_sha256": sha256_hex(&bytes)}),
                &[],
                &["path"],
            )?;
        }
        let source = node.attribute("source")?;
        let (mut catalog, image) = Catalog::from_archive(source, bytes)?;
        let mapping = loader::resolve(&mut catalog, &mapping_data)?;
        let validated = crate::bank::manifest::validate(&node, &catalog, &mapping)?;
        if !ids.insert(validated.asset.id.clone()) {
            return Err(format!("pack: duplicate bank identity {}", validated.asset.id).into());
        }
        let original = image.entry(validated.body_entry)?;
        let mut body = original.to_vec();
        let mut samples = Vec::new();
        for sample in &validated.bank.samples {
            let metadata = node
                .child("samples")?
                .children
                .iter()
                .find(|n| n.number::<u16>("sample_id").ok() == Some(sample.sample_id))
                .ok_or("pack: sample missing")?;
            let wav_path = resolve(&path, metadata.attribute("path")?)?;
            let range = sample.body_offset
                ..sample
                    .body_offset
                    .checked_add(sample.encoded_bytes)
                    .ok_or("pack: sample range overflow")?;
            let packed = crate::bank::packing::pack(
                metadata,
                sample,
                original
                    .get(range.clone())
                    .ok_or("pack: sample exceeds body")?,
                validated.rate,
                inputs.take(&wav_path)?,
            )
            .map_err(|e| {
                crate::AudioError::context(
                    e,
                    format_args!("{} sample {}", validated.asset.id, sample.sample_id),
                )
            })?;
            body[range].copy_from_slice(&packed.bytes);
            samples.push(packed.report);
        }
        Pending::merge(&mut pending, source, image, [(validated.body_entry, body)])?;
        report.banks.push(BankReport {
            id: validated.asset.id.clone(),
            body_entry: validated.body_entry,
            samples,
        });
    }
    report.archives = packing::rebuild(files, pending)?;
    Ok(report)
}

fn documents(root: Option<Element>) -> Result<Documents> {
    let Some(node) = root else {
        return Ok(Documents {
            banks: vec![(String::from("bank.xml"), None)],
            pending: BTreeMap::new(),
        });
    };
    if node.name != "audio" {
        return Err("pack: expected <audio> root".into());
    }
    node.shape(&["schema", "mode", "kind"], &["bank", "archive"], false)?;
    if node.attribute("schema")? != crate::bank::manifest::ROOT_SCHEMA {
        return Err(
            "pack: unsupported bank extraction schema; re-extract with the current implementation"
                .into(),
        );
    }
    node.scalars(
        &json!({"schema": crate::bank::manifest::ROOT_SCHEMA, "mode": "audio", "kind": "bank"}),
        &[],
        &[],
    )?;
    if node.children.is_empty() {
        return Err("pack: root contains no banks or preserved archives".into());
    }
    let mut paths = BTreeSet::new();
    let mut result = Documents {
        banks: Vec::new(),
        pending: BTreeMap::new(),
    };
    for link in node.children {
        if link.name == "archive" {
            link.shape(&["source", "source_sha256"], &["preservation"], false)?;
            let bytes =
                manifest::preservation(link.child("preservation")?, Some("entire_source_archive"))?;
            let source = link.attribute("source")?;
            if source.is_empty() {
                return Err("pack: preserved archive identity is empty".into());
            }
            link.scalars(
                &json!({"source": source, "source_sha256": sha256_hex(&bytes)}),
                &[],
                &[],
            )?;
            let (catalog, image) = Catalog::from_archive(source, bytes)?;
            if !catalog.assets.is_empty() {
                return Err("pack: preserved root archive contains audio assets; re-extract its bank or music folders".into());
            }
            if result
                .pending
                .insert(
                    source.into(),
                    Pending {
                        image,
                        entries: BTreeMap::new(),
                    },
                )
                .is_some()
            {
                return Err(format!("pack: duplicate preserved archive identity {source}").into());
            }
            continue;
        }
        link.shape(&["id", "path", "source_sha256"], &[], false)?;
        let path = resolve("audio.xml", link.attribute("path")?)?;
        if !paths.insert(path.clone()) {
            return Err("pack: duplicate manifest path".into());
        }
        result.banks.push((path, Some(link)));
    }
    Ok(result)
}
