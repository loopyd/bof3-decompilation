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

pub(crate) fn annotate(resource: &mut Resource) {
    match resource.source.as_str() {
        "SYSTEM.CNF" => {
            resource.kind = "disc-boot-record".into();
            resource.storage = "psx-system-cnf".into();
            resource.evidence_status = "owner-qualified".into();
            resource.decode = "disc-metadata".into();
            resource.evidence.push("SYSTEM.CNF:BOOT-SLUS_004.22".into());
            resource.findings.clear();
            return;
        }
        "SLUS_004.22" | "LOGO/LOGO.EXE" => {
            resource.kind = "executable".into();
            resource.storage = "ps-x-exe".into();
            resource.decode = "partial-consumer-coverage".into();
            if resource.source == "SLUS_004.22" {
                resource.categories =
                    vec!["interface".into(), "system-screen".into(), "font".into()];
                resource.evidence.extend([
                    "SYSTEM.CNF:BOOT-SLUS_004.22,PS-X-EXE+0x10:0x8014AA0C".into(),
                    "0x8015012C,0x8014FA58:glyph-consumers".into(),
                    "0x8014EAB4:FIRST-request".into(),
                ]);
            } else {
                resource.categories = vec!["system-screen".into()];
                resource
                    .evidence
                    .push("0x801CEA98:CAPCOM30-MDEC-consumer".into());
            }
            resource.findings = vec!["Identified consumers do not exhaust embedded tables or runtime-generated graphics.".into()];
            return;
        }
        _ => {}
    }
    let video = match (resource.source.as_str(), resource.sha256.as_str()) {
        (
            "LOGO/CAPCOM30.STR",
            "c496080be2e134dba766e89a52bacbae7616239e1e26fe9d0c1242a92d12e915",
        ) => true,
        (
            "BIN/BMAG_XA/MAGIC00.STR",
            "9916db03238af4469843db0e71891ab6680e8a3a9e755bcb2d96e2dfbf92d3fa",
        )
        | (
            "BIN/SCE_XA/S_XA00.STR",
            "4dd8d034d4524aa907be793da1450f9f85cb67cd837ba412f1e328b719e0a37d",
        )
        | (
            "BIN/SCE_XA/VOICE.STR",
            "f4f9d8ce9a2849501e8cd44dfcfee85aad4bc92cd9ff5113acde43c9362c65cc",
        ) => false,
        _ => return,
    };
    resource.kind = if video {
        "media-owned-stream"
    } else {
        "audio-owned-stream"
    }
    .into();
    resource.storage = "2336-byte-sector-stream".into();
    resource.decode = if video {
        "delegated-to-media-and-audio"
    } else {
        "delegated-to-audio"
    }
    .into();
    resource.evidence_status = "owner-qualified".into();
    resource.evidence.extend([
        "tools/rust/bof3-audio/src/xa/reference.rs:complete-original-disc-extent".into(),
        "tools/rust/bof3-audio/src/archive/mod.rs:XaImage-sector-inventory".into(),
        format!(
            "bin/harness media str inspect {} --json:qualified-original-sector-and-frame-inventory",
            resource.source
        ),
    ]);
    resource.dependencies.push(Dependency {
        kind: "audio-owner".into(),
        target: Some("tools/rust/bof3-audio/src/xa/extraction.rs".into()),
        status: "verified".into(),
        reason: "the XA owner decodes selected audio sectors and preserves the complete source; delegation does not establish every sector's meaning or runtime playback".into(),
    });
    resource.findings = vec![
        "the whole source extent is retained; sector headers and owner delegation do not establish complete byte decoding or residual-sector roles".into(),
    ];
    resource.dependencies.push(Dependency {
        kind: "stream-byte-disposition".into(),
        target: None,
        status: "unresolved".into(),
        reason: "unselected, padding, control and terminal sectors remain in the source; no subrange is excluded from coverage".into(),
    });
    if !video {
        resource.findings.push(
            "the media inspector finds XA sectors and no standard MDEC frame records; this does not prove the absence of other embedded graphics".into(),
        );
        return;
    }
    resource.categories = vec!["system-screen".into(), "unclassified-graphics".into()];
    resource.evidence.extend([
        "LOGO/LOGO.EXE@0x801CEDFC:CAPCOM30-playback-entry".into(),
        "LOGO/LOGO.EXE@0x801CEA98:MDEC-frame-consumer".into(),
    ]);
    resource.dependencies.push(Dependency {
        kind: "video-owner".into(),
        target: Some("tools/python/harness/media/str_media.py".into()),
        status: "verified".into(),
        reason: "the media owner inspects STR frame chunks and provides reversible sector wrapping and desktop conversion; textures preserves the original stream without a second video codec".into(),
    });
    resource.dependencies.push(Dependency {
        kind: "runtime-appearance".into(),
        target: Some("LOGO/LOGO.EXE@0x801CEA98".into()),
        status: "unresolved".into(),
        reason: "the original MDEC consumer establishes video use; playback timing, displayed frames and edited appearance are not accepted by this catalog".into(),
    });
}
