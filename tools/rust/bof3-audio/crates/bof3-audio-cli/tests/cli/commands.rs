use std::process::Command;

#[test]
fn exposes_surface_and_refuses_incomplete_operations() {
    let help = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
        .arg("--help")
        .output()
        .unwrap();
    assert!(help.status.success());
    let help = String::from_utf8(help.stdout).unwrap();
    for operation in [
        "index", "query", "map", "extract", "render", "pack", "verify",
    ] {
        assert!(help.contains(operation));
    }
    let result = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
        .args(["render", "--mode", "music"])
        .output()
        .unwrap();
    assert_eq!(result.status.code(), Some(2));
    assert!(
        String::from_utf8(result.stderr)
            .unwrap()
            .contains("not implemented")
    );
}

#[test]
fn rejects_ambiguous_cli_input() {
    for args in [
        vec!["verify"],
        vec!["verify", "--mode", "music", "--mode", "audio"],
        vec!["verify", "--mode", "vocals"],
        vec!["verify", "--mode", "audio", "--archive"],
        vec!["bogus"],
    ] {
        let result = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
            .args(&args)
            .output()
            .unwrap();
        assert_eq!(result.status.code(), Some(2), "{args:?}");
    }
}

#[test]
fn embedded_driver_requires_no_runtime_files_or_tools() {
    let output = Command::new(env!("CARGO_BIN_EXE_bof3-audio"))
        .env_clear()
        .current_dir(std::env::temp_dir())
        .args(["doctor", "--json"])
        .output()
        .unwrap();
    assert!(output.status.success(), "{:?}", output.stderr);
    let report: serde_json::Value = serde_json::from_slice(&output.stdout).unwrap();
    assert_eq!(report["schema"], "bof3.audio-doctor/v1");
    assert_eq!(report["source_profile"]["id"], "bof3-us-slus-00422");
    let driver = &report["driver"];
    assert_eq!(driver["schema"], "bof3.audio-startup/v1");
    assert_eq!(driver["abi"], "mips1-le-o32");
    assert_eq!(driver["entry"], 0x8002_0000u32);
    assert_eq!(driver["image_bytes"], 83276);
    for name in ["image_sha256", "symbols_sha256", "manifest_sha256"] {
        let hash = driver[name].as_str().unwrap();
        assert_eq!(hash.len(), 64);
        assert!(hash.bytes().all(|byte| byte.is_ascii_hexdigit()));
    }
}

#[test]
fn retired_driver_is_rejected_before_option_parsing_or_publication() {
    let program = env!("CARGO_BIN_EXE_bof3-audio");
    let help = Command::new(program).arg("--help").output().unwrap();
    assert!(help.status.success());
    assert!(!String::from_utf8(help.stdout).unwrap().contains("--driver"));
    for command in [
        "index", "query", "map", "extract", "render", "pack", "verify", "doctor", "compile",
    ] {
        for options in [
            &["--driver", "."][..],
            &["--driver=."][..],
            &["--archive", "--driver"][..],
        ] {
            let output = Command::new(program)
                .arg(command)
                .args(options)
                .output()
                .unwrap();
            assert_eq!(output.status.code(), Some(2), "{command} {options:?}");
            assert!(output.stdout.is_empty());
            let message = String::from_utf8(output.stderr).unwrap();
            assert!(
                message.contains("--driver") && message.contains("embedded"),
                "{message}"
            );
        }
    }
}
