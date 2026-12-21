use super::{
    Index,
    model::{Dependency, Record, Resource},
};
use crate::{Error, Result};
use serde::Serialize;

#[derive(Default)]
pub struct Filter<'a> {
    pub category: Option<&'a str>,
    pub source: Option<&'a str>,
    pub asset: Option<&'a str>,
    pub storage: Option<&'a str>,
    pub kind: Option<&'a str>,
    pub palette: Option<&'a str>,
    pub animation: Option<&'a str>,
    pub dependency: Option<&'a str>,
    pub evidence: Option<&'a str>,
}

struct QueryFields<'a> {
    pub(crate) id: &'a str,
    pub(crate) parent: Option<&'a str>,
    pub(crate) source: &'a str,
    pub(crate) categories: &'a [String],
    pub(crate) storage: &'a str,
    pub(crate) kind: &'a str,
    pub(crate) evidence_status: &'a str,
    pub(crate) dependencies: &'a [Dependency],
    pub(crate) is_palette: bool,
    pub(crate) is_animation: bool,
}

trait Queryable {
    fn query_fields(&self) -> QueryFields<'_>;
}

impl Queryable for Resource {
    fn query_fields(&self) -> QueryFields<'_> {
        QueryFields {
            id: &self.id,
            parent: None,
            source: &self.source,
            categories: &self.categories,
            storage: &self.storage,
            kind: &self.kind,
            evidence_status: &self.evidence_status,
            dependencies: &self.dependencies,
            is_palette: self.palette_upload.is_some(),
            is_animation: self.resident_animation.is_some()
                || self.sprite_bank.is_some()
                || self.save_icon.is_some(),
        }
    }
}

impl Filter<'_> {
    fn matches(&self, resource: &impl Queryable) -> bool {
        let resource = resource.query_fields();
        let has_reference = |kind: &str, target: &str| {
            resource
                .dependencies
                .iter()
                .any(|edge| edge.kind == kind && edge.target.as_deref() == Some(target))
        };
        self.category
            .is_none_or(|value| resource.categories.iter().any(|category| category == value))
            && self
                .source
                .is_none_or(|value| resource.source.contains(value))
            && self.asset.is_none_or(|value| resource.id == value)
            && self.storage.is_none_or(|value| resource.storage == value)
            && self.kind.is_none_or(|value| resource.kind == value)
            && self
                .evidence
                .is_none_or(|value| resource.evidence_status == value)
            && self.dependency.is_none_or(|value| {
                resource
                    .parent
                    .is_some_and(|parent| value == "source" || value == parent)
                    || resource
                        .dependencies
                        .iter()
                        .any(|edge| edge.kind == value || edge.target.as_deref() == Some(value))
            })
            && self.palette.is_none_or(|value| {
                (resource.is_palette && resource.id == value) || has_reference("palette", value)
            })
            && self.animation.is_none_or(|value| {
                (resource.is_animation && resource.id == value) || has_reference("animation", value)
            })
    }
}

impl Queryable for Record {
    fn query_fields(&self) -> QueryFields<'_> {
        QueryFields {
            id: &self.id,
            parent: Some(&self.parent),
            source: &self.source,
            categories: &self.categories,
            storage: &self.storage,
            kind: &self.kind,
            evidence_status: &self.evidence_status,
            dependencies: &self.dependencies,
            is_palette: self.kind == "palette-record",
            is_animation: matches!(
                self.kind.as_str(),
                "animation-program" | "animation-selection"
            ) || self
                .categories
                .iter()
                .any(|category| category == "animated-environment"),
        }
    }
}

#[derive(Serialize)]
#[serde(untagged)]
pub enum Matches<'a> {
    Resources(Vec<&'a Resource>),
    Records(Vec<&'a Record>),
}

impl Index {
    pub fn query(&self, filter: &Filter<'_>, records: bool) -> Result<Matches<'_>> {
        if let Some(category) = filter.category
            && !self.categories.iter().any(|known| known.id == category)
        {
            return Err(Error::Invalid(format!(
                "unknown category {category}; use textures categories"
            )));
        }
        Ok(if records {
            Matches::Records(
                self.records
                    .iter()
                    .filter(|record| filter.matches(*record))
                    .collect(),
            )
        } else {
            Matches::Resources(
                self.resources
                    .iter()
                    .filter(|resource| filter.matches(*resource))
                    .collect(),
            )
        })
    }
}
