use bof3_geometry::{Mesh, Placement, Quad};
use bof3_textures::{
    catalog::{self, CoordinateSpace, Record},
    codecs::{AreaSample, area_sample},
    ranges, targets,
};
use serde::Serialize;
use std::fmt;

#[derive(Debug, Serialize)]
pub struct Archive {
    pub name: String,
    pub profile: &'static str,
    pub length: usize,
    pub sha256: String,
    pub classifier: &'static ranges::Identity,
    pub entries: Vec<Entry>,
}

#[derive(Debug, Serialize)]
pub struct Entry {
    pub identity: String,
    pub index: usize,
    pub offset: usize,
    pub length: u32,
    pub ram_ptr: u32,
    pub sha256: String,
    pub coverage: Coverage,
    pub evidence: &'static str,
    pub texture_ranges: Vec<ranges::NontextRange>,
    pub whole_vram_tiles: bool,
    pub unresolved: Vec<std::ops::Range<usize>>,
    pub objects: Vec<ObjectRecord>,
}

#[derive(Debug, Serialize)]
pub struct ObjectRecord {
    pub record: Record,
    pub geometry: Geometry,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub conditional_samples: Option<[AreaSample; 4]>,
}

#[derive(Debug, Serialize)]
#[serde(tag = "kind", rename_all = "kebab-case")]
pub enum Geometry {
    Placement(Placement),
    Mesh(Mesh),
    Quad(Quad),
}

fn decode(record: Record, payload: &[u8]) -> Result<ObjectRecord, Error> {
    if record.coordinate_space != CoordinateSpace::EntryPayload {
        return Err(Error::Inconsistent);
    }
    let raw = payload
        .get(record.offset..)
        .and_then(|s| s.get(..record.size))
        .ok_or(Error::Inconsistent)?;
    let geometry = match record.kind.as_str() {
        "object-placement" if raw.len() >= 14 => {
            Geometry::Placement(Placement::read(payload, record.offset)?)
        }
        "object-mesh" if raw.len() == 8 => Geometry::Mesh(Mesh::read(payload, record.offset)?),
        "object-quad" if raw.len() == bof3_geometry::QUAD_SIZE => {
            Geometry::Quad(Quad::read(payload, record.offset)?)
        }
        _ => return Err(Error::Inconsistent),
    };
    Ok(ObjectRecord {
        record,
        geometry,
        conditional_samples: None,
    })
}

#[derive(Debug, Serialize, PartialEq, Eq)]
#[serde(rename_all = "snake_case")]
pub enum Coverage {
    Confirmed,
    Candidate,
    Unsupported,
    Invalid,
}

#[derive(Debug)]
pub enum Error {
    Source(bof3_textures::Error),
    Geometry(bof3_geometry::Error),
    Unqualified,
    Inconsistent,
    ParentCycle(String),
    Ambiguous(Vec<String>),
    Missing,
}

impl fmt::Display for Error {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Source(error) => error.fmt(f),
            Self::Geometry(error) => error.fmt(f),
            Self::Unqualified => f.write_str("source is not a qualified US EMI archive"),
            Self::Inconsistent => f.write_str("source and entry metadata disagree"),
            Self::ParentCycle(id) => write!(f, "parent cycle at {id}"),
            Self::Ambiguous(options) => {
                write!(f, "ambiguous entry, choose one of {}", options.join(", "))
            }
            Self::Missing => f.write_str("entry or object not found"),
        }
    }
}
impl std::error::Error for Error {}
impl From<bof3_geometry::Error> for Error {
    fn from(error: bof3_geometry::Error) -> Self {
        Self::Geometry(error)
    }
}

pub fn inspect(name: &str, bytes: &[u8]) -> Result<Archive, Error> {
    let qualified = targets::Source { name, bytes }
        .qualify()
        .map_err(Error::Source)?;
    let count = qualified.emi_entries.ok_or(Error::Unqualified)?;
    let report = ranges::classify(bytes).map_err(Error::Source)?;
    let source = report.source.ok_or(Error::Unqualified)?;
    if source.sha256 != qualified.sha256
        || source.entries.len() != count
        || source.size != bytes.len()
    {
        return Err(Error::Inconsistent);
    }
    let records =
        catalog::area_object_records(targets::Source { name, bytes }).map_err(Error::Source)?;
    let mut grouped: Vec<Vec<Record>> = (0..count).map(|_| Vec::new()).collect();
    for record in records {
        let index = record.entry.ok_or(Error::Inconsistent)?;
        grouped
            .get_mut(index)
            .ok_or(Error::Inconsistent)?
            .push(record);
    }
    let mut entries = Vec::with_capacity(count);
    for payload in source.entries {
        let descriptor = payload.entry;
        let index = descriptor.index;
        let offset = descriptor.offset;
        let length = usize::try_from(descriptor.size).map_err(|_| Error::Inconsistent)?;
        let span = bytes
            .get(offset..)
            .and_then(|s| s.get(..length))
            .ok_or(Error::Inconsistent)?;
        let records = grouped.get_mut(index).ok_or(Error::Inconsistent)?;
        let mut objects = Vec::with_capacity(records.len());
        for record in records.drain(..) {
            if record.source != name || record.coordinate_source_sha256 != payload.sha256 {
                return Err(Error::Inconsistent);
            }
            objects.push(decode(record, span)?);
        }
        let (coverage, evidence) = if objects.is_empty() {
            classify_header(span)
        } else {
            (
                Coverage::Confirmed,
                "AREA object records only, remaining bytes unresolved",
            )
        };
        entries.push(Entry {
            identity: format!("{name}#{index}@0x{:08X}", descriptor.ram_ptr),
            index,
            offset,
            length: descriptor.size,
            ram_ptr: descriptor.ram_ptr,
            sha256: payload.sha256,
            coverage,
            evidence,
            texture_ranges: payload.ranges,
            whole_vram_tiles: payload.whole_vram_tiles,
            unresolved: gaps(length, &objects),
            objects,
        });
    }
    bind_samples(&mut entries, name, bytes)?;
    Ok(Archive {
        name: name.into(),
        profile: targets::RELEASE,
        length: bytes.len(),
        sha256: qualified.sha256,
        classifier: report.identity,
        entries,
    })
}

fn bind_samples(entries: &mut [Entry], name: &str, bytes: &[u8]) -> Result<(), Error> {
    let mut uploads = std::collections::BTreeMap::new();
    for entry in entries.iter() {
        let id = format!("{}:{name}#entry-{:03}", targets::RELEASE, entry.index);
        let data = bytes
            .get(entry.offset..)
            .and_then(|s| s.get(..entry.length as usize))
            .ok_or(Error::Inconsistent)?;
        uploads.insert(id, (entry.ram_ptr, data));
    }
    for object in entries.iter_mut().flat_map(|entry| &mut entry.objects) {
        let Geometry::Quad(quad) = &object.geometry else {
            continue;
        };
        let upload = |kind: &str| {
            object
                .record
                .dependencies
                .iter()
                .find(|link| link.kind == kind)?
                .target
                .as_ref()
                .and_then(|id| uploads.get(id))
                .copied()
        };
        if let (Some(image), Some(palette)) = (upload("texture"), upload("palette")) {
            let samples = quad
                .uv
                .map(|uv| area_sample(image, palette, 0x78c0 | quad.palette, uv));
            if let [Some(a), Some(b), Some(c), Some(d)] = samples {
                object.conditional_samples = Some([a, b, c, d]);
            }
        }
    }
    Ok(())
}

#[derive(Debug, Serialize, PartialEq, Eq)]
pub struct Anchor {
    pub translation: [i32; 3],
    pub yaw_4096: u16,
}

pub fn anchor(archive: &Archive, bytes: &[u8], id: &str) -> Result<Anchor, Error> {
    let object = archive
        .entries
        .iter()
        .flat_map(|entry| &entry.objects)
        .find(|o| o.record.id == id)
        .ok_or(Error::Missing)?;
    let Geometry::Placement(placement) = &object.geometry else {
        return Err(Error::Inconsistent);
    };
    let mut grids = archive
        .entries
        .iter()
        .filter(|entry| entry.ram_ptr == 0x8010_4000);
    let grid = grids.next().ok_or(Error::Missing)?;
    if grids.next().is_some() {
        return Err(Error::Inconsistent);
    }
    let data = bytes
        .get(grid.offset..)
        .and_then(|s| s.get(..grid.length as usize))
        .ok_or(Error::Inconsistent)?;
    initial_anchor(placement, data).ok_or(Error::Missing)
}

fn initial_anchor(placement: &Placement, grid: &[u8]) -> Option<Anchor> {
    let [x, y] = placement.position_q16;
    let col = (x >> 16) as usize;
    let row = (y >> 16) as usize;
    let width = usize::from(*grid.first()?);
    let height = usize::from(*grid.get(1)?);
    let value = |i: usize, j: usize, corner: usize| {
        if i >= width || j >= height {
            return None;
        }
        grid.get(48 + 4 * (j * width + i) + corner)
            .map(|&byte| i32::from(byte as i8))
    };
    let h = if col >= width || row >= height {
        0
    } else {
        let here = |corner| value(col, row, corner);
        match (x & 0x8000 != 0, y & 0x8000 != 0) {
            (false, false) => (here(1)? + here(2)?) * 8,
            (true, false) => {
                (here(1)? + here(3)?).max(value(col + 1, row, 0)? + value(col + 1, row, 2)?) * 8
            }
            (false, true) => {
                (here(2)? + here(3)?).max(value(col, row + 1, 0)? + value(col, row + 1, 1)?) * 8
            }
            (true, true) => {
                here(3)?
                    .max(value(col + 1, row, 2)?)
                    .max(value(col + 1, row + 1, 0)?)
                    .max(value(col, row + 1, 1)?)
                    * 16
            }
        }
    };
    let axis = |v: u32| ((v >> 9) as i32) - 0x4000;
    let yaw_4096 =
        *[1536, 2048, 2560, 3072, 3584, 0, 512, 1024].get(usize::from(placement.direction))?;
    Some(Anchor {
        translation: [axis(x), axis(y), -h],
        yaw_4096,
    })
}

#[test]
fn signed_ground_and_half_cells() {
    let mut grid = vec![0u8; 48];
    grid[..2].copy_from_slice(&[2, 2]);
    grid.extend([0, 255, 253, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16]);
    let read = |x, y| {
        initial_anchor(
            &Placement {
                offset: 0,
                selector: 0,
                direction: 1,
                position_q16: [x, y],
            },
            &grid,
        )
    };
    assert_eq!(read(0, 0).unwrap().translation, [-16384, -16384, 32]);
    assert_eq!(read(32768, 0).unwrap().translation, [-16320, -16384, -96]);
    assert_eq!(read(0, 32768).unwrap().translation, [-16384, -16320, -152]);
    assert_eq!(
        read(32768, 32768).unwrap().translation,
        [-16320, -16320, -208]
    );
    assert_eq!(read(2 << 16, 0).unwrap().translation[2], 0);
    assert!(read(98304, 0).is_none());
}

pub fn material(
    archive: &Archive,
    bytes: &[u8],
    quad_id: &str,
) -> Result<bof3_textures::codecs::AreaPage, Error> {
    let quad = archive
        .entries
        .iter()
        .flat_map(|entry| &entry.objects)
        .find(|o| o.record.id == quad_id && matches!(o.geometry, Geometry::Quad(_)))
        .ok_or(Error::Missing)?;
    let upload = |kind: &str| {
        let id = quad
            .record
            .dependencies
            .iter()
            .find(|link| link.kind == kind)?
            .target
            .as_ref()?;
        let entry = archive.entries.iter().find(|entry| {
            *id == format!(
                "{}:{}#entry-{:03}",
                archive.profile, archive.name, entry.index
            )
        })?;
        let data = bytes.get(entry.offset..)?.get(..entry.length as usize)?;
        Some((entry.ram_ptr, data))
    };
    bof3_textures::codecs::area_page(
        upload("texture").ok_or(Error::Missing)?,
        upload("palette").ok_or(Error::Missing)?,
    )
    .ok_or(Error::Missing)
}

fn gaps(length: usize, objects: &[ObjectRecord]) -> Vec<std::ops::Range<usize>> {
    let mut spans: Vec<_> = objects
        .iter()
        .map(|o| (o.record.offset, o.record.size))
        .collect();
    spans.sort_unstable();
    let mut pos = 0;
    let mut missing = Vec::new();
    for (start, size) in spans {
        if pos < start {
            missing.push(pos..start);
        }
        pos = pos.max(start + size);
    }
    if pos < length {
        missing.push(pos..length);
    }
    missing
}

#[derive(Debug, Serialize)]
pub struct Selection<'a> {
    pub profile: &'a str,
    pub source_sha256: &'a str,
    pub entry: &'a str,
    pub entry_offset: usize,
    pub entry_length: u32,
    pub object: &'a ObjectRecord,
}

pub fn select_object<'a>(
    archives: &'a [Archive],
    selector: u8,
    name: Option<&str>,
    index: Option<usize>,
) -> Result<Selection<'a>, Error> {
    let mut matches = Vec::new();
    for archive in archives.iter().filter(|a| name.is_none_or(|n| a.name == n)) {
        for entry in archive
            .entries
            .iter()
            .filter(|e| index.is_none_or(|i| e.index == i))
        {
            for object in &entry.objects {
                if object.record.area_mesh_selector() == Some(selector) {
                    matches.push(Selection {
                        profile: archive.profile,
                        source_sha256: &archive.sha256,
                        entry: &entry.identity,
                        entry_offset: entry.offset,
                        entry_length: entry.length,
                        object,
                    });
                }
            }
        }
    }
    if matches.len() > 1 {
        return Err(Error::Ambiguous(
            matches.iter().map(|m| m.entry.to_owned()).collect(),
        ));
    }
    matches.pop().ok_or(Error::Missing)
}

fn classify_header(bytes: &[u8]) -> (Coverage, &'static str) {
    use Coverage::*;
    let mut words = bytes
        .as_chunks::<4>()
        .0
        .iter()
        .copied()
        .map(u32::from_le_bytes);
    let Some(id) = words.next() else {
        return (Unsupported, "opaque bytes");
    };
    if id != 65 && id != 66 && id & 0xffff != 80 {
        return (Unsupported, "unresolved format");
    }
    let Some(second) = words.next() else {
        return (Invalid, "truncated candidate header");
    };
    let size = bytes.len() as u64;
    let third = words.next();
    let possible = match id {
        65 => second <= 1 && third.is_some_and(|n| n > 0 && 12 + 28 * u64::from(n) <= size),
        66 => {
            second >= 16
                && second % 4 == 0
                && u64::from(second) < size
                && third.is_some_and(|p| p == 0 || (p % 4 == 0 && u64::from(p) < size))
                && words
                    .next()
                    .is_some_and(|n| n > 0 && 16 + 4 * u64::from(n) <= u64::from(second))
        }
        _ => {
            let tod = second > 0
                && 8 + 8 * u64::from(second) <= size
                && third.is_some_and(|w| w & 65535 >= 2 && 8 + 4 * u64::from(w & 65535) <= size);
            let hmd = id == 80
                && second <= 1
                && third.is_some_and(|p| {
                    4 * u64::from(p) < size
                        && words
                            .next()
                            .is_some_and(|n| n >= 2 && u64::from(p) >= 4 + u64::from(n))
                });
            tod || hmd
        }
    };
    if possible {
        (Candidate, "header bounds only, payload unresolved")
    } else {
        (
            Unsupported,
            if id & 65535 == 80 {
                "HMD pointer or block count invalid and TOD frame count or size invalid"
            } else {
                "signature conflicts with table bounds"
            },
        )
    }
}

pub fn select<'a>(
    archives: &'a [Archive],
    index: usize,
    name: Option<&str>,
) -> Result<&'a Entry, Error> {
    select_entry(archives, index, name).map(|(_, entry)| entry)
}

pub fn select_entry<'a>(
    archives: &'a [Archive],
    index: usize,
    name: Option<&str>,
) -> Result<(&'a Archive, &'a Entry), Error> {
    let matches: Vec<_> = archives
        .iter()
        .filter(|a| name.is_none_or(|n| a.name == n))
        .filter_map(|a| a.entries.iter().find(|e| e.index == index).map(|e| (a, e)))
        .collect();
    match matches.as_slice() {
        [] => Err(Error::Missing),
        [one] => Ok(*one),
        _ => Err(Error::Ambiguous(
            matches.iter().map(|(_, e)| e.identity.clone()).collect(),
        )),
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn signatures_never_confirm_objects() {
        assert_eq!(classify_header(&[80, 0, 0, 0]).0, Coverage::Invalid);
        for id in [65, 66, 80] {
            let mut bytes = [255; 32];
            bytes[..4].copy_from_slice(&[id, 0, 0, 0]);
            assert_eq!(classify_header(&bytes).0, Coverage::Unsupported);
        }
        let bytes = [80, 0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0];
        assert_eq!(classify_header(&bytes).0, Coverage::Candidate);
    }
    #[test]
    fn unqualified_bytes_stay_unknown() {
        assert!(inspect("BIN/WORLD00/AREA013.EMI", &[0; 32]).is_err());
    }
}

#[cfg(test)]
mod selection {
    use super::*;
    fn sample(name: &str) -> Archive {
        Archive {
            name: name.to_owned(),
            profile: "synthetic",
            length: 4096,
            sha256: "same".into(),
            classifier: ranges::identity(),
            entries: vec![Entry {
                identity: format!("{name}#7@0x00000000"),
                index: 7,
                offset: 2048,
                length: 4,
                ram_ptr: 0,
                sha256: "equal".into(),
                coverage: Coverage::Unsupported,
                evidence: "synthetic",
                texture_ranges: vec![],
                whole_vram_tiles: false,
                unresolved: std::iter::once(0..4).collect(),
                objects: Vec::new(),
            }],
        }
    }
    #[test]
    fn equal_payloads_keep_distinct_qualified_identities() {
        let sources = [sample("A"), sample("B")];
        let Err(Error::Ambiguous(options)) = select(&sources, 7, None) else {
            panic!("expected two alternatives")
        };
        assert_eq!(options, ["A#7@0x00000000", "B#7@0x00000000"]);
        assert_eq!(select(&sources, 7, Some("B")).unwrap().identity, options[1]);
        assert!(matches!(select(&sources, 9, None), Err(Error::Missing)));
    }

    fn with_mesh(name: &str, start: usize) -> Archive {
        let mut archive = sample(name);
        let entry = &mut archive.entries[0];
        entry.length = 32;
        let record:Record=serde_json::from_value(serde_json::json!({
            "id":format!("{name}/mesh"),"parent":name,"source":name,"entry":7,
            "coordinate_space":"entry-payload","coordinate_source_sha256":"equal",
            "offset":start,"size":8,"sha256":"same","kind":"object-mesh",
            "categories":[],"storage":"raw","decode":"mesh","pack":"none",
            "evidence_status":"synthetic","evidence":[],"dependencies":[],"uses":[],
            "binding":{"kind":"object-mesh","selector":7,"count":1,"flags":0,"page":0,"alternate_page":0,"first_quad":0}
        })).unwrap();
        let mut bytes = [0; 32];
        bytes[start] = 1;
        entry.objects.push(decode(record, &bytes).unwrap());
        entry.unresolved = gaps(32, &entry.objects);
        entry.coverage = Coverage::Confirmed;
        archive
    }

    #[test]
    fn repeated_mesh_selector_requires_qualification() {
        let sources = [with_mesh("A", 4), with_mesh("B", 12)];
        let Err(Error::Ambiguous(ids)) = select_object(&sources, 7, None, None) else {
            panic!("expected ambiguity")
        };
        assert_eq!(ids, ["A#7@0x00000000", "B#7@0x00000000"]);
        for (archive, start) in sources.iter().zip([4, 12]) {
            let selection = select_object(&sources, 7, Some(&archive.name), Some(7)).unwrap();
            assert_eq!(selection.object.record.offset, start);
            assert_eq!(archive.entries[0].unresolved, [0..start, start + 8..32]);
        }
        assert!(matches!(
            select_object(&sources, 8, None, None),
            Err(Error::Missing)
        ));
    }
}
