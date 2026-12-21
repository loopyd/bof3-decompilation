use std::collections::BTreeMap;

use super::{Extent, Request, Selector, Source, SourceFile, sources};
use crate::{
    Error, Result,
    catalog::{self, Index, Record, Resource},
    targets::files::Input,
};

pub(crate) struct Inputs<'a> {
    pub index: Index,
    bytes: BTreeMap<&'a str, &'a [u8]>,
}

#[derive(Clone, Copy)]
pub(crate) struct Item<'a> {
    pub resource: &'a Resource,
    pub bytes: &'a [u8],
}

pub(super) struct Selection<'a> {
    pub parent: Item<'a>,
    pub record: Option<&'a Record>,
}

impl<'a> Inputs<'a> {
    pub fn new(sources: &[Source<'a>], request: &Request) -> Result<Self> {
        let required = request.source_names()?;
        let qualification = sources::qualification()?;
        let mut bytes = BTreeMap::new();
        for source in sources {
            if bytes.insert(source.name, source.bytes).is_some() {
                return Err(Error::Invalid(format!("duplicate source {}", source.name)));
            }
            let file = qualification
                .files
                .iter()
                .find(|file| file.path == source.name)
                .ok_or_else(|| {
                    Error::UnsupportedRelease(format!("unknown US source {}", source.name))
                })?;
            if file.size != source.bytes.len() as u64 || file.size > sources::MAX_FILE_BYTES {
                return Err(Error::UnsupportedRelease(format!(
                    "{} differs in size from the qualified original US source",
                    source.name
                )));
            }
            if !required.contains(&source.name) {
                file.check(source.bytes)?;
            }
        }
        let mut files = Vec::with_capacity(required.len());
        for name in required {
            let file = qualification
                .files
                .iter()
                .find(|s| s.path == name)
                .ok_or_else(|| {
                    Error::UnsupportedRelease(format!("unqualified US source {name}"))
                })?;
            if !bytes.contains_key(name) {
                return Err(Error::MissingSource(format!("missing original {name}")));
            }
            files.push(file.clone());
        }
        let input = Input {
            path: Default::default(),
            is_tree: false,
            files,
        };
        let index = catalog::build_from(&input, |file| Ok(bytes[file.path.as_str()].to_vec()))?;
        Ok(Self { index, bytes })
    }

    pub fn originals(&self) -> impl Iterator<Item = (&SourceFile, &'a [u8])> {
        self.index
            .files
            .iter()
            .map(|file| (file, self.bytes[file.path.as_str()]))
    }

    pub fn item(&self, id: &str) -> Result<Item<'_>> {
        let resource = self
            .index
            .resources
            .iter()
            .find(|r| r.id == id)
            .ok_or_else(|| Error::Invalid(format!("unclassified resource {id}")))?;
        let bytes = resource.payload(self.bytes[resource.source.as_str()])?;
        Ok(Item { resource, bytes })
    }

    pub fn entry(&self, name: &str, entry: usize) -> Result<Item<'_>> {
        let index = crate::readers::display::interface::entry(&self.index.resources, name, entry)?;
        self.item(&self.index.resources[index].id)
    }

    pub(super) fn select(&self, selector: &Selector) -> Result<Selection<'_>> {
        let (id, record) = match selector {
            Selector::Id(id) => {
                let record = self.index.records.iter().find(|r| r.id == *id);
                (record.map_or(id.as_str(), |r| r.parent.as_str()), record)
            }
            Selector::Location {
                source,
                entry,
                offset,
                length,
            } => {
                let file = self
                    .index
                    .files
                    .iter()
                    .find(|file| file.path == *source)
                    .ok_or_else(|| Error::MissingSource(format!("missing original {source}")))?;
                let extent = Extent::file(*offset, *length);
                extent.checked(self.bytes[file.path.as_str()].len())?;
                if file.emi_entries.is_some() != entry.is_some() {
                    return Err(Error::Invalid(
                        "EMI locations require an entry, executable locations must omit it".into(),
                    ));
                }
                let resource = self
                    .index
                    .resources
                    .iter()
                    .find(|r| r.source == *source && r.entry == *entry)
                    .ok_or_else(|| {
                        Error::Invalid(format!("unclassified entry {entry:?} of {source}"))
                    })?;
                let mut found = None;
                if extent != resource.extent() {
                    for record in self
                        .index
                        .records
                        .iter()
                        .filter(|r| r.parent == resource.id)
                    {
                        if record.file_extent(resource)?.as_ref() == Some(&extent)
                            && found.replace(record).is_some()
                        {
                            return Err(Error::Invalid(
                                "ambiguous record extent, select an explicit catalog ID".into(),
                            ));
                        }
                    }
                    if found.is_none() {
                        return Err(Error::Invalid(format!(
                            "unclassified file range {source} {offset}+{length}. Use the complete resource or a classified record"
                        )));
                    }
                }
                (resource.id.as_str(), found)
            }
        };
        if let Some(r) = record
            && (r.evidence_status.contains("capture")
                || r.storage.contains("capture")
                || r.storage.contains("runtime-only"))
        {
            return Err(Error::Invalid(format!(
                "{} has no editable original source",
                r.id
            )));
        }
        Ok(Selection {
            parent: self.item(id)?,
            record,
        })
    }

    pub fn record(&self, item: Item<'_>, kind: &str, offset: usize) -> Result<&Record> {
        self.index
            .records
            .iter()
            .find(|r| r.parent == item.resource.id && r.kind == kind && r.offset == offset)
            .ok_or_else(|| {
                Error::Invalid(format!(
                    "{}: unclassified {kind} offset {offset}",
                    item.resource.id
                ))
            })
    }
}
