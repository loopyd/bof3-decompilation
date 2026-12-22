use super::{Inputs, originals};
use bof3_objects::{
    SCHEMA,
    interchange::{self, Edits, Package},
    reconstruct, verification,
};
use bof3_textures::{
    interchange::{Stage, read_member},
    targets::{MAX_FILE_BYTES, files},
};
use std::{
    collections::BTreeMap,
    path::{Path, PathBuf},
};

type Result<T> = std::result::Result<T, Box<dyn std::error::Error>>;
pub enum Action {
    Export(PathBuf),
    Import(PathBuf, PathBuf),
    Verify(PathBuf, PathBuf, Vec<String>),
}

fn check_path(path: &Path) -> Result<()> {
    for parent in path.ancestors().filter(|p| !p.as_os_str().is_empty()) {
        if parent.symlink_metadata()?.is_symlink() {
            return Err(format!("symlink refused: {}", parent.display()).into());
        }
    }
    Ok(())
}

fn read_package(path: &Path) -> Result<(Package, Vec<u8>)> {
    check_path(path)?;
    let manifest = read_member(path, "objects.json", 512 << 20)?;
    let edits = read_member(path, "edits.json", 16 << 20)?;
    let mut blobs = BTreeMap::new();
    if path.join("blobs").symlink_metadata().is_ok() {
        check_path(&path.join("blobs"))?;
        for entry in std::fs::read_dir(path.join("blobs"))? {
            if entry?.file_name() != "000000.bin" {
                return Err("unexpected blob".into());
            }
            let id = "blobs/000000.bin";
            blobs.insert(id.into(), read_member(path, id, 512 << 20)?);
        }
    }
    Ok((Package { manifest, blobs }, edits))
}

fn compare(
    sources: &[(&str, &[u8])],
    package: &Package,
    edits: &[u8],
    root: &Path,
    required: &[String],
) -> Result<verification::Report> {
    check_path(root)?;
    let data = sources
        .iter()
        .map(|(name, _)| Ok((name.to_string(), read_member(root, name, MAX_FILE_BYTES)?)))
        .collect::<Result<BTreeMap<_, _>>>()?;
    let views = data
        .iter()
        .map(|(name, v)| (name.clone(), v.as_slice()))
        .collect();
    Ok(verification::verify(
        sources, package, edits, &views, required,
    )?)
}

pub fn synthetic(inputs: Inputs, candidate: &Path) -> Result<()> {
    let [baseline] = inputs.paths.as_slice() else {
        return Err("expected one generated quad".into());
    };
    check_path(baseline)?;
    check_path(candidate)?;
    let doc = verification::synthetic_quad(
        &files::read_bounded(baseline, 40)?,
        &files::read_bounded(candidate, 40)?,
    )?;
    report(&doc, inputs.json)
}

fn report(doc: &verification::Report, json: bool) -> Result<()> {
    if json {
        println!("{}", serde_json::to_string(doc)?);
    } else {
        println!("origin={} scope={}", doc.origin, doc.scope);
        for (id, s) in &doc.sources {
            println!(
                "{id} structure={:?} identity={:?} dependencies={:?} equality={:?} edits={:?} preservation={:?}",
                s.structure,
                s.identity,
                s.dependencies,
                s.equality,
                s.intended_edits,
                s.preservation
            );
            if !s.missing.is_empty() {
                println!("missing {:?}", s.missing)
            }
            if let Some(m) = &s.mismatch {
                println!(
                    "byte {} expected {:?} observed {:?}",
                    m.offset, m.expected, m.observed
                )
            }
        }
    }
    if !doc.accepted {
        return Err("verification failed".into());
    }
    Ok(())
}

fn publish_checked<T>(stage: Stage, validate: impl FnOnce(&Path) -> Result<T>) -> Result<T> {
    let checked = validate(stage.directory())?;
    stage.publish()?;
    Ok(checked)
}

pub fn run(inputs: Inputs, action: Action) -> Result<()> {
    let mut roots: Vec<_> = inputs.paths.iter().map(|p| p.as_path()).collect();
    for root in &roots {
        check_path(root)?;
    }
    let paths = originals(&inputs)?;
    let data = paths
        .into_iter()
        .map(|(name, path)| Ok((name, files::read_bounded(&path, MAX_FILE_BYTES)?)))
        .collect::<Result<BTreeMap<_, _>>>()?;
    let sources: Vec<_> = data
        .iter()
        .map(|(id, v)| (id.as_str(), v.as_slice()))
        .collect();
    match action {
        Action::Export(output) => {
            let stage = Stage::with_inputs(&output, &roots)?;
            let package = interchange::export(&sources)?;
            let edits = Edits {
                schema: SCHEMA.into(),
                manifest_sha256: package.digest(),
                edits: Vec::new(),
            };
            stage.write("objects.json", &package.manifest)?;
            stage.write("edits.json", &serde_json::to_vec(&edits)?)?;
            for (id, b) in &package.blobs {
                stage.write(id, b)?;
            }
            publish_checked(stage, |root| {
                let (reopened, blank) = read_package(root)?;
                if package != reopened || !Edits::read(&blank, &reopened.manifest)?.edits.is_empty()
                {
                    return Err("export read-back failed".into());
                }
                Ok(())
            })?;
            if inputs.json {
                println!(
                    "{}",
                    serde_json::json!({"schema":SCHEMA,"manifest_sha256":package.digest(),"sources":data.len()})
                )
            } else {
                println!("exported {} sources to {}", data.len(), output.display())
            }
        }
        Action::Import(path, output) => {
            roots.push(&path);
            let stage = Stage::with_inputs(&output, &roots)?;
            let (package, edits) = read_package(&path)?;
            for (name, result) in reconstruct::import(&sources, &package, &edits)? {
                stage.write(&name, &result.bytes)?;
            }
            let doc = publish_checked(stage, |root| {
                let doc = compare(&sources, &package, &edits, root, &[])?;
                if !doc.accepted {
                    return report(&doc, inputs.json).map(|()| doc);
                }
                Ok(doc)
            })?;
            report(&doc, inputs.json)?;
        }
        Action::Verify(path, candidate, required) => {
            let (package, edits) = read_package(&path)?;
            let doc = compare(&sources, &package, &edits, &candidate, &required)?;
            report(&doc, inputs.json)?;
        }
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::fs;

    #[test]
    fn second_member_fails_before_publication() -> Result<()> {
        let root = std::env::temp_dir().join(format!("bof3-objects-stage-{}", std::process::id()));
        fs::create_dir(&root)?;
        let input = root.join("input");
        fs::create_dir(&input)?;
        fs::write(input.join("original"), b"original")?;
        let dest = root.join("result");
        assert!(Stage::new(&input.join("nested"), &input).is_err());
        let stage = Stage::new(&dest, &input)?;
        let temp = stage.directory().to_owned();
        stage.write("first", b"first")?;
        stage.write("second", b"second")?;
        fs::write(temp.join("second"), b"broken")?;
        let error = publish_checked(stage, |dir| {
            for name in ["first", "second"] {
                if read_member(dir, name, 32)? != name.as_bytes() {
                    return Err(format!("mismatch {name}").into());
                }
            }
            Ok(())
        })
        .unwrap_err();
        assert_eq!(error.to_string(), "mismatch second");
        assert!(!dest.try_exists()? && !temp.try_exists()?);
        fs::write(&dest, b"occupied")?;
        assert!(Stage::new(&dest, &input).is_err());
        assert_eq!(fs::read(&dest)?, b"occupied");
        assert_eq!(fs::read(input.join("original"))?, b"original");
        #[cfg(unix)]
        {
            let alias = root.join("link");
            std::os::unix::fs::symlink(&input, &alias)?;
            assert!(check_path(&alias.join("original")).is_err());
        }
        fs::remove_dir_all(root)?;
        Ok(())
    }
}
