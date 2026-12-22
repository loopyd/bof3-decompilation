#[path = "../../../../media_package_tests.rs"]
mod checks;

const TOOL: &str = "bof3-textures";
const BINARY: &str = env!("CARGO_BIN_EXE_bof3-textures");
const REQUIRED: &[&str] = &[
    "mise.toml",
    "docs/animation-context.json",
    "crates/bof3-textures-capi/examples/roundtrip.c",
    "crates/bof3-textures-capi/examples/roundtrip.cpp",
    "crates/bof3-textures/examples/roundtrip.rs",
];
