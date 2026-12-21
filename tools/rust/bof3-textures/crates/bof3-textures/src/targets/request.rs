use serde::{Deserialize, Serialize};
use std::collections::BTreeSet;

use super::{AnimationContext, FrameContext, PartyOrder, RELEASE};
use crate::{Error, Result};

#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Selector {
    Id(String),
    Location {
        source: String,
        entry: Option<usize>,
        offset: u64,
        length: u64,
    },
}

impl Selector {
    pub fn parse(
        target: String,
        entry: Option<usize>,
        offset: Option<u64>,
        length: Option<u64>,
    ) -> Result<Self> {
        match (target.contains('#'), entry, offset, length) {
            (true, None, None, None) => {
                resource_source(&target)?;
                Ok(Self::Id(target))
            }
            (true, ..) => Err(Error::Invalid(
                "catalog IDs cannot be combined with entry, offset or length".into(),
            )),
            (false, entry, Some(offset), Some(length))
                if length > 0 && offset.checked_add(length).is_some() =>
            {
                Ok(Self::Location {
                    source: target,
                    entry,
                    offset,
                    length,
                })
            }
            _ => Err(Error::Invalid(
                "a source location needs a file offset and a nonzero length within the file".into(),
            )),
        }
    }

    pub fn source(&self) -> Result<&str> {
        match self {
            Self::Id(id) => resource_source(id),
            Self::Location { source, .. } => Ok(source),
        }
    }
}

fn resource_source(id: &str) -> Result<&str> {
    let Some((release, qualified)) = id.split_once(':') else {
        return Err(Error::Invalid(format!(
            "expected qualified graphics ID, got {id:?}"
        )));
    };
    if release != RELEASE {
        return Err(Error::UnsupportedRelease(format!(
            "expected {RELEASE}, got {release:?}"
        )));
    }
    qualified
        .split_once('#')
        .map(|(source, _)| source)
        .ok_or_else(|| Error::Invalid(format!("missing resource in {id}")))
}

#[derive(Clone, Debug, Default, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields, default)]
pub struct Still {
    #[serde(skip_serializing_if = "Option::is_none")]
    pub root: Option<usize>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub image: Option<usize>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub palette: Option<usize>,
    /// Use the stored bank image bytes as grayscale indices without binding a game palette.
    #[serde(skip_serializing_if = "std::ops::Not::not")]
    pub indices: bool,
    /// Restrict a transformation's palette view to texels read by its sprite programs.
    #[serde(skip_serializing_if = "std::ops::Not::not")]
    pub sampled: bool,
    /// Display the image's source texels sampled by the initial party draw programs.
    #[serde(skip_serializing_if = "Option::is_none")]
    pub party: Option<PartyOrder>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub bits: Option<u8>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub palette_resource: Option<String>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub first_word: Option<usize>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub texture_resource: Option<String>,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub frame: Option<usize>,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub enum View {
    Png(Still),
    Apng(AnimationContext),
}

impl View {
    pub fn extension(&self) -> &'static str {
        match self {
            Self::Png(_) => "png",
            Self::Apng(_) => "apng",
        }
    }
}

#[derive(Clone, Debug, PartialEq, Eq, Serialize, Deserialize)]
#[serde(try_from = "Arguments", into = "Arguments")]
pub struct Request {
    pub selector: Selector,
    pub view: View,
}

#[derive(Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
struct Arguments {
    target: String,
    #[serde(skip_serializing_if = "Option::is_none")]
    entry: Option<usize>,
    #[serde(skip_serializing_if = "Option::is_none")]
    offset: Option<u64>,
    #[serde(skip_serializing_if = "Option::is_none")]
    length: Option<u64>,
    image: Format,
    context: Option<Context>,
}

#[derive(Deserialize, Serialize)]
#[serde(rename_all = "lowercase")]
enum Format {
    Png,
    Apng,
}

#[derive(Deserialize, Serialize)]
#[serde(untagged)]
enum Context {
    Still(Still),
    Animated(AnimationContext),
}

impl TryFrom<Arguments> for Request {
    type Error = Error;
    fn try_from(args: Arguments) -> Result<Self> {
        let selector = Selector::parse(args.target, args.entry, args.offset, args.length)?;
        let view = match (args.image, args.context) {
            (Format::Png, None) => View::Png(Still::default()),
            (Format::Png, Some(Context::Still(context))) => View::Png(context),
            (Format::Apng, Some(Context::Animated(context))) => View::Apng(context),
            (Format::Apng, _) => {
                return Err(Error::Invalid(
                    "APNG requires animation, time base and draw context".into(),
                ));
            }
            (Format::Png, _) => {
                return Err(Error::Invalid(
                    "PNG requires a still texture context".into(),
                ));
            }
        };
        Ok(Self { selector, view })
    }
}

impl From<Request> for Arguments {
    fn from(request: Request) -> Self {
        let (target, entry, offset, length) = match request.selector {
            Selector::Id(id) => (id, None, None, None),
            Selector::Location {
                source,
                entry,
                offset,
                length,
            } => (source, entry, Some(offset), Some(length)),
        };
        let (image, context) = match request.view {
            View::Png(context) => (Format::Png, Context::Still(context)),
            View::Apng(context) => (Format::Apng, Context::Animated(context)),
        };
        Self {
            target,
            entry,
            offset,
            length,
            image,
            context: Some(context),
        }
    }
}

impl Request {
    /// Parse a bounded wire request, preserving release and selector errors.
    pub fn from_json(bytes: &[u8]) -> Result<Self> {
        if bytes.len() > super::MAX_REQUEST_BYTES {
            return Err(Error::Invalid("target request exceeds 1 MiB".into()));
        }
        serde_json::from_slice::<Arguments>(bytes)?.try_into()
    }

    pub fn source_names(&self) -> Result<Vec<&str>> {
        let source = self.selector.source()?;
        let mut required = BTreeSet::from([source]);
        match &self.view {
            View::Png(view) => {
                if source == RELEASE {
                    required.insert(crate::readers::display::command_icon::FIRST);
                }
                for id in [
                    view.texture_resource.as_deref(),
                    view.palette_resource.as_deref(),
                ]
                .into_iter()
                .flatten()
                {
                    required.insert(resource_source(id)?);
                }
            }
            View::Apng(animation) => {
                for cell in &animation.cells {
                    if let FrameContext::Resident(binding) = cell {
                        required.insert(resource_source(&binding.texture_resource)?);
                        required.insert(resource_source(&binding.palette_resource)?);
                    }
                }
            }
        }
        if required.len() > super::MAX_SOURCES {
            return Err(Error::Invalid(
                "target exceeds the supported source count".into(),
            ));
        }
        Ok(required.into_iter().collect())
    }
}
