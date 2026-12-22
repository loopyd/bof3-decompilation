use crate::media_package::Workspace;
pub(crate) const SOURCES: Workspace = Workspace {
    name: "bof3-objects",
    external: &[],
    audit_dirs: &[],
    required: &[
        "crates/bof3-objects-capi/include/bof3objects.h",
        "crates/bof3-objects-capi/README.md",
        "crates/bof3-objects-capi/tests/client.c",
        "crates/bof3-objects-capi/tests/check.sh",
        "crates/bof3-objects-cli/src/source_package.rs",
    ],
};
