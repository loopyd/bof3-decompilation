use crate::{
    SCHEMA,
    catalog::{self, Archive, Geometry},
    links,
};
use bof3_textures::{ranges, sha256_hex, targets};
use serde::{Deserialize, Serialize};
use std::{
    collections::{BTreeMap, BTreeSet},
    fmt,
};

#[derive(Debug)]
pub enum Error {
    Catalog(catalog::Error),
    Json(serde_json::Error),
    Invalid(&'static str),
    Stale(String),
    Conflict {
        offset: usize,
        first: String,
        second: String,
    },
}
impl fmt::Display for Error {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Catalog(e) => e.fmt(f),
            Self::Json(e) => e.fmt(f),
            Self::Invalid(field) => write!(f, "invalid object {field}"),
            Self::Conflict {
                offset,
                first,
                second,
            } => write!(
                f,
                "conflicting edits at byte {offset} by {first} and {second}"
            ),
            Self::Stale(id) => write!(f, "original or manifest mismatch for {id}"),
        }
    }
}
impl std::error::Error for Error {}
type Result<T> = std::result::Result<T, Error>;

#[derive(Debug, PartialEq, Eq)]
pub struct Package {
    pub manifest: Vec<u8>,
    pub blobs: BTreeMap<String, Vec<u8>>,
}

#[derive(Debug, Serialize, Deserialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Blob {
    pub id: String,
    pub offset: usize,
    pub count: usize,
    pub stride: usize,
    pub element: Element,
    pub sha256: String,
}

#[derive(Debug, Serialize, Deserialize, PartialEq, Eq)]
#[serde(rename_all = "kebab-case")]
pub enum Element {
    AreaQuad,
}

impl Blob {
    fn validate(&self, data: &[u8], ordinal: usize) -> Result<()> {
        let end = self
            .count
            .checked_mul(self.stride)
            .and_then(|n| self.offset.checked_add(n));
        if self.id != format!("blobs/{ordinal:06}.bin")
            || self.stride != bof3_geometry::QUAD_SIZE
            || self.offset != 0
            || self.count == 0
            || end != Some(data.len())
            || self.sha256 != sha256_hex(data)
        {
            return Err(Error::Invalid("blob"));
        }
        Ok(())
    }
}

#[derive(Serialize)]
struct Record<'a> {
    id: &'a str,
    source: &'a str,
    entry: &'a str,
    ordinal: usize,
    offset: usize,
    length: usize,
    kind: &'a str,
    blob: Option<(&'a str, usize)>,
}

#[derive(Serialize)]
struct Manifest<'a> {
    schema: &'static str,
    profile: &'static str,
    classifier: &'static ranges::Identity,
    sources: &'a [Archive],
    records: Vec<Record<'a>>,
    links: links::Dependencies<'a>,
    blobs: Vec<Blob>,
}

#[derive(Debug, Serialize, Deserialize, PartialEq, Eq, PartialOrd, Ord)]
#[serde(rename_all = "kebab-case")]
pub enum Field {
    VertexX,
    VertexY,
    VertexZ,
    U,
    V,
    Palette,
    TextureClut,
    TextureUv,
    Direction,
    Lighting,
}

#[derive(Debug, Serialize, Deserialize)]
#[serde(deny_unknown_fields)]
pub struct Edit {
    pub record: String,
    pub field: Field,
    pub element: Option<usize>,
    pub value: i64,
}

#[derive(Debug, Serialize, Deserialize)]
#[serde(deny_unknown_fields)]
pub struct Edits {
    pub schema: String,
    pub manifest_sha256: String,
    pub edits: Vec<Edit>,
}

impl Edits {
    pub fn read(bytes: &[u8], manifest: &[u8]) -> Result<Self> {
        if bytes.len() > 16 * 1024 * 1024 {
            return Err(Error::Invalid("edit size"));
        }
        let doc: Self = serde_json::from_slice(bytes).map_err(Error::Json)?;
        if doc.schema != SCHEMA || doc.manifest_sha256 != sha256_hex(manifest) {
            return Err(Error::Stale("edits.json".into()));
        }
        let mut fields = BTreeSet::new();
        for edit in &doc.edits {
            if !fields.insert((&edit.record, &edit.field, edit.element)) {
                return Err(Error::Invalid("duplicate edit"));
            }
        }
        Ok(doc)
    }
}

fn sources<'a>(inputs: &[(&'a str, &'a [u8])]) -> Result<BTreeMap<&'a str, &'a [u8]>> {
    let mut sources = BTreeMap::new();
    for &(id, data) in inputs {
        if id.split('/').any(|s| matches!(s, "" | "." | ".."))
            || id.contains(['\\', ':', '\0'])
            || sources.insert(id, data).is_some()
        {
            return Err(Error::Invalid("source ID"));
        }
    }
    if sources.is_empty() {
        return Err(Error::Invalid("empty sources"));
    }
    Ok(sources)
}

pub fn export(inputs: &[(&str, &[u8])]) -> Result<Package> {
    qualified(inputs).map(|(_, package)| package)
}

fn qualified(inputs: &[(&str, &[u8])]) -> Result<(Vec<Archive>, Package)> {
    let originals = sources(inputs)?;
    let archives = originals
        .iter()
        .map(|(name, bytes)| catalog::inspect(name, bytes))
        .collect::<std::result::Result<Vec<_>, _>>()
        .map_err(Error::Catalog)?;
    let package = assemble(&archives, &originals)?;
    Ok((archives, package))
}

fn assemble(archives: &[Archive], originals: &BTreeMap<&str, &[u8]>) -> Result<Package> {
    let links = links::dependencies(archives).map_err(Error::Catalog)?;
    let mut records = Vec::new();
    let mut data = Vec::new();
    const ID: &str = "blobs/000000.bin";
    for archive in archives {
        let bytes = originals
            .get(archive.name.as_str())
            .ok_or(Error::Invalid("source"))?;
        if bytes.len() != archive.length || sha256_hex(bytes) != archive.sha256 {
            return Err(Error::Stale(archive.name.clone()));
        }
        for entry in &archive.entries {
            let mut objects: Vec<_> = entry.objects.iter().collect();
            objects.sort_by_key(|o| o.record.offset);
            for (ordinal, object) in objects.into_iter().enumerate() {
                let r = &object.record;
                let offset = entry
                    .offset
                    .checked_add(r.offset)
                    .ok_or(Error::Invalid("offset"))?;
                let raw = bytes
                    .get(offset..)
                    .and_then(|s| s.get(..r.size))
                    .ok_or(Error::Invalid("record"))?;
                if sha256_hex(raw) != r.sha256 {
                    return Err(Error::Stale(r.id.clone()));
                }
                let blob = if matches!(object.geometry, Geometry::Quad(_)) {
                    let index = data.len() / bof3_geometry::QUAD_SIZE;
                    data.extend_from_slice(raw);
                    Some((ID, index))
                } else {
                    None
                };
                records.push(Record {
                    id: &r.id,
                    source: &archive.name,
                    entry: &entry.identity,
                    ordinal,
                    offset,
                    length: r.size,
                    kind: &r.kind,
                    blob,
                });
            }
        }
    }
    records.sort_by_key(|r| r.id);
    let mut blobs = Vec::new();
    let mut payloads = BTreeMap::new();
    if !data.is_empty() {
        let stride = bof3_geometry::QUAD_SIZE;
        let blob = Blob {
            id: ID.into(),
            offset: 0,
            count: data.len() / stride,
            stride,
            element: Element::AreaQuad,
            sha256: sha256_hex(&data),
        };
        blob.validate(&data, 0)?;
        blobs.push(blob);
        payloads.insert(ID.into(), data);
    }
    let manifest = Manifest {
        schema: SCHEMA,
        profile: targets::RELEASE,
        classifier: ranges::identity(),
        sources: archives,
        records,
        links,
        blobs,
    };
    Ok(Package {
        manifest: serde_json::to_vec(&manifest).map_err(Error::Json)?,
        blobs: payloads,
    })
}

pub fn verify(inputs: &[(&str, &[u8])], package: &Package) -> Result<()> {
    verified(inputs, package).map(|_| ())
}

pub(crate) fn verified(inputs: &[(&str, &[u8])], package: &Package) -> Result<Vec<Archive>> {
    let (archives, expected) = qualified(inputs)?;
    if expected.manifest != package.manifest {
        return Err(Error::Stale("objects.json".into()));
    }
    if expected.blobs != package.blobs {
        return Err(Error::Stale("blobs".into()));
    }
    Ok(archives)
}

impl Package {
    pub fn digest(&self) -> String {
        sha256_hex(&self.manifest)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    fn sample(inputs: &[(&str, &[u8])]) -> Result<Package> {
        let map = sources(inputs)?;
        let archives: Vec<_> = map
            .iter()
            .map(|(id, data)| Archive {
                name: id.to_string(),
                profile: targets::RELEASE,
                length: data.len(),
                sha256: sha256_hex(data),
                classifier: ranges::identity(),
                entries: vec![],
            })
            .collect();
        assemble(&archives, &map)
    }
    #[test]
    fn stable_sources() {
        let a = ("A.EMI", &[1u8, 2][..]);
        let b = ("B.EMI", &[3u8, 4][..]);
        let pkg = sample(&[a, b]).unwrap();
        assert_eq!(pkg, sample(&[b, a]).unwrap());
        assert!(sample(&[a, a]).is_err());
        assert!(sample(&[("../test", &[])]).is_err());
        let edits = serde_json::json!({"schema":SCHEMA,"manifest_sha256":sha256_hex(&pkg.manifest),"edits":[]});
        assert!(Edits::read(edits.to_string().as_bytes(), &pkg.manifest).is_ok());
        assert!(Edits::read(edits.to_string().as_bytes(), b"stale").is_err());
    }
    #[test]
    fn blob_bounds() {
        let bytes = [0u8; 40];
        let mut blob = Blob {
            id: "blobs/000000.bin".into(),
            offset: 0,
            count: 1,
            stride: 40,
            element: Element::AreaQuad,
            sha256: sha256_hex(&bytes),
        };
        blob.validate(&bytes, 0).unwrap();
        assert!(blob.validate(&bytes[..39], 0).is_err());
        blob.id = "../bad".into();
        assert!(blob.validate(&bytes, 0).is_err());
        blob.id = "blobs/000000.bin".into();
        blob.count = usize::MAX;
        assert!(blob.validate(&bytes, 0).is_err());
    }
}
