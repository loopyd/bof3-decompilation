use crate::{
    Error, Result,
    area::{self, bytes},
    catalog::{Dependency, Resource},
    graphics::Field,
    interface::entry,
    minigame::FAIRY,
    palette::Stage,
    record::{Binding, Builder, CoordinateSpace, Record},
    residency::Load,
    scene::tag,
    vram::Pages,
};
use serde::{Deserialize, Serialize};

pub(crate) const MANAGER: &str = "BIN/ETC/COMMU00.EMI";
const JOBS: &str = "BIN/ETC/COMMU01.EMI";
pub(crate) const CARDS: &str = "BIN/ETC/COMMU02.EMI";
pub(crate) const ALTERNATE: &str = "BIN/ETC/COMMU02B.EMI";
const MUSIC: &str = "BIN/ETC/COMMU03.EMI";
pub(crate) const LABEL: &str = "BIN/ETC/COMMU04.EMI";
const QUEUE: &str = "BIN/ETC/COMMU05.EMI";
const GAME: &str = "BIN/ETC/GAME.EMI";
const FIRST: &str = "BIN/ETC/FIRST.EMI";
const BASE: usize = 0x801d0c00;
const JOB_PALETTE: usize = 0x801d4cd4 - BASE;
const JOB_PIECE: usize = 0x801d4ce0 - BASE;
const BORDER: usize = 0x801d199c - BASE;
const FILL: usize = 0x801d19dc - BASE;

fn invalid() -> Error {
    Error::Invalid("invalid US village facility, dispatch table or interface tile".into())
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Manager {
    Area(u16),
    Standalone,
}

pub fn manager_source(area: u16, flags: u8, reloading: bool) -> Option<Manager> {
    if reloading {
        (flags & 0x10 != 0).then_some(Manager::Standalone)
    } else {
        (175..=185).contains(&area).then_some(Manager::Area(area))
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Request {
    pub slot: u16,
    pub archive: &'static str,
    pub entrypoint: u32,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Decision {
    Wait,
    NoTransfer,
    ReturnToMode6,
    Load(Request),
}

fn selected(mode: u8, slot: u8) -> Result<Request> {
    let (slot, archive, entrypoint) = match mode {
        14 => (0x259, JOBS, 0x801d0c2c),
        23 => match slot {
            0..=2 => (
                0x25a,
                CARDS,
                [0x801d0c50, 0x801d3568, 0x801d5034][usize::from(slot)],
            ),
            3 => (0x25b, ALTERNATE, 0x801d5d5c),
            _ => return Err(invalid()),
        },
        24 => (0x25c, MUSIC, 0x801d0c44),
        25 => (0x25d, LABEL, 0x801d0c04),
        26 => (0x25e, QUEUE, 0x801d0c10),
        _ => return Err(invalid()),
    };
    Ok(Request {
        slot,
        archive,
        entrypoint,
    })
}

pub fn request(mode: u8, slot: u8, front: u8, queues: [u8; 3]) -> Result<Decision> {
    match mode {
        25 if front == 2 => Ok(Decision::Wait),
        26 if queues == [0; 3] => Ok(Decision::ReturnToMode6),
        14 | 23..=26 => Ok(Decision::Load(selected(mode, slot)?)),
        _ => Ok(Decision::NoTransfer),
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Step {
    Resident(u32),
    Request(Decision),
    Stage,
    Enter(Request),
    Wait,
}

struct Route {
    mode: u8,
    handler: u32,
    table: usize,
    targets: &'static [u32],
    load: usize,
}

const ROUTES: &[Route] = &[
    Route {
        mode: 14,
        handler: 0x801f16bc,
        table: 0x801f25ec,
        targets: &[
            0x801f16f8, 0x801f1770, 0x801f17a4, 0x801d0c2c, 0x801f1824, 0x801f1874,
        ],
        load: 1,
    },
    Route {
        mode: 23,
        handler: 0x801f1e74,
        table: 0x801f2678,
        targets: &[0x801f1eb0, 0x801f17a4, 0x801f1f10, 0x801f1824, 0x801f1f4c],
        load: 0,
    },
    Route {
        mode: 24,
        handler: 0x801f1f9c,
        table: 0x801f269c,
        targets: &[0x801f1fd8, 0x801f17a4, 0x801d0c44, 0x801f1824, 0x801f1f4c],
        load: 0,
    },
    Route {
        mode: 25,
        handler: 0x801f2020,
        table: 0x801f26b0,
        targets: &[
            0x801f205c, 0x801f1afc, 0x801f222c, 0x801f17a4, 0x801d0c04, 0x801f1824, 0x801f1f4c,
        ],
        load: 2,
    },
    Route {
        mode: 26,
        handler: 0x801f228c,
        table: 0x801f26ec,
        targets: &[0x801f22c8, 0x801f17a4, 0x801d0c10, 0x801f1824, 0x801f235c],
        load: 0,
    },
];

pub fn step(
    mode: u8,
    progress: i8,
    slot: u8,
    front: u8,
    queues: [u8; 3],
    ready: bool,
) -> Result<Step> {
    let route = ROUTES.iter().find(|r| r.mode == mode).ok_or_else(invalid)?;
    let i = usize::try_from(progress).map_err(|_| invalid())?;
    let pc = *route.targets.get(i).ok_or_else(invalid)?;
    if i == route.load {
        return Ok(Step::Request(request(mode, slot, front, queues)?));
    }
    if i == route.load + 1 {
        return Ok(if ready { Step::Stage } else { Step::Wait });
    }
    if i == route.load + 2 {
        return Ok(Step::Enter(selected(mode, slot)?));
    }
    Ok(Step::Resident(pc))
}

pub fn stage(p: &mut Stage) {
    p.stage_all();
    p.request_upload();
}

fn check_table(data: &[u8], offset: usize, expected: &[u32]) -> Result<()> {
    for (i, pc) in expected.iter().enumerate() {
        if bytes(data, offset + 4 * i, 4)? != pc.to_le_bytes() {
            return Err(invalid());
        }
    }
    Ok(())
}

pub(crate) fn check_game(data: &[u8]) -> Result<()> {
    check_table(data, 0x801c7b08 - 0x80195800 + 11 * 4, &[0x801984ac])?;
    check_table(
        data,
        0x801c7b88 - 0x80195800,
        &[0x801984e8, 0x801e0bd0, 0x801985c8, 0x801e0c20],
    )?;
    for route in ROUTES {
        check_table(
            data,
            0x801c84bc - 0x80195800 + 4 * usize::from(route.mode),
            &[route.handler],
        )?;
    }
    Ok(())
}

pub(crate) fn manager(parent: &mut Resource, data: &[u8]) -> Result<()> {
    for route in ROUTES {
        check_table(data, route.table - 0x801eec00, route.targets)?;
    }
    check_table(
        data,
        0x801f268c - 0x801eec00,
        &[0x801d0c50, 0x801d3568, 0x801d5034, 0x801d5d5c],
    )?;
    parent.decode = "village-facility-requests-verified".into();
    parent.pack = "fixed-facility-dispatch-verified".into();
    parent.findings=vec!["The manager selects overlays and stages colors. Edit the selected facility's tiles, sheets or palettes. Its progress and function tables are executable control flow.".into()];
    Ok(())
}

#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Tile {
    pub page: u16,
    pub clut: Option<u16>,
    pub uv: [u8; 2],
    pub size: [u16; 2],
    pub consumer: u32,
}

impl Tile {
    pub(crate) fn bounded(self) -> Result<Self> {
        if self.size.contains(&0)
            || (0..2).any(|i| {
                u16::from(self.uv[i])
                    .checked_add(self.size[i])
                    .is_none_or(|end| end > 256)
            })
        {
            return Err(Error::Invalid(
                "empty sprite or rectangle exceeds its 256 by 256 texture page".into(),
            ));
        }
        Ok(self)
    }
    pub(crate) fn add(
        self,
        b: &mut Builder<'_>,
        kind: &str,
        selector: u8,
        at: usize,
        size: usize,
    ) -> Result<()> {
        let id = b.add(
            kind,
            at,
            size,
            format!("0x{:08X}/{kind}-{selector}", self.consumer),
        )?;
        let r = b.record_mut(&id);
        r.categories = vec!["interface".into(), "minigame".into()];
        r.evidence_status = "conditional".into();
        r.binding = Some(Box::new(Binding::MenuTile {
            selector,
            tile: self,
        }));
        Ok(())
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Piece {
    JobIcon,
    JobPiece,
    QueueBorder,
    QueueFill,
    QueueIcon,
    MusicBar,
}

impl Piece {
    fn info(self) -> (&'static str, usize, usize, u8) {
        match self {
            Self::JobIcon => ("job-icon", JOB_PALETTE, 1, 12),
            Self::JobPiece => ("job-piece", JOB_PIECE, 6, 14),
            Self::QueueBorder => ("queue-border", BORDER, 2, 32),
            Self::QueueFill => ("queue-fill", FILL, 1, 20),
            Self::QueueIcon => ("queue-icon", 0xfe8 - 0xc00, 24, 2),
            Self::MusicBar => ("music-bar", 0x1638 - 0xc00, 32, 1),
        }
    }
    pub fn tile(self, data: &[u8], selector: u8) -> Result<Tile> {
        let (_, offset, stride, count) = self.info();
        if selector >= count {
            return Err(invalid());
        }
        let i = usize::from(selector);
        let at = offset
            + if self == Self::QueueIcon {
                0
            } else {
                i * stride
            };
        let a = bytes(data, at, stride)?;
        let (page, clut, uv, size, consumer) = match self {
            Self::JobIcon => (
                0x1e,
                0x7840 | u16::from(a[0] >> 4),
                [
                    80 + 16 * (selector % 10) - 48 * (selector / 10),
                    224 + 16 * (selector / 10),
                ],
                [16, 16],
                0x801d3efc,
            ),
            Self::JobPiece => (
                0x1e,
                ((480 + u16::from(a[5])) << 6) | u16::from(a[4] >> 4),
                [a[0], a[1]],
                [u16::from(a[2]), u16::from(a[3])],
                0x801d4030,
            ),
            Self::QueueIcon => (
                0x1e,
                area::half(data, 0x1004 - 0xc00)? as u16,
                [a[0].checked_add(12 * selector).ok_or_else(invalid)?, a[8]],
                [12, 12],
                0x801d0f50,
            ),
            Self::QueueBorder => (0x1d, 0x7883, [a[0], a[1]], [16, 16], 0x801d1670),
            Self::QueueFill => (
                0x1d,
                0x7883,
                [(a[0] & 1) << 5, (a[0] << 3) & 0xf0],
                [32, 16],
                0x801d1670,
            ),
            Self::MusicBar => {
                if a[8] <= a[0] {
                    return Err(invalid());
                }
                (
                    0x0f,
                    area::half(data, 0x1654 - 0xc00)? as u16,
                    [a[0], a[16]],
                    [u16::from(a[8] - a[0]), 8],
                    0x801d1614,
                )
            }
        };
        Tile {
            page,
            clut: Some(clut),
            uv,
            size,
            consumer,
        }
        .bounded()
    }
}

fn pieces(source: &str) -> &'static [Piece] {
    use Piece::*;
    match source {
        JOBS => &[JobIcon, JobPiece],
        QUEUE => &[QueueIcon, QueueBorder, QueueFill],
        MUSIC => &[MusicBar],
        _ => &[],
    }
}
pub(crate) fn validate(resource: &Resource, data: &[u8]) -> Result<()> {
    if resource.kind == "minigame-logic" {
        for &piece in pieces(&resource.source) {
            for i in 0..piece.info().3 {
                piece.tile(data, i)?;
            }
        }
    }
    Ok(())
}

pub(crate) fn records(parent: &mut Resource, data: &[u8]) -> Result<Vec<Record>> {
    if parent.load_argument != Some(0x801d0c00)
        || !matches!(parent.source.as_str(), JOBS | LABEL | MUSIC | QUEUE)
    {
        return Ok(Vec::new());
    }
    parent.kind = "minigame-logic".into();
    parent.storage = "minigame-code-and-tables".into();
    parent.decode = "facility-menu-verified".into();
    parent.pack = "facility-tiles-verified".into();
    parent.findings=vec!["Edit table-backed tiles or the selected pages and active colors. The script dispatch stays fixed.".into()];
    tag(&mut parent.categories, "interface");
    let fields = &mut parent.graphics;
    match parent.source.as_str() {
        JOBS => {
            for i in 0..12 {
                fields.choice(JOB_PALETTE + i, Field::PanelPalette, 0..=15);
            }
            for at in (JOB_PIECE..JOB_PIECE + 84).step_by(6) {
                fields.choice(at, Field::PanelU, 0..=255);
                fields.choice(at + 1, Field::PanelV, 0..=255);
                fields.choice(at + 2, Field::PanelWidth, 1..=255);
                fields.choice(at + 3, Field::PanelHeight, 1..=255);
                fields.choice(at + 4, Field::PanelPalette, 0..=15);
                fields.choice(at + 5, Field::PanelRow, 1..=2);
            }
        }
        QUEUE => {
            fields.choice(0xfe8 - 0xc00, Field::PanelU, 0..=232);
            fields.choice(0xff0 - 0xc00, Field::PanelV, 0..=244);
            fields.choice(0x1004 - 0xc00, Field::ControllerClut, 0x7840..=0x784f);
            for at in (BORDER..FILL).step_by(2) {
                fields.choice(at, Field::PanelU, 0..=240);
                fields.choice(at + 1, Field::PanelV, 0..=240);
            }
            for at in FILL..FILL + 20 {
                fields.choice(at, Field::PanelTile, 0..=31);
            }
        }
        MUSIC => {
            fields.choice(0x1638 - 0xc00, Field::PanelU, 0..=254);
            fields.choice(0x1640 - 0xc00, Field::PanelU, 1..=255);
            fields.choice(0x1648 - 0xc00, Field::PanelV, 0..=248);
            fields.choice(0x1654 - 0xc00, Field::ControllerClut, 0x7800..=0x780f);
        }
        LABEL => {
            parent.pack = "fixed-label-dispatch-verified".into();
            parent.findings=vec!["0x801D0DAC, 0x801D123C and 0x801D1328 call GAME's framed panel. Shared window words and font colors own the pixels.".into()];
        }
        _ => return Err(invalid()),
    }
    let mut b = Builder::new(parent, data, CoordinateSpace::EntryPayload);
    for &piece in pieces(&parent.source) {
        let (kind, offset, stride, count) = piece.info();
        for i in 0..count {
            let (at, size) = if piece == Piece::QueueIcon {
                ([0x131c, 0x10cc][usize::from(i)] - 0xc00, 4)
            } else {
                (offset + usize::from(i) * stride, stride)
            };
            piece.tile(data, i)?.add(&mut b, kind, i, at, size)?;
        }
    }
    Ok(b.finish())
}

const BOOT: &str = "GAME#0 0x801977B0 and 0x8019842C test 0x80143F02 bit 4 after area reload. Only set requests slot 0x258 and polls before 0x801F03D0. Otherwise keep the AREA manager if installed.";
const GATE: &str = "GAME#0 0x801A7CB0 indexes 0x801C84BC with signed mode 0x801448EB. 0x801448EC indexes the active manager progress table. Only the last installed copy at 0x801EEC00 runs.";
const READY: &str = "0x801F17AC waits for SLUS 0x80162D00. Ready calls 0x8014E284 and signals 0x80145988 before entry. Load failure or a skipped request never enters the new menu.";
const FRAME: &str = "GAME 0x801AE3F0 uses FIRST page 0x0f, a 16 by 16 texture window at (0,240), and row 481 selected by 0x80144952 and the style. Text reads the FIRST glyphs and row 480.";
const TILES: &str = "Draw the selected piece only after completion. Queue fill selectors repeat four times. The two queue icons share UV operands and use opposite calls.";
const REPLACED: &str = "0x801F1824 reloads the current AREA through 0x8016728C. Previous owners survive only outside the completed writes.";

fn condition(req: Request) -> &'static str {
    match req.archive {
        JOBS => {
            "Mode 14. After the 0xF9 dialog gate, 0x801F1778 requests slot 601. Entry 0x801D0C2C."
        }
        CARDS => {
            "Mode 23. 0x801F1ED8/1EE4 requests slot 602 for submodes 0,1,2. 0x801F268C selects 0x801D0C50, 0x801D3568 or 0x801D5034."
        }
        ALTERNATE => {
            "Mode 23 and 0x801448ED = 3. 0x801F1EE0/1EE4 requests slot 603. 0x801F268C[3] selects 0x801D5D5C."
        }
        MUSIC => "Mode 24. 0x801F1FF4 requests slot 604. Entry 0x801D0C44.",
        LABEL => {
            "Mode 25. Level zero at 0x801F20CC reaches progress 2. 0x801F222C waits while 0x80143BB0 = 2, then 0x801F225C requests slot 605. Entry 0x801D0C04."
        }
        QUEUE => {
            "Mode 26. All three bytes 0x80145E44, 0x80145E5C, 0x80145E5D clear returns to mode 6. Otherwise 0x801F232C requests slot 606. Entry 0x801D0C10."
        }
        _ => unreachable!(),
    }
}

pub(crate) fn install(pages: &mut Pages, resources: &[Resource], source: &str) -> Result<()> {
    for (i, r) in resources
        .iter()
        .enumerate()
        .filter(|(_, r)| r.source == source)
    {
        pages.install(i, r, Load::Completed)?;
    }
    for row in 0..28 {
        pages.stage(0x7800 + row * 64, 256)?;
    }
    Ok(())
}

pub(crate) fn bind_tile(
    resources: &mut [Resource],
    pages: &Pages,
    r: &mut Record,
    tile: Tile,
    why: &str,
) -> Result<()> {
    let tile = tile.bounded()?;
    let bits = 4usize << (tile.page >> 7);
    let first = usize::from(tile.uv[0]) * bits / 16;
    let last = (usize::from(tile.uv[0]) + usize::from(tile.size[0])) * bits;
    let at = [
        usize::from(tile.page & 15) * 64 + first,
        usize::from(tile.page & 16) * 16 + usize::from(tile.uv[1]),
    ];
    let size = [last.div_ceil(16) - first, usize::from(tile.size[1])];
    let raster = pages.rectangle(at, size).ok_or_else(invalid)?;
    let mut uses = vec![("texture-source", raster)];
    match (bits, tile.clut) {
        (16, None) => {}
        (4 | 8, Some(c)) => uses.push(("palette", pages.active(c, 1 << bits).ok_or_else(invalid)?)),
        _ => return Err(invalid()),
    }
    let mut links = Vec::new();
    for (kind, i) in uses {
        links.push(Dependency::verified(kind, &resources[i].id, why));
        resources[i].uses.push(r.id.clone());
    }
    Dependency::resolve(&mut r.dependencies, links, &r.id)
}

fn qualify_menu(
    resources: &mut [Resource],
    records: &mut [Record],
    req: Request,
    game: &str,
    slus: &str,
) -> Result<()> {
    let source = req.archive;
    let code = resources
        .iter()
        .position(|r| r.source == source && r.load_argument == Some(0x801d0c00))
        .ok_or_else(invalid)?;
    let consumer = resources[code].id.clone();
    let mut pages = Pages::new(&[])?;
    install(&mut pages, resources, FIRST)?;
    install(&mut pages, resources, source)?;
    let glyphs = entry(resources, FIRST, 3)?;
    let text = entry(resources, FIRST, 8)?;
    let row1 = pages.active(0x7840, 256).ok_or_else(invalid)?;
    let row2 = pages.active(0x7880, 256).ok_or_else(invalid)?;
    if pages.page(15) != Some(glyphs)
        || pages.active(0x7800, 256) != Some(text)
        || resources[row1].source != source
        || resources[row2].source != source
    {
        return Err(invalid());
    }
    let mut links = vec![
        Dependency::verified("interface-code", game, FRAME),
        Dependency::verified("texture-source", &resources[glyphs].id, FRAME),
        Dependency::verified("palette", &resources[text].id, FRAME),
        Dependency::verified("palette", &resources[row1].id, FRAME),
    ];
    let page_rule = match source {
        JOBS => {
            "0x801D3EFC and 0x801D4030 use page 0x1e. The 0x1d sheet is preloaded and has no direct local tile reader."
        }
        MUSIC => {
            "0x801D1614 and 0x801D1770 use FIRST page 0x0f. The request replaces page 0x1d, leaving page 0x1e untouched."
        }
        LABEL => {
            "This facility calls the shared frame and text readers. It uploads page 0x1d without drawing a local tile from it. Page 0x1e retains its incoming writer."
        }
        QUEUE => {
            "0x801D0FAC draws the two queue icons from 0x1e with row 481. 0x801D17A8 selects 0x1d and row 482 for the border and repeated fill."
        }
        _ => return Err(invalid()),
    };
    for page in [0x1d, 0x1e] {
        if page == 0x1e && matches!(source, MUSIC | LABEL) {
            continue;
        }
        let sheet = pages.page(page).ok_or_else(invalid)?;
        if resources[sheet].source != source
            || resources[sheet].load_argument
                != Some(if page == 0x1d { 0x1a080200 } else { 0x1c080200 })
        {
            return Err(invalid());
        }
        links.push(Dependency::verified(
            "installed-page",
            &resources[sheet].id,
            page_rule,
        ));
        let edges = vec![
            Dependency::verified("texture-page", &consumer, page_rule),
            Dependency::verified("palette", &resources[row1].id, page_rule),
            Dependency::verified("palette", &resources[row2].id, page_rule),
            Dependency::verified("area-reload", game, REPLACED),
        ];
        let r = &mut resources[sheet];
        Dependency::resolve(&mut r.dependencies, edges, &r.id)?;
    }
    for bank in [row1, row2] {
        let r = &mut resources[bank];
        let why = if bank == row1 { FRAME } else { page_rule };
        Dependency::resolve(
            &mut r.dependencies,
            vec![
                Dependency::verified("consumer-selection", &consumer, why),
                Dependency::verified("palette-stage", slus, READY),
            ],
            &r.id,
        )?;
    }
    let owner = &mut resources[code];
    Dependency::resolve(&mut owner.dependencies, links, &owner.id)?;
    for r in records.iter_mut().filter(|r| r.parent == consumer) {
        if let Some(Binding::MenuTile { tile, .. }) = r.binding.as_deref() {
            bind_tile(resources, &pages, r, *tile, TILES)?;
        }
    }
    Ok(())
}

pub(crate) fn qualify(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let game = resources[entry(resources, GAME, 0)?].id.clone();
    let slus = crate::interface::executable(resources)?;
    let mut managers = std::collections::BTreeSet::new();
    for r in resources.iter_mut().filter(|r| r.sha256 == FAIRY) {
        let (slot, why) = if r.source == MANAGER {
            (600, BOOT)
        } else {
            let a = area::source_request(&r.source).ok_or_else(invalid)?;
            if !matches!(a.index, 175..=185) || r.entry != Some(14) {
                return Err(invalid());
            }
            (
                a.slot,
                "The full AREA request installs its own #14 at 0x801EEC00. A later slot 600 replaces this copy.",
            )
        };
        if r.transfer
            .as_ref()
            .is_none_or(|t| t.slot != slot || t.admitted_with_flag_20)
            || r.load_argument != Some(0x801eec00)
            || !managers.insert(r.id.clone())
        {
            return Err(invalid());
        }
        r.dependencies
            .push(Dependency::verified("archive-request", &game, why));
        r.dependencies
            .push(Dependency::verified("facility-dispatch", &game, GATE));
        r.dependencies
            .push(Dependency::verified("palette-stage", &slus, READY));
    }
    if managers.len() != 12 {
        return Err(invalid());
    }
    for (mode, sub) in [(14, 0), (23, 0), (23, 3), (24, 0), (25, 0), (26, 0)] {
        let req = selected(mode, sub)?;
        let mut found = 0;
        for r in resources
            .iter_mut()
            .filter(|r| r.source == req.archive && (r.upload.is_some() || r.emi_type == Some(0)))
        {
            if r.transfer
                .as_ref()
                .is_none_or(|t| t.slot != req.slot || t.admitted_with_flag_20)
            {
                return Err(invalid());
            }
            let mut seen = std::collections::BTreeSet::new();
            for d in r
                .dependencies
                .iter_mut()
                .filter(|d| d.kind == "facility-loader")
            {
                let id = d.target.as_ref().ok_or_else(invalid)?;
                if !managers.contains(id) || !seen.insert(id.clone()) {
                    return Err(invalid());
                }
                *d = Dependency::verified("facility-loader", id, condition(req));
            }
            if seen != managers {
                return Err(invalid());
            }
            if r.load_argument == Some(0x801d0c00) {
                found += 1;
                r.dependencies
                    .push(Dependency::verified("palette-stage", &slus, READY));
            }
        }
        if found != 1 {
            return Err(invalid());
        }
        if !matches!(req.archive, CARDS | ALTERNATE) {
            qualify_menu(resources, records, req, &game, &slus)?;
        }
    }
    Ok(())
}
