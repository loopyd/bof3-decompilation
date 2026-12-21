use std::collections::BTreeMap;

use crate::{
    Error, Result,
    area::bytes,
    catalog::{Dependency, Resource},
    record::{Binding, Builder, CoordinateSpace, Record},
};
use serde::{Deserialize, Serialize};

const PAGE: u16 = 0x2f;
const TALL: [[u8; 2]; 16] = [
    [0, 0],
    [0, 2],
    [0, 4],
    [0, 6],
    [0, 8],
    [0, 10],
    [0, 12],
    [0, 0],
    [0, 0],
    [2, 2],
    [4, 4],
    [6, 6],
    [8, 8],
    [10, 10],
    [12, 12],
    [0, 0],
];
const SMALL: [[u8; 2]; 16] = [
    [0, 0],
    [0, 2],
    [0, 4],
    [0, 6],
    [0, 8],
    [0, 0],
    [2, 2],
    [4, 4],
    [6, 6],
    [8, 8],
    [0, 0],
    [1, 2],
    [1, 0],
    [60, 0],
    [1, 0],
    [120, 0],
];
const GLYPHS: &str = "d72c7f620b52d93f75a979fb9ae9892aa91d687a4f71eac7605b00795c58493d";

fn invalid() -> Error {
    Error::Invalid("invalid glyph source, stream extent or substitution".into())
}

#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(rename_all = "kebab-case")]
pub enum Reader {
    Message,
    Compact,
    Plain12,
    Plain8,
}

impl Reader {
    fn height(self) -> u8 {
        match self {
            Self::Message | Self::Plain12 => 12,
            _ => 8,
        }
    }
    fn counted(self) -> bool {
        matches!(self, Self::Message | Self::Compact)
    }
    fn crop(self, flags: u8) -> [u8; 2] {
        let i = usize::from(flags >> 4);
        match self {
            Self::Message => TALL[i],
            Self::Compact => SMALL[i],
            _ => [0, 0],
        }
    }
    fn kind(self, extended: bool) -> &'static str {
        match (self, extended) {
            (Self::Message, false) => "glyph-8x12",
            (Self::Message, true) => "glyph-extended",
            (Self::Compact, false) => "glyph-compact",
            (Self::Compact, true) => "glyph-compact-extended",
            (Self::Plain12, _) => "glyph-plain-8x12",
            (Self::Plain8, _) => "glyph-8x8",
        }
    }
    fn cell(self, code: u8, extended: bool) -> Option<[u8; 2]> {
        let c = i16::from(code);
        let (u, v) = match (self, extended) {
            (Self::Message, true) => (12 * ((c + 91) % 21), 12 * ((c + 91) / 21)),
            (Self::Compact, true) => (8 * ((c + 64) % 32), 8 * ((c + 64) / 32)),
            (_, true) => return None,
            (Self::Message, false) if matches!(code, 0 | 1 | 5 | 6 | 7 | 0x15 | 255) => {
                return None;
            }
            (Self::Compact, false) if matches!(code, 0 | 1 | 0x15 | 255) => return None,
            (Self::Plain12 | Self::Plain8, false) if matches!(code, 0 | 10 | 32) => return None,
            (Self::Plain8, false) => (8 * ((c - 32) % 32), 8 * ((c - 32) / 32)),
            (Self::Compact, false) => (8 * ((c - 48) % 31), 120 + 8 * ((c - 48) / 31)),
            _ => (8 * ((c - 48) % 31), 72 + 12 * ((c - 48) / 31)),
        };
        Some([u as u8, v as u8])
    }
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Draw {
    pub position: [i16; 2],
    pub uv: [u8; 2],
    pub size: [u8; 2],
    pub page: u16,
    pub clut: u16,
    pub kind: &'static str,
    pub code: u8,
    pub slot: Option<u8>,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Layout {
    pub draws: Vec<Draw>,
    pub cursor: [i16; 2],
    pub next: usize,
}

struct Stream<'a> {
    layout: Layout,
    left: i16,
    names: &'a [u8],
    active: [bool; 256],
    budget: usize,
}

impl Stream<'_> {
    fn run(
        &mut self,
        reader: Reader,
        mut flags: u8,
        mut count: u8,
        text: &[u8],
        slot: Option<u8>,
    ) -> Result<usize> {
        let byte = |i: usize| text.get(i).copied().ok_or_else(invalid);
        if reader == Reader::Compact && (byte(0)? == 0 || count == 0) {
            return Ok(1);
        }
        let [top, cut] = reader.crop(flags);
        let mut saved = 0;
        let mut p = 0;
        loop {
            self.budget = self.budget.checked_sub(1).ok_or_else(invalid)?;
            let op = byte(p)?;
            p += 1;
            let extended = reader.counted() && op == 0x15;
            let code = if extended {
                p += 1;
                byte(p - 1)?
            } else {
                op
            };
            let [x, y] = self.layout.cursor;
            if let Some([u, v]) = reader.cell(code, extended) {
                self.layout.draws.push(Draw {
                    position: [x, y.wrapping_add(i16::from(top))],
                    uv: [u, v.wrapping_add(top)],
                    size: [8, reader.height() - cut],
                    page: PAGE,
                    clut: 0x7800 | u16::from(flags & if reader.counted() { 15 } else { 63 }),
                    kind: reader.kind(extended),
                    code,
                    slot,
                });
                self.layout.cursor[0] = x.wrapping_add(8);
            } else if reader.counted() {
                match op {
                    0 => {}
                    1 => {
                        self.layout.cursor = [
                            self.left,
                            y.wrapping_add(if reader == Reader::Compact { 9 } else { 12 }),
                        ]
                    }
                    5 => {
                        saved = flags;
                        flags = byte(p)?;
                        p += 1;
                    }
                    6 => flags = saved,
                    7 => {
                        let key = byte(p)?;
                        p += 1;
                        let i = usize::from(key);
                        if self.active[i] {
                            return Err(invalid());
                        }
                        self.active[i] = true;
                        self.run(
                            reader,
                            flags,
                            32,
                            self.names.get(i * 32..).ok_or_else(invalid)?,
                            Some(key),
                        )?;
                        self.active[i] = false;
                    }
                    255 => self.layout.cursor[0] = x.wrapping_add(8),
                    _ => return Err(invalid()),
                }
            } else if op == 10 {
                self.layout.cursor = [
                    self.left.wrapping_add(8),
                    y.wrapping_add(i16::from(reader.height())),
                ];
            } else {
                self.layout.cursor[0] = x.wrapping_add(8);
            }
            count = count.wrapping_sub(1);
            if byte(p)? == 0 || (reader.counted() && count == 0) {
                return Ok(p + 1);
            }
        }
    }
}

pub fn layout(
    reader: Reader,
    [x, y]: [i16; 2],
    flags: u8,
    count: u8,
    text: &[u8],
    names: &[u8],
    budget: usize,
) -> Result<Layout> {
    let mut s = Stream {
        layout: Layout {
            draws: Vec::new(),
            cursor: [x, y.wrapping_add(i16::from(reader.height() == 12))],
            next: 0,
        },
        left: x,
        names,
        active: [false; 256],
        budget,
    };
    s.layout.next = s.run(reader, flags, count, text, None)?;
    Ok(s.layout)
}

pub(crate) fn glyphs(parent: &Resource, source: &[u8]) -> Result<Vec<Record>> {
    if parent.sha256 != GLYPHS || parent.load_argument != Some(0x1e000200) {
        return Ok(Vec::new());
    }
    let mut b = Builder::new(parent, source, CoordinateSpace::EntryPayload);
    for reader in [
        Reader::Message,
        Reader::Compact,
        Reader::Plain12,
        Reader::Plain8,
    ] {
        let height = reader.height();
        for extended in [false, true] {
            let kind = reader.kind(extended);
            let mut selectors = BTreeMap::new();
            for code in 0..=255 {
                if let Some(uv) = reader.cell(code, extended) {
                    selectors.entry(uv).or_insert_with(Vec::new).push(code);
                }
            }
            for (uv, codes) in selectors {
                let word = usize::from(uv[0]) / 4;
                let mut row_offsets = Vec::new();
                for y in 0..height {
                    let row = usize::from(uv[1] + y);
                    let offset =
                        2048 * ((row / 32) * 2 + word / 32) + 64 * (row % 32) + 2 * (word % 32);
                    bytes(source, offset, 4)?;
                    row_offsets.push(offset);
                }
                let id = b.add(
                    kind,
                    row_offsets[0],
                    4,
                    format!("{kind}/uv-{}-{}", uv[0], uv[1]),
                )?;
                let r = b.record_mut(&id);
                r.categories = vec!["font".into(), "interface".into()];
                r.evidence_status = "conditional".into();
                r.uses
                    .extend(codes.iter().map(|c| format!("{kind}/byte-0x{c:02X}")));
                r.evidence
                    .push("4bpp-first-row-locator:uncropped-row-offsets-in-entry-payload".into());
                r.binding = Some(Box::new(Binding::Glyph {
                    reader,
                    codes,
                    uv,
                    size: [8, height],
                    page: PAGE,
                    row_offsets,
                }));
            }
        }
    }
    Ok(b.finish())
}

pub(crate) fn validate(executable: &[u8]) -> Result<()> {
    let pos = 0x800 + 0x8017f580 - 0x80096800;
    if bytes(executable, pos, 32)? != TALL.as_flattened()
        || bytes(executable, pos + 32, 32)? != SMALL.as_flattened()
    {
        return Err(invalid());
    }
    Ok(())
}

const FIRST: &str = "BIN/ETC/FIRST.EMI";
const BOOT: &str = "0x8014EAB4 requests slot 609. The status-3 poll at 0x8014EABC precedes 0x8014EC20. A pending request does not stage a palette.";
const RESTORE: &str = "SCENA17#0 0x801F8554 loads slot 608 after the counter reaches 128. 0x801F85B8 waits for completion. Earlier or omitted requests retain the previous page. No palette is reloaded.";
const STAGE: &str = "0x8014E284 clears rows 28..31 then copies 32 rows to 0x80037800. FIRST#8 supplies row 480, X 0..255. Upload uses the current staged values, including any fade.";
const PALETTE: &str = "CLUT 0x7800 plus low four bits on counted paths. Plain readers preserve six bits. Selectors 16..63 read the last VRAM writer at X=16*selector, outside the staged bank.";
const PAGE_USE: &str = "Retail 0x8014FC00(0) queues page 0x2f with zero window on layer 1. The next sprite reads the last completed writer at (960,0). Omitted and audio-only loads retain the incoming page.";

pub(crate) fn qualify(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    use crate::{
        interface::{entry, executable},
        residency::Load,
        vram::Pages,
    };
    let slus = executable(resources)?;
    let first = entry(resources, FIRST, 3)?;
    let restore = entry(resources, "BIN/ETC/ENDKANJI.EMI", 0)?;
    let colors = entry(resources, FIRST, 8)?;
    let credits = resources[entry(resources, "BIN/SCENARIO/SCENA17.EMI", 0)?]
        .id
        .clone();
    let end = entry(resources, "BIN/BATTLE/BATL_END.EMI", 0)?;
    let atlas = resources[first].id.clone();
    let palette = resources[colors].id.clone();
    let mut pages = Pages::new(&[])?;
    pages.install(colors, &resources[colors], Load::Completed)?;
    pages.stage(0x7800, 256)?;
    for (i, requester, reason) in [(first, &slus, BOOT), (restore, &credits, RESTORE)] {
        let r = &mut resources[i];
        for mode in [Load::Bypassed, Load::AudioOnly, Load::Completed] {
            let incoming = pages.page(PAGE);
            pages.install(i, r, mode)?;
            if pages.page(PAGE)
                != if mode == Load::Completed {
                    Some(i)
                } else {
                    incoming
                }
                || pages.active(0x7800, 256) != Some(colors)
            {
                return Err(invalid());
            }
        }
        if r.sha256 != GLYPHS {
            return Err(invalid());
        }
        Dependency::resolve(
            &mut r.dependencies,
            vec![
                Dependency::verified("archive-request", requester, reason),
                Dependency::verified("palette", &palette, PALETTE),
                Dependency::verified("texture-page", &slus, PAGE_USE),
                Dependency::verified(
                    "glyph-layout",
                    &slus,
                    "0x8014F84C and 0x8014FC90 apply the initial high nibble at 0x8017F580 and 0x8017F5A0. 0x8014FF0C and 0x80150098 use plain strings without clipping.",
                ),
            ],
            &r.id,
        )?;
        r.findings=vec!["Row offsets describe full cells. The reader selects control bytes, crop and palette before drawing. Overlapping cells share one source plane.".into()];
    }
    let r = &mut resources[colors];
    Dependency::resolve(
        &mut r.dependencies,
        vec![
            Dependency::verified("archive-request", &slus, BOOT),
            Dependency::verified("palette-stage", &slus, STAGE),
            Dependency::verified("consumer-selection", &slus, PALETTE),
        ],
        &r.id,
    )?;
    r.findings=vec!["One staged row supplies sixteen 4-bit palettes. Screen fades may change the staged words without changing this source.".into()];
    for r in records {
        let links = match r.binding.as_deref() {
            Some(Binding::Glyph { reader, .. }) => {
                let rule = match reader {
                    Reader::Message => {
                        "0x8014F800: 01 newline, 05/06 set and restore color, 07 name slot, 15 extended, ff skip. 0x8014FB80 adds top to Y and subtracts the cut from height."
                    }
                    Reader::Compact => {
                        "0x8014FC90: 01 advances nine pixels vertically, 15 uses operand plus 64, ff skips. Count zero does not enter the loop."
                    }
                    Reader::Plain12 => {
                        "0x8014FF0C: signed (code-48)/31. LF resets X and steps 12. LF, space and zero all advance X by eight."
                    }
                    Reader::Plain8 => {
                        "0x80150098: signed (code-32)/32. LF resets X and steps 8. LF, space and zero all advance X by eight."
                    }
                };
                vec![
                    Dependency::verified("palette", &palette, PALETTE),
                    Dependency::verified("glyph-consumer", &slus, rule),
                ]
            }
            Some(Binding::InterfaceSprite { page, clut, .. })
                if matches!(r.kind.as_str(), "hand-cursor" | "dialog-marker") =>
            {
                let (p, c, rule) = if r.kind == "hand-cursor" {
                    (
                        0x0f,
                        0x7802,
                        "0x8016480C queues page 0x0f. 0x80164838 emits an opaque 24 by 12 cursor on layer zero.",
                    )
                } else {
                    (
                        0x2f,
                        0x780c,
                        "0x80152718 skips when bit 5 is clear. 0x8015272C and 0x80152770 select page 0x2f and CLUT 0x780c.",
                    )
                };
                if (*page, *clut) != (p, c) || pages.active(c, 16) != Some(colors) {
                    return Err(invalid());
                }
                vec![
                    Dependency::verified("palette", &palette, rule),
                    Dependency::verified("texture-source", &atlas, rule),
                    Dependency::verified("sprite-consumer", &slus, rule),
                ]
            }
            _ => continue,
        };
        Dependency::resolve(&mut r.dependencies, links, &r.id)?;
    }
    let mut links = vec![
        Dependency::verified("resident-glyphs", &atlas, PAGE_USE),
        Dependency::verified(
            "palette",
            &palette,
            "Results pass zero, selecting 0x7800 before string controls. 0x801F0730 passes zero to the item renderer, which skips zero IDs or quantities.",
        ),
        Dependency::verified(
            "glyph-consumer",
            &slus,
            "0x801EFF1C..0x801F0B30: thirteen message reads, three plain 8x12 reads, and plain 8x8 at 0x801F0B78. Calls to 0x801501E4 copy text only.",
        ),
    ];
    for hud in resources.iter().filter(|r| {
        matches!(r.kind.as_str(), "battle-interface" | "battle-dispatch")
            && r.load_argument == Some(0x801d0c00)
    }) {
        links.push(Dependency::verified("results-window",&hud.id,"The active overlay requests slot 1 for state 1 at 0x801D6C3C. State 2 loads slot 2 and other states omit both requests. Results 0x801F052C and 0x801F054C call its 0x801D9AB4 window helper."));
    }
    if links.len() != 3 + 42 {
        return Err(invalid());
    }
    let r = &mut resources[end];
    Dependency::resolve(&mut r.dependencies, links, &r.id)?;
    r.decode = "results-renderer-verified".into();
    r.pack = "resident-inputs-verified".into();
    r.evidence_status = "source-qualified".into();
    Ok(())
}
