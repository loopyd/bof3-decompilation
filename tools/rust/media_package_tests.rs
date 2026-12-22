use super::{BINARY, REQUIRED, TOOL};
use std::{
    fs::{self, File},
    hash::{BuildHasher, RandomState},
    path::{Path, PathBuf},
    process::{Command, Output},
    time::{Duration, UNIX_EPOCH},
};

struct Fixture(PathBuf);

impl Fixture {
    fn new() -> Self {
        let nonce = RandomState::new().hash_one(TOOL);
        let dir = Path::new(env!("CARGO_TARGET_TMPDIR")).join(format!("{TOOL} package {nonce}"));
        fs::create_dir(&dir).unwrap();
        let fixture = Self(dir);
        let archive = fixture.0.join("first.zip");
        checked(Command::new(BINARY).arg("package").arg(&archive));
        checked(
            Command::new("unzip")
                .arg("-q")
                .arg(&archive)
                .arg("-d")
                .arg(&fixture.0),
        );
        fixture
    }

    fn root(&self) -> PathBuf {
        self.0.join(TOOL)
    }

    fn package(&self, output: &Path) -> Command {
        let mut cmd = Command::new(BINARY);
        cmd.arg("package")
            .arg(output)
            .arg("--source-root")
            .arg(self.root());
        cmd
    }

    fn failure(&self, message: &str) {
        let destination = self.0.join("rejected.zip");
        let result = self.package(&destination).output().unwrap();
        assert!(!result.status.success());
        let error = String::from_utf8_lossy(&result.stderr);
        assert!(error.contains(message), "{error}");
        assert!(!destination.exists());
    }
}

impl Drop for Fixture {
    fn drop(&mut self) {
        fs::remove_dir_all(&self.0).unwrap();
    }
}

fn checked(cmd: &mut Command) -> Output {
    let output = cmd.output().unwrap();
    assert!(
        output.status.success(),
        "{cmd:?} failed: {}",
        String::from_utf8_lossy(&output.stderr)
    );
    output
}

#[test]
fn repackaging_changed_timestamps_excludes_private_files_and_preserves_zip_bytes() {
    let fixture = Fixture::new();
    let root = fixture.root();
    let tool = root.join("tools/rust").join(TOOL);
    let first = fixture.0.join("first.zip");
    let second = fixture.0.join("different name.zip");
    let names = checked(Command::new("unzip").arg("-Z1").arg(&first)).stdout;
    let names: Vec<_> = std::str::from_utf8(&names)
        .unwrap()
        .lines()
        .map(Path::new)
        .collect();
    assert!(names.windows(2).all(|pair| pair[0] < pair[1]));
    assert!(root.join("config/original-us-disc.json").is_file());
    assert!(root.join("tools/rust/emi-ex/src/lib.rs").is_file());
    for path in ["LICENSE", "README.md", "Cargo.lock", "rust-toolchain.toml"]
        .iter()
        .chain(REQUIRED)
    {
        assert!(tool.join(path).is_file(), "missing {path}");
    }
    if TOOL == "bof3-text" {
        assert!(
            root.join("tools/rust/bof3-textures/crates/bof3-textures/src/lib.rs")
                .is_file()
        );
        assert!(!root.join("tools/rust/bof3-audio").exists());
    }
    File::open(tool.join("Cargo.lock"))
        .unwrap()
        .set_modified(UNIX_EPOCH + Duration::from_secs(1_000_000_000))
        .unwrap();
    for path in [
        "target/artifact.rs",
        "out/export.json",
        "inputs/game.bin",
        ".env",
        "private/secret.rs",
        ".cargo/credentials.toml",
        "crates/private.rs",
    ] {
        let file = tool.join(path);
        fs::create_dir_all(file.parent().unwrap()).unwrap();
        fs::write(file, "excluded").unwrap();
    }
    let source = tool.join("crates").join(TOOL).join("src");
    for name in [
        "credentials.json",
        "private.key",
        "media.bin",
        "test.EMI",
        "private.rs",
    ] {
        fs::write(source.join(name), "excluded").unwrap();
    }
    if TOOL == "bof3-audio" {
        for extension in ["bin", "sym", "json", "o", "map", "elf", "rs"] {
            fs::write(tool.join(format!("driver/kernel.{extension}")), "excluded").unwrap();
        }
    }
    checked(fixture.package(&second).env("TZ", "Pacific/Honolulu"));
    checked(Command::new("unzip").arg("-tqq").arg(&second));
    assert!(fs::read(&first).unwrap() == fs::read(&second).unwrap());
}

#[test]
fn required_inputs_and_domain_boundaries_are_checked_before_publication() {
    let fixture = Fixture::new();
    let rust = fixture.root().join("tools/rust");
    let tool = rust.join(TOOL);
    for path in [
        rust.join("emi-ex/Cargo.lock"),
        rust.join("emi-ex/src/image.rs"),
        fixture.root().join("config/original-us-disc.json"),
        tool.join(REQUIRED[0]),
        tool.join(format!("crates/{TOOL}-cli/src/main.rs")),
    ] {
        let prior = fs::read(&path).unwrap();
        fs::remove_file(&path).unwrap();
        fixture.failure("missing");
        fs::write(&path, prior).unwrap();
    }
    if TOOL == "bof3-audio" {
        fs::remove_file(tool.join("driver/Makefile")).unwrap();
        fixture.failure("driver/Makefile");
        fs::write(tool.join("driver/Makefile"), "bof3-audio-driver:").unwrap();
        fs::create_dir(tool.join("tests")).unwrap();
        fs::write(tool.join("tests/consumer.py"), "excluded").unwrap();
        fixture.failure("Python belongs in harness integration tests");
    }
}

#[cfg(unix)]
#[test]
fn aliases_and_late_archive_failure_preserve_existing_files_and_remove_staging() {
    use std::os::unix::fs::symlink;

    let fixture = Fixture::new();
    let rust = fixture.root().join("tools/rust");
    let prior = fixture.0.join("prior.zip");
    fs::write(&prior, "old archive").unwrap();
    assert!(!fixture.package(&prior).output().unwrap().status.success());
    let collision = rust.join(TOOL).join("source.zip");
    assert!(
        !fixture
            .package(&collision)
            .output()
            .unwrap()
            .status
            .success()
    );
    assert!(!collision.exists());
    let alias = fixture.0.join("linked");
    symlink(&fixture.0, &alias).unwrap();
    assert!(
        !fixture
            .package(&alias.join("unsafe.zip"))
            .output()
            .unwrap()
            .status
            .success()
    );
    fs::remove_file(alias).unwrap();
    let link = rust.join("emi-ex/src/leak.rs");
    symlink(&prior, &link).unwrap();
    fixture.failure("symlink");
    fs::remove_file(&link).unwrap();
    let invalid = rust.join("emi-ex/src/unsafe\\directory");
    fs::create_dir(&invalid).unwrap();
    fs::write(invalid.join("linked.rs"), "excluded").unwrap();
    fixture.failure("unsafe source name");
    fs::remove_dir_all(invalid).unwrap();
    fs::hard_link(&prior, &link).unwrap();
    fixture.failure("hard link");
    fs::remove_file(&link).unwrap();

    let bin = fixture.0.join("bin");
    fs::create_dir(&bin).unwrap();
    for (name, executable) in [("zip", "zip"), ("unzip", "false")] {
        let path = std::env::split_paths(&std::env::var_os("PATH").unwrap())
            .map(|dir| dir.join(executable))
            .find(|path| path.is_file())
            .unwrap();
        symlink(path, bin.join(name)).unwrap();
    }
    let result = fixture
        .package(&fixture.0.join("late.zip"))
        .env("PATH", &bin)
        .output()
        .unwrap();
    assert!(!result.status.success());
    assert!(String::from_utf8_lossy(&result.stderr).contains("unzip"));
    assert_eq!(fs::read_to_string(&prior).unwrap(), "old archive");
    assert_eq!(fs::read_dir(&fixture.0).unwrap().count(), 4);
}
