use crate::{Result, inputs};
use bof3_audio::{development::Player, interchange::Member};
use std::path::{Component, Path};

fn member(path: &Path, maximum: u64) -> Result<Member> {
    Ok(Member {
        name: inputs::name(path)?.to_owned(),
        bytes: inputs::read_bounded(path, maximum)?,
    })
}

pub(super) fn prepare(sheet: &Path) -> Result<Player> {
    let source = member(sheet, 8192)?;
    let lines: Vec<_> = std::str::from_utf8(&source.bytes)?
        .lines()
        .map(str::trim)
        .filter(|line| !line.is_empty())
        .collect();
    let [
        data,
        "TRACK 01 MODE2/2352",
        "INDEX 01 00:00:00",
        cdda,
        "TRACK 02 AUDIO",
        "INDEX 00 00:00:00",
        "INDEX 01 00:02:00",
    ] = lines.as_slice()
    else {
        return Err("vocal compile: expected the original two-file US raw CUE layout".into());
    };
    let root = sheet.parent().unwrap_or(Path::new("."));
    let data = root.join(track_name(data)?);
    let cdda = root.join(track_name(cdda)?);

    Ok(Player::Vocal {
        sheet: source,
        data: member(&data, 442_938_048)?,
        audio: member(&cdda, 37_396_800)?,
    })
}

fn track_name(line: &str) -> Result<&str> {
    let name = line
        .strip_prefix("FILE \"")
        .and_then(|rest| rest.strip_suffix("\" BINARY"))
        .ok_or("vocal compile: expected a quoted BINARY track file")?;
    let mut parts = Path::new(name).components();
    if !matches!(parts.next(), Some(Component::Normal(part)) if part == name)
        || parts.next().is_some()
        || name.contains(['"', '\\', '\0'])
    {
        return Err("vocal compile: track file must be a name beside the CUE sheet".into());
    }
    Ok(name)
}
