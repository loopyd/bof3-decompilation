use crate::{
    Error, Result, area,
    atlas::Sprite,
    catalog::{Dependency, Resource},
    record::{Builder, CoordinateSpace, Record},
    scene::tag,
};

const FAIRY: &str = "27e06df900c8809cc941f2086f0126cff1c951039ad6e63d6e3c21c6fd708f7a";
const GAMES: &str = "c3b427f7db75b5cef294fd5f3e9adca9e1a6cb4657a440a4c6730c8be2a9070c";

fn site(source: &str) -> Option<(&'static str, &'static str)> {
    Some(match source {
        "BIN/ETC/BATE.EMI" => ("fishing-menu", "GAME#0@0x801987D8:slot-599"),
        "BIN/ETC/SHISU.EMI" => ("shisu", "GAME#0@0x80198998:slot-613"),
        "BIN/ETC/COMMU00.EMI" => ("faerie-manager", "GAME#0@0x801977C4,0x80198440:slot-600"),
        "BIN/ETC/COMMU01.EMI" => ("faerie-jobs", "COMMU00#0@0x801F1778:slot-601"),
        "BIN/ETC/COMMU02.EMI" => ("casino-cards", "COMMU00#0@0x801F1ED8:slot-602"),
        "BIN/ETC/COMMU02B.EMI" => ("casino-alternate", "COMMU00#0@0x801F1EE0:slot-603"),
        "BIN/ETC/COMMU03.EMI" => ("faerie-music", "COMMU00#0@0x801F1FF4:slot-604"),
        "BIN/ETC/COMMU04.EMI" => ("faerie-facility", "COMMU00#0@0x801F225C:slot-605"),
        "BIN/ETC/COMMU05.EMI" => ("faerie-menu", "COMMU00#0@0x801F232C:slot-606"),
        _ => match area::source_request(source)?.index {
            30 | 89 | 129 => (
                "fishing",
                "GAME#0@0x801C7C70:area-fishing-handlers-02-03-05-0c-0d-0f-1a",
            ),
            175..=185 => ("faerie-village", "area-local-COMMU00-copy-and-guarded-cast"),
            _ => return None,
        },
    })
}

pub(crate) fn records(parent: &mut Resource, source: &[u8]) -> Result<Vec<Record>> {
    if parent.sha256 == FAIRY {
        parent.kind = "village-logic".into();
        parent.storage = "field-code-and-tables".into();
        parent.decode = "partial-facility-requests".into();
        parent.evidence.push(
            "0x801F1EB8,0x801F1EE4:0x801448ED-equals-3-requests-COMMU02B-otherwise-COMMU02".into(),
        );
    }
    if parent.sha256 == GAMES {
        parent.kind = "casino-logic".into();
        parent.storage = "interface-code-and-tables".into();
        parent.decode = "partial-card-and-panel-tables".into();
        parent
            .evidence
            .push("0x801D2140,0x801D2CF8,0x801D2EDC:game-block-card-and-window-dispatch".into());
        let mut b = Builder::new(parent, source, CoordinateSpace::EntryPayload);
        for i in 0..18u8 {
            let offset = 0x801dac60 - 0x801d0c00 + 4 * usize::from(i);
            let [u, v, w, h] = area::bytes(source, offset, 4)?.try_into().unwrap();
            Sprite {
                kind: "casino-panel",
                selector: Some(i),
                uv: [u, v],
                size: [w, h],
                page: 0x1d,
                clut: 0x7887,
                consumer: 0x801d2edc,
            }
            .add(&mut b, Some((offset, 4)))?;
        }
        return Ok(b.finish());
    }
    if parent.source == "BIN/ETC/COMMU02.EMI" && parent.entry == Some(0) {
        if parent.sha256 != "cfc35ac81e1eb971553dfa0e92b1df520ab3bbfe9909403067b19a1f0748f4a2" {
            return Err(Error::Invalid("unexpected US card atlas".into()));
        }
        let mut b = Builder::new(parent, source, CoordinateSpace::EntryPayload);
        for selector in (0..=9).chain([255u8]) {
            let back = selector == 255;
            let i = if back { 0 } else { selector };
            Sprite {
                kind: if back { "casino-back" } else { "casino-card" },
                selector: Some(selector),
                uv: [32 * (i & 7), 40 * (i >> 3)],
                size: [32, 40],
                page: 0x1e,
                clut: if back { 0x7bc8 } else { 0x7bc9 },
                consumer: 0x801d2cf8,
            }
            .add(&mut b, None)?;
        }
        return Ok(b.finish());
    }
    Ok(Vec::new())
}

pub(crate) fn associate(resources: &mut [Resource], records: &mut [Record]) {
    let managers: Vec<_> = resources
        .iter()
        .filter(|r| r.sha256 == FAIRY)
        .map(|r| r.id.clone())
        .collect();
    for r in resources.iter_mut() {
        let Some((role, evidence)) = site(&r.source) else {
            continue;
        };
        if r.evidence_status == "owner-qualified" || (r.emi_type != Some(0) && r.upload.is_none()) {
            continue;
        }
        if r.kind == "unresolved-entry" {
            match r.load_argument {
                Some(0x801d0c00) => r.kind = "minigame-logic".into(),
                Some(0x800f5000) if role == "fishing" => {
                    r.kind = "fishing-auxiliary".into();
                    r.evidence.push(
                        "0x801D89A0,0x801E0C28:direct-calls-to-0x800F7094-and-0x800F500C".into(),
                    );
                }
                _ => continue,
            }
            r.storage = "minigame-code-and-tables".into();
            r.decode = "partial-minigame-dispatch".into();
            r.findings = vec!["The overlay contains executable logic. Draw call coverage and runtime state remain incomplete.".into()];
        }
        tag(&mut r.categories, "minigame");
        r.evidence.push(evidence.into());
        r.uses.push(format!("minigame/{role}"));
        if r.source.starts_with("BIN/ETC/") && (r.upload.is_some() || r.palette_upload.is_some()) {
            tag(&mut r.categories, "interface");
        }
        if evidence.starts_with("COMMU00") {
            if managers.is_empty() {
                r.dependencies.push(Dependency {
                    kind: "facility-loader".into(),
                    status: "unresolved".into(),
                    target: None,
                    reason: "No captured COMMU00 producer.".into(),
                });
            }
            for id in &managers {
                r.dependencies.push(Dependency {
                    kind: "facility-loader".into(),
                    status: "conditional".into(),
                    target: Some(id.clone()),
                    reason: "Identical facility code. The active copy and branch depend on village state.".into(),
                });
            }
        }
        if role == "casino-alternate" && r.sha256 == GAMES {
            r.dependencies.push(Dependency {
                kind: "card-branch".into(),
                status: "unresolved".into(),
                target: None,
                reason: "The alternate overlay contains the same draw routine but does not supply the original card page or its 0x7bc8/9 CLUTs. No fallback to the other archive.".into(),
            });
        }
    }
    for r in records.iter_mut() {
        if let Some((name, _)) = site(&r.source)
            && matches!(
                r.kind.as_str(),
                "portrait-selection"
                    | "surface-word"
                    | "environment-control"
                    | "sprite-definition"
                    | "area-actor"
                    | "resident-group"
                    | "animation-program"
                    | "sprite-cell"
            )
        {
            tag(&mut r.categories, "minigame");
            r.uses.push(format!("minigame/{name}"));
        }
    }
}
