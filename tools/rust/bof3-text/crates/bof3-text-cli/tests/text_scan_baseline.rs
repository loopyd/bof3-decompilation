use std::path::{Path, PathBuf};
use std::process::Command;

/// The baseline files and the scan configuration each was captured with.
const BASELINES: [(&str, &[&str]); 2] = [
    ("per-archive-scan-digests.txt", &["--no-windows"]),
    ("per-archive-scan-digests-windowed.txt", &[]),
];

// Retained digests include absolute archive paths from the shared corpus.
fn repo_root() -> PathBuf {
    let result = Command::new("git")
        .args([
            "-C",
            env!("CARGO_MANIFEST_DIR"),
            "rev-parse",
            "--path-format=absolute",
            "--git-common-dir",
        ])
        .output()
        .expect("git should locate the repository shared by its worktrees");
    assert!(
        result.status.success(),
        "could not locate the shared repository: {}",
        String::from_utf8_lossy(&result.stderr).trim()
    );
    let common = PathBuf::from(
        String::from_utf8(result.stdout)
            .expect("the repository path should be UTF-8")
            .trim(),
    );
    let root = common
        .parent()
        .expect("the common Git directory should have a parent")
        .to_path_buf();
    assert!(
        root.join("out").is_dir() && root.join("tools/rust/bof3-text").is_dir(),
        "the shared corpus repository {} is missing its expected directories",
        root.display()
    );
    root
}

fn corpus() -> PathBuf {
    let path = repo_root().join("out").join("extracted").join("BIN");
    assert!(
        path.is_dir(),
        "the extracted corpus {} is missing; extract the archive tree first",
        path.display()
    );
    path
}

/// Every archive under a directory, in a stable order.
fn archives(root: &Path) -> Vec<PathBuf> {
    let mut found = Vec::new();
    let mut pending = vec![root.to_path_buf()];
    while let Some(directory) = pending.pop() {
        for entry in std::fs::read_dir(&directory)
            .unwrap_or_else(|error| panic!("{}: {error}", directory.display()))
        {
            let path = entry.expect("a readable directory entry").path();
            if path.is_dir() {
                pending.push(path);
            } else if path.extension().is_some_and(|kind| kind == "EMI") {
                found.push(path);
            }
        }
    }
    found.sort();
    found
}

/// The retained `digest  path` lines of one baseline file.
fn retained(name: &str) -> Vec<(String, String)> {
    let path = repo_root().join("out").join("text-format").join(name);
    let text = std::fs::read_to_string(&path).unwrap_or_else(|error| {
        panic!(
            "the retained baseline {} is missing ({error}); capture it before comparing",
            path.display()
        )
    });
    let mut rows: Vec<(String, String)> = text
        .lines()
        .filter(|line| !line.trim().is_empty())
        .map(|line| {
            let (digest, file) = line
                .split_once("  ")
                .expect("a baseline line is `digest  path`");
            (digest.to_string(), file.to_string())
        })
        .collect();
    assert!(!rows.is_empty(), "the retained baseline {name} is empty");
    rows.sort_by(|left, right| left.1.cmp(&right.1));
    rows
}

/// The SHA-256 of one archive's scan output, in the script's digest form.
fn digest(archive: &Path, flags: &[&str]) -> String {
    let result = Command::new(env!("CARGO_BIN_EXE_bof3-text"))
        .arg("scan")
        .arg(archive)
        .arg("--json")
        .args(flags)
        .current_dir(repo_root())
        .output()
        .expect("the built binary should run");
    assert!(
        result.status.success(),
        "{} failed: {}",
        archive.display(),
        String::from_utf8_lossy(&result.stderr).trim()
    );
    bof3_text::sha256_hex(&result.stdout)
}

#[test]
fn every_archive_scans_byte_identically_to_the_retained_baseline() {
    let root = repo_root();
    let found = archives(&corpus());
    assert!(found.len() > 100, "only {} archives found", found.len());
    for (name, flags) in BASELINES {
        let expected = retained(name);
        assert_eq!(
            expected.len(),
            found.len(),
            "{name}: the corpus changed ({} retained, {} found)",
            expected.len(),
            found.len()
        );
        // 880 archives × 2 modes serialised takes minutes; eight workers keep the comparison honest and
        // the suite usable.
        let workers = 8usize;
        let mut observed: Vec<(String, String)> = Vec::new();
        // Relative names are computed before the workers start, so a worker only needs a slice.
        let targets: Vec<(PathBuf, String)> = found
            .iter()
            .map(|archive| {
                let relative = archive
                    .strip_prefix(&root)
                    .unwrap_or(archive)
                    .to_string_lossy()
                    .replace('\\', "/");
                (archive.clone(), relative)
            })
            .collect();
        std::thread::scope(|scope| {
            let handles: Vec<_> = targets
                .chunks(targets.len().div_ceil(workers).max(1))
                .map(|slice| {
                    scope.spawn(move || {
                        slice
                            .iter()
                            .map(|(archive, relative)| (digest(archive, flags), relative.clone()))
                            .collect::<Vec<_>>()
                    })
                })
                .collect();
            for handle in handles {
                observed.extend(handle.join().expect("a scan worker failed"));
            }
        });
        observed.sort_by(|left, right| left.1.cmp(&right.1));
        let drifted: Vec<&(String, String)> = expected
            .iter()
            .zip(observed.iter())
            .filter(|(want, got)| want != got)
            .map(|(_, got)| got)
            .collect();
        assert!(
            drifted.is_empty(),
            "{name}: {} archive(s) no longer scan identically, e.g. {:?}",
            drifted.len(),
            drifted.iter().take(3).collect::<Vec<_>>()
        );
    }
}
