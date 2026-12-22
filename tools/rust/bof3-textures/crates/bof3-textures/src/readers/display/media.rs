use crate::{
    Error, Result,
    catalog::record::{Binding, Builder, CoordinateSpace, Record},
    catalog::{Dependency, Resource},
    readers::display::interface::{entry, executable},
    readers::exploration::residency::{Load, Ram},
};

const MTEST: &str = "BIN/ETC/MTEST.EMI";
const RTEST: &str = "BIN/ETC/RTEST.EMI";
const AREAS: usize = 200;
const LABELS: usize = 4 + 2 * AREAS;

fn invalid() -> Error {
    Error::Invalid("US map test ID, table bounds, placement or coordinate mismatch".into())
}

pub(crate) fn map_tables(resource: &mut Resource, data: &[u8]) -> Result<Vec<Record>> {
    let (slot, address, id, size, hash) = match (resource.source.as_str(), resource.entry) {
        (RTEST, Some(0)) => (
            612,
            0x80195800,
            0x1c0_u32,
            4,
            "0d10a1656a262873081168b1f66a88a9a4f47ec881d30372893d52973ac0abd9",
        ),
        (MTEST, Some(0)) | (RTEST, Some(1)) => (
            if resource.source == MTEST { 611 } else { 612 },
            0x801d0c00,
            0x1c1,
            LABELS + 10 * AREAS,
            "fd0e8ae9fb703a6f02a6ea1d710cb2aebd2d03591b674ac6ce969637fdfaef30",
        ),
        (MTEST | RTEST, _) => return Err(invalid()),
        _ => return Ok(Vec::new()),
    };
    if resource.emi_type != Some(0)
        || resource.load_argument != Some(address)
        || resource.sha256 != hash
        || data.len() != size
        || !data.starts_with(&id.to_le_bytes())
        || !resource.callbacks.is_empty()
    {
        return Err(invalid());
    }
    resource.categories = vec!["area-test".into()];
    resource.pack = "fixed-map-test-metadata-verified".into();
    resource
        .evidence
        .push(format!("SLUS_004.22@0x80182444:disc-slot-{slot}"));
    if size == 4 {
        resource.kind = "overlay-id".into();
        resource.storage = "little-endian-u32".into();
        resource.decode = "id-word-verified".into();
        resource.findings =
            vec!["RTEST#0 holds only 0x1c0 at 0x80195800. It has no code or image data.".into()];
        return Ok(Vec::new());
    }
    resource.kind = "area-test-table".into();
    resource.storage = "area-pairs-and-labels".into();
    resource.decode = "area-table-verified".into();
    resource.findings = vec!["ID 0x1c1 precedes 200 XY pairs at +4 and 200 ten-byte labels at +404. A full field has no terminator. Label bytes retain their original encoding.".into()];
    resource.dependencies.push(Dependency {
        kind: "label-consumer".into(),
        status: "unresolved".into(),
        target: None,
        reason:
            "Determine the US caller and display disposition against the loader and overlay set."
                .into(),
    });
    let mut b = Builder::new(resource, data, CoordinateSpace::EntryPayload);
    for (i, &label) in data[LABELS..].as_chunks::<10>().0.iter().enumerate() {
        let end = label.iter().position(|&x| x == 0).unwrap_or(10);
        if end == 0 || label[end..].iter().any(|&x| x != 0) {
            return Err(invalid());
        }
        let at = 4 + 2 * i;
        let usage = format!("AREA{i:03}");
        let key = b.add("area-test-pair", at, 2, usage.clone())?;
        let name = b.add("area-test-label", LABELS + 10 * i, 10, usage)?;
        b.record_mut(&name).pack.clone_from(&resource.pack);
        let pair = b.record_mut(&key);
        pair.pack.clone_from(&resource.pack);
        pair.binding = Some(Box::new(Binding::TestArea {
            area: i as u16,
            position: [data[at], data[at + 1]],
            label,
        }));
        pair.dependencies.push(Dependency::verified(
            "area-test-label",
            &name,
            "Same zero-based row in the ten-byte label array.",
        ));
        b.record_mut(&name).uses.push(key);
    }
    Ok(b.finish())
}

fn check_coordinates(resources: &[Resource], records: &mut [Record], parent: &str) -> Result<()> {
    let mut areas = [None; AREAS];
    for r in resources {
        if let Some(surface) = &r.area_surface {
            let index = surface.request.as_ref().ok_or_else(invalid)?.index;
            let cell = areas.get_mut(usize::from(index)).ok_or_else(invalid)?;
            if cell
                .replace((&r.id, surface.width, surface.height))
                .is_some()
            {
                return Err(invalid());
            }
        }
    }
    for row in records
        .iter_mut()
        .filter(|r| r.parent == parent && r.kind == "area-test-pair")
    {
        let Some(Binding::TestArea {
            area,
            position: [x, y],
            ..
        }) = row.binding.as_deref()
        else {
            return Err(invalid());
        };
        let (id, width, height) = areas
            .get_mut(usize::from(*area))
            .and_then(Option::take)
            .ok_or_else(invalid)?;
        let reason = if *area == 186 {
            if (*x, *y, width, height) != (10, 10, 10, 241) {
                return Err(invalid());
            }
            "AREA186 stores (10,10) on a 10 by 241 grid. X equals the width. Preserve it without selecting a cell."
        } else {
            if *x >= width || *y >= height {
                return Err(invalid());
            }
            "Both coordinate bytes fall within the corresponding AREA grid."
        };
        row.dependencies
            .push(Dependency::verified("area-dimensions", id, reason));
    }
    if areas.iter().any(Option::is_some) {
        return Err(invalid());
    }
    Ok(())
}

pub(crate) fn qualify_map_tables(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let slus = executable(resources)?;
    let table = entry(resources, MTEST, 0)?;
    let copy = entry(resources, RTEST, 1)?;
    let tag = entry(resources, RTEST, 0)?;
    let game = resources[entry(resources, "BIN/ETC/GAME.EMI", 0)?]
        .id
        .clone();
    for (index, slot) in [(table, 611), (tag, 612), (copy, 612)] {
        let r = &resources[index];
        let start = r.load_argument.ok_or_else(invalid)?;
        let span = start..start + r.size as u32;
        let mut ram = Ram::default();
        ram.load(std::slice::from_ref(r), Load::Completed);
        if r.transfer
            .as_ref()
            .is_none_or(|t| t.slot != slot || t.admitted_with_flag_20)
            || ram.owner(span).is_none_or(|owner| owner.id != r.id)
        {
            return Err(invalid());
        }
        let mut links = vec![Dependency::verified(
            "loader",
            &slus,
            "Type 0 copies to RAM. Flag 0x20 skips the entry. Neither supplies VRAM, a CLUT or a callback.",
        )];
        if index != tag {
            check_coordinates(resources, records, &r.id)?;
            let other = if index == table { copy } else { table };
            if r.sha256 != resources[other].sha256 {
                return Err(invalid());
            }
            links.extend([
                Dependency::verified("matching-table",&resources[other].id,"Both entries contain the same 2404 bytes."),
                Dependency::verified("label-consumer",&slus,
                    "No valid US request selects this table. Party hints 0..18, sound, battle, AREA and scene selectors exclude slots 611 and 612. BATE reads its own digits at 0x801D0D94. START and STATUS read a jump table there. GAME#1 executes title code at that address."),
                Dependency::verified("scene-selector",&game,
                    "GAME#0 0x801A7804 adds 661 to the signed scenario byte. Valid scenarios 0..19 exclude both slots. Invalid saves with -50 or -49 fall outside this contract."),
            ]);
        }
        let r = &mut resources[index];
        r.evidence.extend([
            "SLUS_004.22@0x80161FDC,0x80162160,0x801625E4,0x8016728C:request-families-and-ram".into(),
            "GAME#0@0x8019FD64,0x801A7704,0x801A7814:scene-request".into(),
            "BATE#0@0x801D8628,START#8/STATUS#0@0x801E0AB4,GAME#1@0x801D1C54:overlay-local-references".into(),
        ]);
        Dependency::resolve(&mut r.dependencies, links, &r.id)?;
    }
    Ok(())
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
        "tools/rust/bof3-text/crates/bof3-text/src/models.rs:TextClass-load-argument".into(),
        "tools/rust/bof3-text/crates/bof3-text/src/readers/extract.rs:bank-extraction".into(),
    ]);
    resource.findings.clear();
    resource.dependencies.push(Dependency {
        kind: "text-owner".into(),
        status: "verified".into(),
        target: Some("tools/rust/bof3-text".into()),
        reason: "The text tool owns string offsets and content. The atlas and palette own the displayed glyphs.".into(),
    });
}
