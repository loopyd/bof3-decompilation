use crate::{
    AudioError, AudioErrorKind, AudioResult, Result,
    catalog::SourceInput,
    document::manifest::{self, Element},
};
use std::collections::{BTreeMap, btree_map::Entry};

#[derive(Debug, PartialEq, Eq)]
pub struct Member {
    pub name: String,
    pub bytes: Vec<u8>,
}

impl Member {
    pub fn input(&self) -> SourceInput<'_> {
        SourceInput {
            name: &self.name,
            bytes: &self.bytes,
        }
    }
}

#[derive(Debug)]
pub struct Delivery<T> {
    pub report: T,
    pub files: Vec<Member>,
}

fn validate(name: &str) -> AudioResult<()> {
    if name.contains(['\\', ':'])
        || name.chars().any(char::is_control)
        || name.split('/').any(|part| matches!(part, "" | "." | ".."))
    {
        return Err(AudioError::invalid(format!(
            "manifest path must be relative and confined: {name:?}"
        )));
    }
    Ok(())
}

fn check_tree<'a>(names: impl Iterator<Item = &'a str>) -> AudioResult<()> {
    let known = names.collect::<std::collections::BTreeSet<_>>();
    for &name in &known {
        if let Some((offset, _)) = name
            .match_indices('/')
            .find(|&(offset, _)| known.contains(&name[..offset]))
        {
            return Err(AudioError::new(
                AudioErrorKind::Conflict,
                format!(
                    "member {} also names a directory in {name}",
                    &name[..offset]
                ),
            ));
        }
    }
    Ok(())
}

pub(crate) fn resolve(document: &str, reference: &str) -> AudioResult<String> {
    let mut components: Vec<_> = document.split('/').collect();
    components.pop();
    for part in reference.split('/') {
        match part {
            ".." => {
                components.pop().ok_or_else(|| {
                    AudioError::invalid(format!(
                        "{document}: manifest path escapes extraction root: {reference:?}"
                    ))
                })?;
            }
            "." | "" => {
                return Err(AudioError::invalid(format!(
                    "{document}: invalid relative path {reference:?}"
                )));
            }
            _ => {
                validate(part)?;
                components.push(part);
            }
        }
    }
    let name = components.join("/");
    validate(&name)?;
    Ok(name)
}

pub(crate) struct Inputs<'a>(BTreeMap<&'a str, &'a [u8]>);

impl<'a> Inputs<'a> {
    pub(crate) fn new(members: &[SourceInput<'a>]) -> AudioResult<Self> {
        let mut files = BTreeMap::new();
        for member in members {
            validate(member.name)?;
            if files.insert(member.name, member.bytes).is_some() {
                return Err(AudioError::new(
                    AudioErrorKind::Conflict,
                    format!("duplicate member {}", member.name),
                ));
            }
        }
        check_tree(files.keys().copied())?;
        Ok(Self(files))
    }

    pub(crate) fn contains(&self, name: &str) -> bool {
        self.0.contains_key(name)
    }

    pub(crate) fn take(&mut self, path: &str) -> AudioResult<&'a [u8]> {
        self.0.remove(path).ok_or_else(|| {
            AudioError::new(
                AudioErrorKind::NotFound,
                format!("missing or multiply referenced member {path}"),
            )
        })
    }

    pub(crate) fn xml(&mut self, path: &str) -> Result<Element> {
        let bytes = self.take(path)?;
        let text = std::str::from_utf8(bytes).map_err(|e| format!("{path}: {e}"))?;
        manifest::parse(text, Default::default()).map_err(|cause| {
            AudioError::with_source(
                AudioErrorKind::InvalidInput,
                format!("{path}: {cause}"),
                cause,
            )
            .into()
        })
    }

    pub(crate) fn finish(self) -> AudioResult<()> {
        if let Some((name, _)) = self.0.first_key_value() {
            return Err(AudioError::new(
                AudioErrorKind::Conflict,
                format!("unreferenced member {name}"),
            ));
        }
        Ok(())
    }
}

#[derive(Default)]
pub(crate) struct Outputs(BTreeMap<String, Vec<u8>>);

impl Outputs {
    pub(crate) fn add(
        &mut self,
        name: impl Into<String>,
        bytes: impl Into<Vec<u8>>,
    ) -> AudioResult<()> {
        let name = name.into();
        validate(&name)?;
        match self.0.entry(name) {
            Entry::Vacant(slot) => {
                slot.insert(bytes.into());
                Ok(())
            }
            Entry::Occupied(slot) => Err(AudioError::new(
                AudioErrorKind::Conflict,
                format!("duplicate output {}", slot.key()),
            )),
        }
    }

    pub(crate) fn finish<T>(self, report: T) -> AudioResult<Delivery<T>> {
        check_tree(self.0.keys().map(String::as_str))?;
        let files = self
            .0
            .into_iter()
            .map(|(name, bytes)| Member { name, bytes })
            .collect();
        Ok(Delivery { report, files })
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn references_may_reach_their_own_root_but_never_a_sibling_set() {
        assert_eq!(
            resolve("xa/one/xa.xml", "../../sources/source.xml").unwrap(),
            "sources/source.xml"
        );
        for value in [
            "../../../escape",
            "/absolute",
            "C:/other",
            "a\\b",
            "a/./b",
            "a//b",
            "invalid\0",
        ] {
            assert!(resolve("xa/one/xa.xml", value).is_err(), "{value:?}");
            assert!(
                Inputs::new(&[SourceInput {
                    name: value,
                    bytes: &[]
                }])
                .is_err()
            );
        }
    }

    #[test]
    fn inputs_bind_every_member_exactly_once() {
        let file = SourceInput {
            name: "file.wav",
            bytes: &[1, 2],
        };
        assert!(Inputs::new(&[file, file]).is_err());
        assert!(Inputs::new(&[file]).unwrap().finish().is_err());
        let mut files = Inputs::new(&[file]).unwrap();
        assert_eq!(files.take("file.wav").unwrap(), &[1, 2]);
        assert_eq!(
            files.take("file.wav").unwrap_err().kind(),
            AudioErrorKind::NotFound
        );
        files.finish().unwrap();
    }

    #[test]
    fn a_late_output_collision_cannot_return_a_partial_tree() {
        let mut outputs = Outputs::default();
        outputs.add("file/one", vec![1]).unwrap();
        assert!(outputs.add("file/one", vec![2]).is_err());
        outputs.add("file", vec![3]).unwrap();
        assert_eq!(
            outputs.finish(()).unwrap_err().kind(),
            AudioErrorKind::Conflict
        );
    }
}
