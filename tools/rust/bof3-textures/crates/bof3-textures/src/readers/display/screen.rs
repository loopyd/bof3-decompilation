use crate::{
    Error, Result,
    catalog::Resource,
    catalog::record::{Binding, Builder, CoordinateSpace, Record},
    readers::combat::scene::{contains, link, palette_contains, tag},
};

pub(crate) const TITLE: &str = "4085bb55d18007389e57c8400eeb51be7026e17a10b33af1ae8a5665d5d381af";
const ATTRACT: &str = "6312b5a09f8b70a7e49a43d148782c0bb628ea5ef6101e9a10c353eadbad943c";
pub(crate) const OVER: &str = "e710c6385f1d0ac56278b378959b71374582f21b174c8c4e8997b785ac250af7";
pub(crate) const END: &str = "6dccc9fc2ed4c4ab046258098b6ccdfbb69e78e06aa3331ce661153235ea3f2f";

fn invalid() -> Error {
    Error::Invalid("unexpected US system screen selector or texture layout".into())
}

pub(crate) fn region(
    b: &mut Builder<'_>,
    kind: &str,
    offset: usize,
    length: usize,
    binding: Binding,
) -> Result<()> {
    let id = b.add(kind, offset, length, format!("system-screen/{kind}"))?;
    let record = b.record_mut(&id);
    record.categories = vec!["system-screen".into()];
    if kind == "ending-glyph" {
        tag(&mut record.categories, "font");
    }
    record.pack = if kind == "ending-lookahead" {
        "fixed-offscreen-code-and-pointers-verified"
    } else {
        "screen-parent-operands-verified"
    }
    .into();
    record.evidence_status = "conditional".into();
    record.binding = Some(Box::new(binding));
    Ok(())
}

pub(crate) fn records(parent: &mut Resource, source: &[u8]) -> Result<Vec<Record>> {
    let (hash, request) = match (parent.source.as_str(), parent.entry) {
        ("BIN/ETC/DEMO.EMI", Some(7)) => {
            if crate::digest::sha256_hex(crate::readers::exploration::area::bytes(source, 0, 512)?)
                != crate::readers::display::title::LOGO_ROW
            {
                return Err(invalid());
            }
            return Ok(Vec::new());
        }
        ("BIN/ETC/GAME.EMI", Some(1)) => (TITLE, "0x801D0C90:slot-607-DEMO"),
        ("BIN/SCENARIO/SCENA16.EMI", Some(0)) => (ATTRACT, "GAME#1@0x801D0EC0:slot-677-after-idle"),
        ("BIN/BATTLE/BATL_OVR.EMI", Some(0)) => (OVER, "BATTLE#3@0x801D6C54:slot-2-BATL_OVR"),
        ("BIN/SCENARIO/SCENA17.EMI", Some(0)) => (END, "0x801F8554:slot-608-ENDKANJI"),
        _ => return Ok(Vec::new()),
    };
    if parent.sha256 != hash {
        return Err(invalid());
    }
    tag(&mut parent.categories, "system-screen");
    parent.kind = "screen-logic".into();
    parent.storage = "screen-code-and-tables".into();
    parent.evidence.push(request.into());
    if hash == TITLE {
        crate::readers::display::title::configure(parent, source)?;
    }
    if hash == OVER {
        crate::readers::display::loss::configure(parent, source)?;
    }
    if hash == END {
        crate::readers::display::ending::configure(parent, source)?;
    }
    if hash == ATTRACT {
        parent.decode = "attract-controller-verified".into();
        parent.pack = "attract-routing-fixed-verified".into();
    }
    let mut builder = Builder::new(parent, source, CoordinateSpace::EntryPayload);
    match hash {
        TITLE => crate::readers::display::title::records(&mut builder, source)?,
        ATTRACT => (),
        OVER => crate::readers::display::loss::records(&mut builder, source)?,
        END => crate::readers::display::ending::records(&mut builder, source)?,
        _ => return Err(invalid()),
    }
    Ok(builder.finish())
}

fn attach(
    record: &mut Record,
    resources: &mut [Resource],
    source: &str,
    kind: &str,
    accept: impl Fn(&Resource) -> bool,
) {
    let id = resources
        .iter_mut()
        .find(|r| r.source == source && accept(r))
        .map(|r| {
            for role in &record.categories {
                tag(&mut r.categories, role);
            }
            r.uses.push(record.id.clone());
            r.id.clone()
        });
    let reason = if id.is_some() {
        "Retail page and CLUT fit the source upload. Later writes, fades and draw order can change the visible result."
    } else {
        "The selected page or palette has no matching captured upload in the requested archive."
    };
    link(record, kind, id, reason.into());
}

pub(crate) fn associate(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    for record in records {
        let Some(Binding::ScreenRegion {
            selector,
            page,
            uv,
            size,
            cluts,
            ..
        }) = record.binding.as_deref()
        else {
            continue;
        };
        let source = match (record.kind.as_str(), *selector) {
            ("attract-logo", 10) => "BIN/WORLD00/AREA004.EMI",
            ("title-region", 1) => "BIN/ETC/FIRST.EMI",
            ("title-region", _) => "BIN/ETC/DEMO.EMI",
            ("game-over-region", _) => "BIN/BATTLE/BATL_OVR.EMI",
            _ => "BIN/SCENARIO/SCENA17.EMI",
        };
        let pixels = match (page >> 7) & 3 {
            0 => 4,
            1 => 2,
            _ => return Err(invalid()),
        };
        let [u, v] = uv.map(usize::from);
        let [w, h] = size.map(usize::from);
        if w == 0 || h == 0 || u + w > 256 || v + h > 256 {
            return Err(invalid());
        }
        let x = usize::from(page & 15) * 64;
        let y = usize::from(page & 16) * 16 + v;
        let palettes = cluts.clone();
        if record.kind == "attract-logo" {
            attach(
                record,
                resources,
                "BIN/SCENARIO/SCENA16.EMI",
                "scenario",
                |r| r.sha256 == ATTRACT,
            );
        }
        attach(record, resources, source, "texture-source", |r| {
            contains(r, x + u / pixels, y) && contains(r, x + (u + w - 1) / pixels, y + h - 1)
        });
        attach(record, resources, source, "palette", |r| {
            palettes.iter().all(|&clut| {
                palette_contains(r, clut) && (pixels == 4 || palette_contains(r, clut + 15))
            })
        });
    }
    Ok(())
}
