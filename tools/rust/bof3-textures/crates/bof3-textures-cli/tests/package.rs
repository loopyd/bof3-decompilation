#[path = "../../../../media_package_tests.rs"]
mod checks;

const TOOL: &str = "bof3-textures";
const BINARY: &str = env!("CARGO_BIN_EXE_bof3-textures");
const REQUIRED: &[&str] = &[
    "crates/bof3-geometry/Cargo.toml",
    "crates/bof3-geometry/src/lib.rs",
    "mise.toml",
    "docs/animation-context.json",
    "crates/bof3-textures-capi/examples/roundtrip.c",
    "crates/bof3-textures-capi/examples/roundtrip.cpp",
    "crates/bof3-textures/examples/roundtrip.rs",
];
