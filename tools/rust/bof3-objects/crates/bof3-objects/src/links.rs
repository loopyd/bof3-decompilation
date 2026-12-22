use crate::catalog::{Archive, Error};
use serde::Serialize;
use std::collections::{BTreeMap, BTreeSet};

#[derive(Clone, Copy, Debug, Eq, PartialEq, Serialize)]
#[serde(rename_all = "kebab-case")]
pub enum Role {
    Parent,
    Motion,
    Deformation,
    Mesh,
    Quad,
    Texture,
    Palette,
    Unknown,
}

#[derive(Debug, Serialize)]
pub struct Link<'a> {
    pub consumer: &'a str,
    pub target: Option<&'a str>,
    pub role: Role,
    pub evidence: &'a str,
}

#[derive(Debug, Default, Serialize)]
pub struct Dependencies<'a> {
    pub consumers: BTreeMap<&'a str, Vec<Link<'a>>>,
    pub unresolved: Vec<Link<'a>>,
}

impl<'a> Dependencies<'a> {
    fn resolve(
        nodes: &BTreeSet<String>,
        links: impl Iterator<Item = Link<'a>>,
    ) -> Result<Self, Error> {
        let mut graph = Self::default();
        let mut parents = BTreeMap::new();
        for link in links {
            let Some(target) = link
                .target
                .filter(|id| nodes.contains(*id) && link.role != Role::Unknown)
            else {
                graph.unresolved.push(link);
                continue;
            };
            if link.role == Role::Parent && parents.insert(link.consumer, target).is_some() {
                return Err(Error::Inconsistent);
            }
            graph.consumers.entry(target).or_default().push(link);
        }
        let mut visited = BTreeSet::new();
        for mut node in parents.keys().copied() {
            let mut path = BTreeSet::new();
            while !visited.contains(node) {
                if !path.insert(node) {
                    return Err(Error::ParentCycle(node.into()));
                }
                let Some(parent) = parents.get(node) else {
                    break;
                };
                node = parent;
            }
            visited.extend(path);
        }
        Ok(graph)
    }
}

pub fn dependencies(archives: &[Archive]) -> Result<Dependencies<'_>, Error> {
    let mut nodes = BTreeSet::new();
    for archive in archives {
        for entry in &archive.entries {
            let id = format!(
                "{}:{}#entry-{:03}",
                archive.profile, archive.name, entry.index
            );
            if !nodes.insert(id) {
                return Err(Error::Inconsistent);
            }
            for object in &entry.objects {
                if !nodes.insert(object.record.id.clone()) {
                    return Err(Error::Inconsistent);
                }
            }
        }
    }
    let links = archives
        .iter()
        .flat_map(|a| &a.entries)
        .flat_map(|e| &e.objects)
        .flat_map(|o| {
            o.record.dependencies.iter().map(|d| Link {
                consumer: &o.record.id,
                target: d.target.as_deref(),
                evidence: &d.status,
                role: match d.kind.as_str() {
                    "parent" => Role::Parent,
                    "motion" => Role::Motion,
                    "deformation" => Role::Deformation,
                    "mesh" => Role::Mesh,
                    "mesh-quad" => Role::Quad,
                    "texture" => Role::Texture,
                    "palette" => Role::Palette,
                    _ => Role::Unknown,
                },
            })
        });
    Dependencies::resolve(&nodes, links)
}

#[cfg(test)]
mod tests {
    use super::*;
    fn link(consumer: &'static str, target: &'static str, role: Role) -> Link<'static> {
        Link {
            consumer,
            target: Some(target),
            role,
            evidence: "conditional",
        }
    }
    #[test]
    fn shared_resources_do_not_substitute_for_missing_ids() {
        let nodes = ["p", "other", "q"].map(String::from).into();
        let links = [
            link("a", "p", Role::Palette),
            link("b", "p", Role::Palette),
            link("c", "absent", Role::Palette),
            link("a", "q", Role::Quad),
            link("b", "q", Role::Quad),
        ];
        let graph = Dependencies::resolve(&nodes, links.into_iter()).unwrap();
        assert_eq!(
            graph.consumers["p"]
                .iter()
                .map(|e| e.consumer)
                .collect::<Vec<_>>(),
            ["a", "b"]
        );
        assert_eq!(graph.consumers["q"].len(), 2);
        assert_eq!(graph.unresolved.len(), 1);
        assert_eq!(graph.unresolved[0].consumer, "c");
    }
    #[test]
    fn parent_cycles_are_invalid() {
        let nodes = ["a", "b"].map(String::from).into();
        let links = [link("a", "b", Role::Parent), link("b", "a", Role::Parent)];
        assert!(matches!(
            Dependencies::resolve(&nodes, links.into_iter()),
            Err(Error::ParentCycle(_))
        ));
    }
}
