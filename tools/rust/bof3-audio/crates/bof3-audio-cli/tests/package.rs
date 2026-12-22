#[path = "../../../../media_package_tests.rs"]
mod checks;

const TOOL: &str = "bof3-audio";
const BINARY: &str = env!("CARGO_BIN_EXE_bof3-audio");
const REQUIRED: &[&str] = &[
    "mise.toml",
    "crates/bof3-audio-cli/src/inputs.rs",
    "THIRD_PARTY_LICENSES.txt",
    "docs/c-abi.md",
    "docs/interchange.md",
    "docs/playback.md",
    "driver/Makefile",
    "driver/README.md",
    "driver/kernel/layout.ld",
    "driver/kernel/startup.s",
    "driver/audio/tick.s",
    "player/Makefile",
    "player/player.c",
    "crates/bof3-audio/build.rs",
    "crates/bof3-audio/src/catalog/music.json",
    "crates/bof3-audio/src/tests/reference/xa_transitions.json",
    "crates/bof3-audio/examples/interchange.rs",
    "crates/bof3-audio-capi/examples/playback.cpp",
];
