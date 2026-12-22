use crate::{
    SCHEMA,
    catalog::{self, Geometry},
    interchange::{Edit, Edits, Error, Field, Package},
    reconstruct,
};
use bof3_geometry::{Mesh, Placement, Quad};
use bof3_textures::sha256_hex;
use serde::Serialize;
use std::collections::{BTreeMap, BTreeSet};

#[derive(Debug, Serialize, PartialEq, Eq, Clone, Copy)]
#[serde(rename_all = "kebab-case")]
pub enum Verdict {
    Passed,
    Failed,
    Unverified,
    Inapplicable,
}
impl From<bool> for Verdict {
    fn from(value: bool) -> Self {
        if value { Self::Passed } else { Self::Failed }
    }
}

#[derive(Debug, Serialize)]
pub struct Mismatch {
    pub offset: usize,
    pub record: Option<String>,
    pub expected: Option<u8>,
    pub observed: Option<u8>,
}

#[derive(Debug, Serialize)]
pub struct Report {
    pub schema: &'static str,
    pub origin: &'static str,
    pub scope: &'static str,
    pub accepted: bool,
    pub sources: BTreeMap<String, Source>,
}

#[derive(Debug, Serialize)]
pub struct Source {
    pub original_sha256: String,
    pub result_sha256: String,
    pub selection: Vec<String>,
    pub structure: Verdict,
    pub identity: Verdict,
    pub dependencies: Verdict,
    pub equality: Verdict,
    pub intended_edits: Verdict,
    pub preservation: Verdict,
    pub missing: BTreeSet<String>,
    pub mismatch: Option<Mismatch>,
}

fn read_value(data: &[u8], at: usize, geometry: &Geometry, edit: &Edit) -> Option<i64> {
    use Field::*;
    match geometry {
        Geometry::Quad(_) => {
            let quad = Quad::read(data, at).ok()?;
            let i = edit.element.unwrap_or(0);
            Some(match edit.field {
                VertexX => quad.vertices.get(i)?[0].into(),
                VertexY => quad.vertices.get(i)?[1].into(),
                VertexZ => quad.vertices.get(i)?[2].into(),
                U => quad.uv.get(i)?[0].into(),
                V => quad.uv.get(i)?[1].into(),
                Palette => quad.palette.into(),
                TextureClut => (0x78c0 | quad.palette).into(),
                TextureUv => u16::from_le_bytes(*quad.uv.get(i)?).into(),
                _ => return None,
            })
        }
        Geometry::Mesh(_) => Some(i64::from(Mesh::read(data, at).ok()?.lighting)),
        Geometry::Placement(_) => Some(Placement::read(data, at).ok()?.direction.into()),
    }
}

fn mismatch(expected: &[u8], result: &[u8]) -> Option<Mismatch> {
    let offset = expected
        .iter()
        .zip(result)
        .position(|(a, b)| a != b)
        .unwrap_or(expected.len().min(result.len()));
    if offset == expected.len() && offset == result.len() {
        return None;
    }
    Some(Mismatch {
        offset,
        record: None,
        expected: expected.get(offset).copied(),
        observed: result.get(offset).copied(),
    })
}

impl Source {
    pub fn accepted(&self) -> bool {
        use Verdict::*;
        self.structure == Passed
            && self.identity == Passed
            && self.dependencies == Passed
            && self.preservation == Passed
            && (self.intended_edits == Passed
                || self.intended_edits == Inapplicable && self.equality == Passed)
    }
}

pub fn synthetic_quad(expected: &[u8], candidate: &[u8]) -> Result<Report, Error> {
    use Verdict::*;
    let valid =
        |bytes: &[u8]| bytes.len() == bof3_geometry::QUAD_SIZE && Quad::read(bytes, 0).is_ok();
    if !valid(expected) {
        return Err(Error::Invalid("synthetic baseline quad"));
    }
    let equal = expected == candidate;
    let source = Source {
        original_sha256: sha256_hex(expected),
        result_sha256: sha256_hex(candidate),
        selection: vec!["quad/0".into()],
        structure: valid(candidate).into(),
        identity: Inapplicable,
        dependencies: Inapplicable,
        equality: equal.into(),
        intended_edits: Inapplicable,
        preservation: equal.into(),
        missing: BTreeSet::new(),
        mismatch: mismatch(expected, candidate),
    };
    Ok(Report {
        schema: SCHEMA,
        origin: "synthetic",
        scope: "one generated AREA quad, exact bytes only",
        accepted: equal,
        sources: BTreeMap::from([("fixture".into(), source)]),
    })
}

pub fn verify(
    inputs: &[(&str, &[u8])],
    package: &Package,
    edit_bytes: &[u8],
    outputs: &BTreeMap<String, &[u8]>,
    required: &[String],
) -> Result<Report, Error> {
    use Verdict::*;
    let expected = reconstruct::import(inputs, package, edit_bytes)?;
    let edits = Edits::read(edit_bytes, &package.manifest)?;
    let mut indexed = BTreeMap::new();
    for edit in &edits.edits {
        indexed
            .entry(edit.record.as_str())
            .or_insert_with(Vec::new)
            .push(edit);
    }
    let archives = inputs
        .iter()
        .map(|(id, b)| catalog::inspect(id, b))
        .collect::<Result<Vec<_>, _>>()
        .map_err(Error::Catalog)?;
    let graph = crate::links::dependencies(&archives).map_err(Error::Catalog)?;
    let known: BTreeSet<_> = archives
        .iter()
        .flat_map(|a| {
            a.entries
                .iter()
                .flat_map(|e| {
                    std::iter::once(e.identity.as_str())
                        .chain(e.objects.iter().map(|o| o.record.id.as_str()))
                })
                .chain(std::iter::once(a.name.as_str()))
        })
        .collect();
    let mut missing: BTreeSet<_> = required
        .iter()
        .filter(|s| !known.contains(s.as_str()))
        .cloned()
        .collect();
    missing.extend(
        graph
            .unresolved
            .iter()
            .map(|link| link.target.unwrap_or(link.consumer).to_owned()),
    );
    if outputs.len() != inputs.len() {
        return Err(Error::Invalid("output set"));
    }
    let mut sources = BTreeMap::new();
    for (a, &(name, before)) in archives.iter().zip(inputs) {
        let after = *outputs.get(name).ok_or(Error::Invalid("output"))?;
        let planned = &expected[name];
        let mut diff = mismatch(&planned.bytes, after);
        let mut structure = before.len() == after.len() && before.get(..2048) == after.get(..2048);
        let mut selection = Vec::new();
        let mut edited = true;
        for entry in &a.entries {
            let payload = after
                .get(entry.offset..)
                .and_then(|s| s.get(..entry.length as usize))
                .unwrap_or_default();
            for obj in &entry.objects {
                let record = &obj.record;
                let at = record.offset;
                structure &= match &obj.geometry {
                    Geometry::Quad(_) => Quad::read(payload, at).is_ok(),
                    Geometry::Placement(_) => Placement::read(payload, at).is_ok(),
                    Geometry::Mesh(_) => Mesh::read(payload, at).is_ok(),
                };
                let start = entry.offset + at;
                if let Some(m) = &mut diff
                    && (start..start + record.size).contains(&m.offset)
                {
                    m.record = Some(record.id.clone())
                }
                if let Some(fields) = indexed.get(record.id.as_str()) {
                    selection.push(record.id.clone());
                    edited &= fields
                        .iter()
                        .all(|e| read_value(payload, at, &obj.geometry, e) == Some(e.value));
                }
            }
        }
        let mut masks = planned.differences.iter().peekable();
        let preserved = before.len() == after.len()
            && before.iter().zip(after).enumerate().all(|(i, (&a, &b))| {
                let mask = masks.next_if(|d| d.offset == i).map_or(0, |d| d.mask);
                (a ^ b) & !mask == 0
            });
        let intended_edits = if selection.is_empty() {
            Inapplicable
        } else {
            edited.into()
        };
        let source = Source {
            original_sha256: a.sha256.clone(),
            result_sha256: sha256_hex(after),
            selection,
            structure: structure.into(),
            identity: Passed,
            dependencies: if missing.is_empty() {
                Passed
            } else {
                Unverified
            },
            equality: (before == after).into(),
            intended_edits,
            preservation: preserved.into(),
            missing: missing.clone(),
            mismatch: diff,
        };
        sources.insert(name.into(), source);
    }
    Ok(Report {
        schema: SCHEMA,
        origin: "qualified-original",
        scope: "AREA records and complete archive bytes",
        accepted: sources.values().all(Source::accepted),
        sources,
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn synthetic_never_qualifies_an_archive() {
        let bytes = [0u8; 40];
        let report = synthetic_quad(&bytes, &bytes).unwrap();
        assert!(report.accepted);
        assert_eq!(report.origin, "synthetic");
        let row = &report.sources["fixture"];
        assert!(!row.accepted());
        assert_eq!(row.identity, Verdict::Inapplicable);
        assert_eq!(row.selection, ["quad/0"]);
        let short = synthetic_quad(&bytes, &bytes[..39]).unwrap();
        assert!(!short.accepted);
        assert_eq!(
            short.sources["fixture"].mismatch.as_ref().unwrap().offset,
            39
        );
        assert!(synthetic_quad(&[16; 40], &bytes).is_err());
    }

    #[test]
    fn padding_and_absent_motion() {
        let bytes = [0, 0, 3];
        let diff = mismatch(&bytes, &[0, 0, 2]).unwrap();
        assert_eq!(
            (diff.offset, diff.expected, diff.observed),
            (2, Some(3), Some(2))
        );
        let source = Source {
            original_sha256: sha256_hex(&bytes),
            result_sha256: sha256_hex(&bytes),
            selection: vec![],
            structure: Verdict::Passed,
            identity: Verdict::Passed,
            dependencies: Verdict::Unverified,
            equality: Verdict::Passed,
            intended_edits: Verdict::Inapplicable,
            preservation: Verdict::Passed,
            missing: ["motion".into()].into(),
            mismatch: None,
        };
        assert!(!source.accepted());
    }
}
