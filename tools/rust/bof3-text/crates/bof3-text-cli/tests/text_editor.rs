use bof3_text::{
    ErrorKind, Result, analysis,
    catalog::{Layout, Selector, Source, select},
    interchange::{export, repack},
    verification::verify,
};
use serde_json::Value;
use std::{
    fs,
    path::{Path, PathBuf},
    process::{Command, Output},
};

struct Scratch(PathBuf);
impl Scratch {
    fn new(name: &str) -> Self {
        let path =
            std::env::temp_dir().join(format!("bof3-text-edit-{name}-{}", std::process::id()));
        fs::create_dir(&path).unwrap();
        Self(path)
    }
    fn file(&self, name: &str) -> PathBuf {
        self.0.join(name)
    }
    fn clean(&self) {
        assert!(fs::read_dir(&self.0).unwrap().all(|entry| {
            !entry
                .unwrap()
                .file_name()
                .to_string_lossy()
                .starts_with(".bof3-text-")
        }));
    }
}
impl Drop for Scratch {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.0);
    }
}

fn root() -> &'static Path {
    Path::new(env!("CARGO_MANIFEST_DIR"))
        .ancestors()
        .nth(5)
        .unwrap()
}

fn run(args: &[&str], success: bool) -> Output {
    let output = Command::new(env!("CARGO_BIN_EXE_bof3-text"))
        .current_dir(root())
        .arg("--json")
        .args(args)
        .output()
        .unwrap();
    assert_eq!(
        output.status.success(),
        success,
        "{args:?}: {}",
        String::from_utf8_lossy(&output.stderr)
    );
    output
}

fn path(path: &Path) -> &str {
    path.to_str().unwrap()
}

const AREA: &str = "out/extracted/BIN/WORLD00/AREA000.EMI";
const GAME: &str = "out/extracted/BIN/ETC/GAME.EMI";

#[test]
fn editable_layouts_exchange_one_byte_edits_and_reject_changed_references() -> Result<()> {
    let scratch = Scratch::new("layouts");
    let cases: [(_, _, _, &[&str], _); 7] = [
        (AREA, Layout::Dialogue, Some(11), &["-e", "11"], "Spring"),
        (
            "out/extracted/BIN/BATTLE/BATTLE.EMI",
            Layout::Battle,
            Some(11),
            &["-e", "11"],
            "You",
        ),
        (AREA, Layout::MonsterNames, Some(10), &["-e", "10"], ""),
        (
            GAME,
            Layout::Inline,
            Some(0),
            &["-e", "0", "--layout", "inline"],
            "ITEM",
        ),
        (
            GAME,
            Layout::RecordNames,
            Some(0),
            &["--layout", "record-names"],
            "Nothing",
        ),
        (
            "out/extracted/SLUS_004.22",
            Layout::ExecutableAscii,
            None,
            &[],
            "EXCEPTION",
        ),
        (
            "out/extracted/LOGO/LOGO.EXE",
            Layout::ExecutableAscii,
            None,
            &[],
            "VSync",
        ),
    ];
    for (case, (name, layout, entry, args, needle)) in cases.into_iter().enumerate() {
        let bytes = fs::read(root().join(name))?;
        let source = Source::new(name, &bytes)?;
        let selector = Selector {
            entry,
            layout: Some(layout),
            ..Default::default()
        };
        let selection = select(&[source], &selector)?;
        let analysis = analysis::analyze(&selection)?;
        let first = &analysis.rows[0];
        let offset = first.file_offset.unwrap();
        let target = scratch.file(&format!("{case}.json"));
        let output = scratch.file(&format!("{case}.bin"));
        let mut command = vec!["extract", name, "-o", path(&target)];
        command.extend_from_slice(args);
        run(&command, true);
        let exported = fs::read(&target)?;
        assert_eq!(exported, export(&selection)?);
        assert_eq!(repack(source, &exported)?, bytes);
        let mut edit: Value = serde_json::from_slice(&exported)?;
        if matches!(layout, Layout::Inline | Layout::ExecutableAscii) {
            let mut wrong = edit.clone();
            wrong["strings"][0]["references"][0] = serde_json::json!(0);
            let error = repack(source, &serde_json::to_vec(&wrong)?).unwrap_err();
            assert!(matches!(
                error.kind(),
                ErrorKind::Stale | ErrorKind::InvalidInput
            ));
        }
        let row = if layout.bank_class().is_some() {
            &mut edit["banks"][0][0]
        } else if matches!(layout, Layout::MonsterNames | Layout::RecordNames) {
            &mut edit["names"][0]
        } else {
            &mut edit["strings"][0]
        };
        let mut text = row["text"].as_str().unwrap().to_owned();
        let at = text.find(needle).unwrap();
        text.replace_range(at..at + usize::from(!needle.is_empty()), "X");
        row["text"] = text.clone().into();
        let changed = serde_json::to_vec(&edit)?;
        fs::write(&target, &changed)?;
        run(
            &[
                "pack",
                "--original",
                name,
                "--text",
                path(&target),
                "-o",
                path(&output),
            ],
            true,
        );
        let rebuilt = fs::read(output)?;
        assert_eq!(rebuilt, repack(source, &changed)?);
        assert!(verify(source, &changed, &rebuilt)?.matches);
        let differences: Vec<_> = bytes
            .iter()
            .zip(&rebuilt)
            .enumerate()
            .filter(|(_, (a, b))| a != b)
            .map(|(i, _)| i)
            .collect();
        assert_eq!(differences.len(), 1, "{name} {layout:?}");
        assert!((offset..offset + first.capacity).contains(&differences[0]));
        let updated = Source::new(name, &rebuilt)?;
        let selected = select(&[updated], &selector)?;
        assert_eq!(analysis::analyze(&selected)?.rows[0].text, text);
        assert_eq!(fs::read(root().join(name))?, bytes);
    }
    scratch.clean();
    Ok(())
}

fn archive() -> Vec<u8> {
    let mut bytes = vec![0; 4096];
    bytes[0] = 1;
    bytes[8..16].copy_from_slice(b"MATH_TBL");
    bytes[16] = 8;
    bytes[20..24].copy_from_slice(&0x8001_0000u32.to_le_bytes());
    bytes[2048..2056].copy_from_slice(&[4, 0, 6, 0, b'A', 0, b'B', 0]);
    bytes
}

#[test]
fn aliases_collisions_and_late_members_never_replace_a_destination() -> Result<()> {
    let scratch = Scratch::new("publish");
    let originals = scratch.file("originals");
    fs::create_dir(&originals)?;
    let source = originals.join("A.EMI");
    let bytes = archive();
    fs::write(&source, &bytes)?;
    let existing = scratch.file("existing.json");
    fs::write(&existing, b"previous")?;
    let hard = scratch.file("alias.json");
    fs::hard_link(&source, &hard)?;
    for output in [&source, &existing, &hard] {
        run(&["extract", path(&source), "-o", path(output)], false);
    }
    #[cfg(unix)]
    {
        use std::os::unix::fs::symlink;
        let link = scratch.file("symlink");
        symlink(&source, &link)?;
        run(&["extract", path(&source), "-o", path(&link)], false);
        let linked = scratch.file("linked-parent");
        symlink(&originals, &linked)?;
        run(
            &["extract", path(&source), "-o", path(&linked.join("out"))],
            false,
        );
        assert!(!originals.join("out").exists());
    }
    fs::write(originals.join("Z.EMI"), b"invalid")?;
    let output = scratch.file("export");
    let result = run(
        &[
            "extract-corpus",
            "--root",
            path(&originals),
            "-o",
            path(&output),
        ],
        false,
    );
    let report: Value = serde_json::from_slice(&result.stdout)?;
    assert_eq!(report["failures"], 1);
    assert_eq!(report["exported"], 0);
    assert!(!output.exists());
    assert_eq!(fs::read(&source)?, bytes);
    assert_eq!(fs::read(&hard)?, bytes);
    assert_eq!(fs::read(&existing)?, b"previous");
    scratch.clean();
    Ok(())
}

#[test]
fn check_is_read_only_and_search_repairs_a_content_only_change() -> Result<()> {
    let scratch = Scratch::new("freshness");
    let dir = scratch.file("sources");
    fs::create_dir(&dir)?;
    let source = dir.join("A.EMI");
    let mut bytes = archive();
    fs::write(&source, &bytes)?;
    let index = scratch.file("index.json");
    let command = |args: &[&str], ok| {
        let mut options = vec!["--no-payloads", "--no-vocabulary", "--no-readable"];
        options.extend_from_slice(args);
        options.extend_from_slice(&["--root", path(&dir), "--no-windows"]);
        run(&options, ok)
    };
    command(&["build-index", "--out", path(&index)], true);
    let before = fs::read(&index)?;
    let modified = source.metadata()?.modified()?;
    bytes[2052] = b'C';
    fs::write(&source, &bytes)?;
    fs::File::open(&source)?.set_modified(modified)?;
    command(&["build-index", "--out", path(&index), "--check"], false);
    assert_eq!(before, fs::read(&index)?);
    let output = command(&["search", "--index", path(&index), "--grep", "C"], true);
    let report: Value = serde_json::from_slice(&output.stdout)?;
    assert_eq!(report["regenerated"], true);
    assert_eq!(report["matched"], 1);
    assert_eq!(report["results"][0]["match_offset"], 2052);
    assert_ne!(before, fs::read(&index)?);
    scratch.clean();
    Ok(())
}

#[test]
fn empty_layout_index_is_distinct_from_a_malformed_source() -> Result<()> {
    let scratch = Scratch::new("index");
    let input = scratch.file("layout.EMI");
    let mut bytes = archive();
    bytes[20..24].fill(0);
    fs::write(&input, &bytes)?;
    let output = run(&["index", path(&input)], true);
    let result: Value = serde_json::from_slice(&output.stdout)?;
    assert_eq!(result["entries"], serde_json::json!([]));
    assert_eq!(result["status"], "no-verified-layout");
    assert_eq!(result["archive_sha256"], bof3_text::sha256_hex(&bytes));
    run(&["index", path(&input), "--entry", "0"], false);
    fs::write(&input, b"invalid")?;
    run(&["index", path(&input)], false);
    Ok(())
}
