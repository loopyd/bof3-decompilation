use serde::Serialize;

use super::{
    Extent, Request, Selector, SourceFile, View,
    selection::{Inputs, Item, Selection},
};
use crate::{Error, Result, catalog::Record};

#[derive(Clone, Debug, PartialEq, Eq, Serialize)]
pub struct ResourceBinding {
    pub id: String,
    pub source: String,
    pub entry: Option<usize>,
    pub file: Extent,
    pub sha256: String,
}

impl From<Item<'_>> for ResourceBinding {
    fn from(item: Item<'_>) -> Self {
        let r = item.resource;
        Self {
            id: r.id.clone(),
            source: r.source.clone(),
            entry: r.entry,
            file: r.extent(),
            sha256: r.sha256.clone(),
        }
    }
}

#[derive(Clone, Debug, PartialEq, Eq, Serialize)]
pub struct Editable {
    pub resource: String,
    pub extent: Extent,
}

#[derive(Clone, Debug, PartialEq, Eq, Serialize)]
pub struct Resolved {
    pub request: Request,
    pub id: String,
    pub resource: ResourceBinding,
    pub record: Option<Extent>,
    pub sources: Vec<SourceFile>,
    pub dependencies: Vec<ResourceBinding>,
    pub editable: Vec<Editable>,
    pub uses: Vec<String>,
    pub width: usize,
    pub height: usize,
    pub frames: usize,
    pub interpretation_sha256: String,
}

impl Resolved {
    pub(super) fn new(
        inputs: &Inputs<'_>,
        selection: &Selection<'_>,
        view: View,
        record: Option<&Record>,
    ) -> Result<Self> {
        if let Some(selected) = selection.record
            && !record.is_some_and(|r| selected.id == r.id)
        {
            return Err(Error::Invalid(format!(
                "{} disagrees with the selected image or program",
                selected.id
            )));
        }
        let resource = selection.parent.resource;
        let id = record.map_or(&resource.id, |r| &r.id).clone();
        let uses = record.map_or(&resource.uses, |r| &r.uses).clone();
        Ok(Self {
            request: Request {
                selector: Selector::Id(id.clone()),
                view,
            },
            id,
            resource: selection.parent.into(),
            record: record.map(Record::extent),
            sources: inputs.index.files.clone(),
            dependencies: Vec::new(),
            editable: Vec::new(),
            uses,
            width: 0,
            height: 0,
            frames: 1,
            interpretation_sha256: inputs.index.interpretation_sha256.clone(),
        })
    }

    pub(super) fn depends(&mut self, item: Item<'_>) {
        if item.resource.id != self.resource.id
            && !self.dependencies.iter().any(|s| s.id == item.resource.id)
        {
            self.dependencies.push(item.into());
        }
    }

    pub(super) fn writable(&mut self, item: Item<'_>, extent: Extent) {
        self.depends(item);
        self.editable.push(Editable {
            resource: item.resource.id.clone(),
            extent,
        });
    }
}
