use crate::catalog::{Dependency, Resource};

pub(crate) fn map_tables(resource: &mut Resource) {
    let slot = match resource.source.as_str() {
        "BIN/ETC/MTEST.EMI" => 611,
        "BIN/ETC/RTEST.EMI" => 612,
        _ => return,
    };
    match resource.sha256.as_str() {
        "0d10a1656a262873081168b1f66a88a9a4f47ec881d30372893d52973ac0abd9" => {
            resource.kind = "overlay-id".into();
            resource.storage = "little-endian-u32".into();
            resource.decode = "id-word-verified".into();
            resource.findings = vec!["The entry holds only 0x1c0 at 0x80195800.".into()];
        }
        "fd0e8ae9fb703a6f02a6ea1d710cb2aebd2d03591b674ac6ce969637fdfaef30" => {
            resource.kind = "area-test-table".into();
            resource.storage = "area-pairs-and-labels".into();
            resource.decode = "partial-area-table".into();
            resource.findings=vec!["After ID 0x1c1, bytes 4..404 hold 200 XY pairs. All fit their AREA dimensions except AREA186 (10,10), where width is 10. Bytes 404..2404 hold 200 ten-byte labels. No consumer or font selection established.".into()];
            resource.dependencies.push(Dependency {
                kind:"label-consumer".into(), status:"unresolved".into(),target:None,
                reason:"The fixed-width data does not identify a renderer or establish whether these labels are displayed.".into(),
            });
        }
        _ => return,
    }
    resource
        .evidence
        .push(format!("0x80182444:disc-slot-{slot}"));
}

pub(crate) fn text(resource: &mut Resource) {
    if resource.emi_type != Some(0) {
        return;
    }
    let class = match resource.load_argument {
        Some(0x80010000) => "dialogue",
        Some(0x8001a000) => "battle",
        _ => return,
    };
    resource.kind = "text-owned-bank".into();
    resource.storage = format!("us-{class}-text");
    resource.evidence_status = "owner-qualified".into();
    resource.decode = "delegated-to-text".into();
    resource.evidence.extend([
        "tools/rust/bof3-text/src/models.rs:TextClass-load-argument".into(),
        "tools/rust/bof3-text/src/extract.rs:bank-extraction".into(),
    ]);
    resource.findings.clear();
    resource.dependencies.push(Dependency {
        kind: "text-owner".into(),
        status: "verified".into(),
        target: Some("tools/rust/bof3-text".into()),
        reason: "The text tool owns string offsets and content. The atlas and palette own the displayed glyphs.".into(),
    });
}
