use super::Result;
use bof3_audio::interchange::Member;
use std::{fs, path::Path};

pub fn archives(root: &Path) -> Result<Vec<Member>> {
    let mut paths = vec![root.to_owned()];
    let mut members = Vec::new();
    while let Some(path) = paths.pop() {
        for entry in fs::read_dir(path)? {
            let entry = entry?;
            let kind = entry.file_type()?;
            let path = entry.path();
            if kind.is_dir() {
                paths.push(path);
            } else if !kind.is_file() {
                return Err(format!("expected file or directory at {}", path.display()).into());
            } else if path
                .extension()
                .is_some_and(|ext| ext.eq_ignore_ascii_case("emi"))
            {
                let name = path
                    .strip_prefix(root)?
                    .to_str()
                    .ok_or("archive name must be UTF-8")?
                    .to_owned();
                members.push(Member {
                    name,
                    bytes: fs::read(&path)?,
                });
            }
        }
    }
    members.sort_unstable_by(|a, b| a.name.cmp(&b.name));
    Ok(members)
}
