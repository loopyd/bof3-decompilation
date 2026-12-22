#[path = "../../../../media_package_tests.rs"]
mod checks;

const TOOL: &str = "bof3-text";
const BINARY: &str = env!("CARGO_BIN_EXE_bof3-text");
const REQUIRED: &[&str] = &[
    "data/payload-inventory.json",
    "crates/bof3-text-cli/src/inputs.rs",
    "docs/rust-api.md",
    "crates/bof3-text/examples/memory_editor.rs",
    "crates/bof3-text-capi/examples/repack.cpp",
];
