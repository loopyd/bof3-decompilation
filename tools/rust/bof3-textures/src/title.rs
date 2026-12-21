use crate::{
    Error, Result,
    area::{bytes, half},
    catalog::{Dependency, Resource},
    facility::{Tile, install},
    graphics::Field,
    interface::{entry, executable},
    record::{Binding, Builder, Record},
    scene::tag,
    vram::Pages,
};

const GAME: &str = "BIN/ETC/GAME.EMI";
const FIRST: &str = "BIN/ETC/FIRST.EMI";
const DEMO: &str = "BIN/ETC/DEMO.EMI";
const SCENE: &str = "BIN/SCENARIO/SCENA16.EMI";
const MINE: &str = "BIN/WORLD00/AREA004.EMI";
const LAST: &str = "BIN/WORLD00/AREA002.EMI";
const TABLE: usize = 0x801d1c6c - 0x801d0c00;
const PAGES: [u16; 20] = [
    0, 0x2f, 0xbb, 0xbb, 0xb9, 0xb9, 0, 0xbd, 0xbd, 0xbd, 0x9d, 0x85, 0x87, 0x89, 0x8b, 0xd9, 0xd9,
    0, 0, 0xbd,
];

fn invalid() -> Error {
    Error::Invalid("invalid US title row or attract selection".into())
}

fn rows(selector: u8) -> std::ops::RangeInclusive<u16> {
    match selector {
        1 => 480..=480,
        10 => 483..=494,
        _ => 484..=491,
    }
}

pub fn tile(data: &[u8], selector: u8) -> Result<Option<Tile>> {
    let i = usize::from(selector);
    let page = *PAGES.get(i).ok_or_else(invalid)?;
    if page == 0 {
        return Ok(None);
    }
    let b = bytes(data, TABLE + 10 * i, 10)?;
    let row = half(b, 8)? as u16;
    if b[1] != 0 || b[3] != 0 || !rows(selector).contains(&row) {
        return Err(invalid());
    }
    Tile {
        page,
        clut: Some(row << 6),
        uv: [b[0], b[2]],
        size: [half(b, 4)? as u16, half(b, 6)? as u16],
        consumer: 0x801d17d8,
    }
    .bounded()
    .map(Some)
}

pub(crate) fn validate(r: &Resource, data: &[u8]) -> Result<()> {
    if r.sha256 == crate::screen::TITLE {
        for i in 0..20 {
            tile(data, i)?;
        }
    }
    Ok(())
}

pub(crate) fn configure(r: &mut Resource, data: &[u8]) -> Result<()> {
    for (i, pc) in [
        0x801d0c90u32,
        0x801d0d5c,
        0x801d0d94,
        0x801d0df0,
        0x801d0e54,
        0x801d0f00,
        0x801d0fb8,
        0x801d1000,
    ]
    .iter()
    .enumerate()
    {
        if bytes(data, 0x104c + i * 4, 4)? != pc.to_le_bytes() {
            return Err(invalid());
        }
    }
    r.decode = "title-screen-verified".into();
    r.pack = "title-rectangles-verified".into();
    r.findings = vec![TITLE.into(), IDLE.into()];
    for i in 0..20 {
        if tile(data, i)?.is_none() {
            continue;
        }
        let at = TABLE + 10 * usize::from(i);
        r.graphics.choice(at, Field::PanelU, 0..=255);
        r.graphics.choice(at + 2, Field::PanelV, 0..=255);
        r.graphics.choice(at + 4, Field::ScreenWidth, 1..=256);
        r.graphics.choice(at + 6, Field::ScreenHeight, 1..=256);
        if i != 1 {
            r.graphics.choice(at + 8, Field::ScreenRow, rows(i));
        }
    }
    Ok(())
}

fn position(selector: u8) -> Option<[i16; 2]> {
    Some(match selector {
        1 => [262, 130],
        2 => [26, 24],
        3 => [266, 136],
        4 | 15 => [-6, 28],
        5 | 16 => [218, 28],
        7 => [48, 184],
        8 => [12, 200],
        19 => [12, 212],
        9 => [172, 212],
        10 => [192, 4],
        _ => return None,
    })
}

pub(crate) fn records(b: &mut Builder<'_>, data: &[u8]) -> Result<()> {
    for i in 0..20u8 {
        let at = TABLE + 10 * usize::from(i);
        let Some(t) = tile(data, i)? else {
            let id = b.add("title-unused", at, 10, format!("system-screen/unused-{i}"))?;
            let r = b.record_mut(&id);
            r.pack = "fixed-unread-title-row-verified".into();
            r.evidence.push(
                "All 13 calls to 0x801D17D8 select other rows. Keep this unused row intact.".into(),
            );
            continue;
        };
        let kind = if i == 10 {
            "attract-logo"
        } else {
            "title-region"
        };
        crate::screen::region(
            b,
            kind,
            at,
            10,
            Binding::ScreenRegion {
                selector: i,
                uv: t.uv,
                size: t.size,
                position: position(i),
                page: t.page,
                cluts: vec![t.clut.ok_or_else(invalid)?],
                advance: None,
                consumer: t.consumer,
            },
        )?;
    }
    Ok(())
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Draw {
    pub selector: u8,
    pub tile: Tile,
    pub at: [i16; 2],
    pub layer: u8,
    pub shade: u8,
    pub translucent: bool,
}

pub fn start_labels(slots: [u8; 2], fading: bool, shades: [u8; 2]) -> Result<Vec<Draw>> {
    if slots.iter().any(|&s| s > 3) {
        return Err(invalid());
    }
    let has_save = slots.contains(&0);
    let mut draws = Vec::with_capacity(4);
    for (selector, at, width) in [
        (0, [96, if has_save { 80 } else { 96 }], 128),
        (1, [92, 112], 144),
    ] {
        if selector == 1 && !has_save {
            break;
        }
        let shade = shades[usize::from(selector)];
        let label = Draw {
            selector,
            tile: Tile {
                page: 0x2e,
                clut: Some(0x78c2),
                uv: [0, selector * 16],
                size: [width, 16],
                consumer: 0x801e6e18,
            },
            at,
            layer: 1,
            shade,
            translucent: fading,
        };
        if fading {
            draws.push(Draw {
                tile: Tile {
                    page: 0x4e,
                    clut: Some(0x7ac0),
                    ..label.tile
                },
                shade: shade.wrapping_mul(2),
                ..label
            });
        }
        draws.push(label);
    }
    Ok(draws)
}

fn draw(data: &[u8], selector: u8, shade: u8, translucent: bool, scroll: i16) -> Result<Draw> {
    let at = match selector {
        11..=14 => [320 - scroll + 255 * i16::from(selector - 11), 24],
        _ => position(selector).ok_or_else(invalid)?,
    };
    Ok(Draw {
        selector,
        tile: tile(data, selector)?.ok_or_else(invalid)?,
        at,
        layer: if selector == 1 { 1 } else { 2 },
        shade,
        translucent,
    })
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Step {
    Draw,
    FadeToAttract,
    FadeToStart,
    Attract,
    Start,
}

#[derive(Clone, Copy, Debug)]
pub struct Title {
    scroll: i16,
    mural: u8,
    wait: Option<u16>,
    idle: u16,
    lettering: u8,
    logo: u8,
    blink: u8,
    step: Step,
}

impl Default for Title {
    fn default() -> Self {
        Self {
            scroll: 200,
            mural: 0,
            wait: None,
            idle: 0,
            lettering: 0,
            logo: 0,
            blink: 0,
            step: Step::Draw,
        }
    }
}

impl Title {
    pub fn step(&self) -> Step {
        self.step
    }
    fn prompt(&self) -> bool {
        self.mural == 0 && self.lettering == 128 && self.logo == 128
    }
    pub fn frame(&mut self, data: &[u8], start_ready: bool, fade_done: bool) -> Result<Vec<Draw>> {
        let mut state = *self;
        let mut output = Vec::new();
        state.advance(start_ready, fade_done);
        if !matches!(state.step, Step::Attract | Step::Start) {
            state.background(data, &mut output)?;
            if state.wait == Some(0) {
                state.foreground(data, &mut output)?;
            }
        }
        *self = state;
        Ok(output)
    }
    fn advance(&mut self, start_ready: bool, fade_done: bool) {
        match self.step {
            Step::FadeToAttract if fade_done => self.step = Step::Attract,
            Step::FadeToStart if fade_done => self.step = Step::Start,
            Step::Draw if start_ready && self.prompt() => self.step = Step::FadeToStart,
            Step::Draw if self.wait != Some(0) => {
                if start_ready && self.scroll != 200 {
                    self.wait = Some(0);
                } else if let Some(ticks) = self.wait {
                    self.wait = Some(ticks - 1);
                } else if self.mural == 128 {
                    self.wait = Some(360);
                }
            }
            Step::Draw => {
                self.idle += 1;
                if self.idle == 900 {
                    self.step = Step::FadeToAttract;
                }
            }
            _ => (),
        }
    }

    fn background(&mut self, data: &[u8], output: &mut Vec<Draw>) -> Result<()> {
        if self.wait == Some(0) && self.mural == 0 {
            return Ok(());
        }
        self.scroll += 2;
        for i in self.scroll / 640..4 {
            if self.wait == Some(0) {
                self.mural = self.mural.saturating_sub(1);
            } else {
                self.mural = (self.mural + 1).min(128);
            }
            if self.mural != 0 {
                output.push(draw(data, i as u8 + 11, self.mural, false, self.scroll)?);
            }
        }
        Ok(())
    }

    fn foreground(&mut self, data: &[u8], output: &mut Vec<Draw>) -> Result<()> {
        self.lettering = (self.lettering + 2).min(128);
        self.logo = (self.logo + 4).min(128);
        for i in [1, 8, 19, 9] {
            output.push(draw(data, i, self.lettering, self.lettering < 128, 0)?);
        }
        if self.prompt() {
            self.blink = self.blink.wrapping_add(1) & 63;
            let shade = self.blink.min(64 - self.blink) * 4;
            output.push(draw(data, 7, shade, false, 0)?);
        } else {
            self.blink = 0;
        }
        for i in [2, 3] {
            output.push(draw(data, i, self.lettering, self.lettering < 128, 0)?);
        }
        if self.logo < 128 {
            for i in [15, 16] {
                output.push(draw(data, i, self.logo, true, 0)?);
            }
        }
        for i in [4, 5] {
            output.push(draw(data, i, self.logo, self.logo < 128, 0)?);
        }
        Ok(())
    }
}

#[derive(Clone, Copy, Debug)]
pub struct Attract {
    pub enabled: bool,
    pub visible: bool,
}

impl Attract {
    pub fn area(&mut self, id: u16) {
        match id {
            2 | 4 => self.enabled = true,
            31 => self.enabled = false,
            _ => (),
        }
    }

    pub fn frame(
        &mut self,
        data: &[u8],
        mode: u8,
        progress: u16,
        fade_done: bool,
    ) -> Result<Option<Draw>> {
        if mode == 5 && progress == 2 && fade_done {
            self.enabled = false;
        }
        if !self.enabled || !self.visible {
            return Ok(None);
        }
        draw(data, 10, 128, false, 0).map(Some)
    }
}

const TITLE: &str = "GAME#1 0x801D0CA0 requests slot 607. After readiness it stages DEMO#7 rows 484..491. 0x801D17D8 reads 10 bytes per selector. FIRST supplies selector 1, DEMO#3..5 supply the logo and labels. 0x801D1A98 draws #6 in four panels, 255 pixels apart.";
const IDLE: &str = "The mural advances two pixels per update. After the 360-count hold the title fades in. The 900-count idle branch waits for a completed fade before 0x801D0EC0 requests SCENA16. Start first skips the mural, then selects 0x80196F78 once the prompt is active.";
const LOGO: &str = "SCENA16 requests AREA004 at 0x801F6CF8 and 0x801F757C. 0x801F6D90 sets 0x80143C30 for areas 4 and 2 and clears it for 31. 0x801D11E4 clears it on a completed mode-5 transition in state 2. Both this latch and 0x8014832E must be nonzero for 0x801D12B4.";
const CARRY: &str = "After AREA004#14, neither AREA031 nor AREA002 replaces page 0x9d. A submitted selector 10 in AREA002 uses its newly staged row 494 from #11. In AREA004 it uses #12. AREA031 skips the draw.";
const STAGE: &str = "0x8014E284 stages 32 rows after the ready poll. GAME#1 signals upload at 0x801D0CEC. Changed AREA requests stage at GAME#0 0x8019FBFC and signal at 0x8019FC0C. Apply later fades to the active words.";

const START: &str = "BIN/ETC/START.EMI";
const LABEL: &str = "GAME#1 0x801D102C installs 0x80196F78. GAME#0 requests START at 0x80197004 and stages at 0x8019702C. Both labels use START#5 at (896,0), START#6 at (32,483). A skipped load retains the incoming page and colors. No completed menu follows an interrupted load.";
const FADE: &str = "The title opens input after DEMO staging and clears the gate before SCENA16. START keeps DEMO#7 at (0,491). 0x801E42E4 and 0x801E435C subtract with twice the shade, then add the label. 0x801E442C and 0x801E4614 omit the subtraction and draw opaque.";
const SLOTS: &str = "0x801E7348 returns two card results. If either is zero draw NEW GAME at (96,80) and LOAD GAME at (92,112). Otherwise draw only NEW GAME at (96,96).";

fn labels(resources: &mut [Resource], records: &mut [Record], title: &Pages) -> Result<()> {
    use crate::residency::Load;
    let sheet = entry(resources, START, 5)?;
    let base = entry(resources, START, 6)?;
    let code = entry(resources, START, 8)?;
    let fade = entry(resources, DEMO, 7)?;
    let game = entry(resources, GAME, 0)?;
    if [sheet, base, code].iter().any(|&i| {
        resources[i]
            .transfer
            .as_ref()
            .is_none_or(|t| t.slot != 616 || t.admitted_with_flag_20)
    }) {
        return Err(invalid());
    }
    for mode in [
        Load::Bypassed,
        Load::AudioOnly,
        Load::Interrupted,
        Load::Completed,
    ] {
        let mut pages = title.clone();
        for (i, r) in resources
            .iter()
            .enumerate()
            .filter(|(_, r)| r.source == START)
        {
            pages.install(i, r, mode)?;
        }
        let (image, palette) = match mode {
            Load::Completed => {
                pages.stage(0x78c0, 256)?;
                pages.stage(0x7ac0, 256)?;
                (Some(sheet), Some(base))
            }
            Load::Interrupted => (None, title.active(0x78c2, 16)),
            _ => (title.page(0x2e), title.active(0x78c2, 16)),
        };
        if pages.page(0x2e) != image
            || pages.page(0x4e) != image
            || pages.active(0x78c2, 16) != palette
            || pages.active(0x7ac0, 16) != Some(fade)
        {
            return Err(invalid());
        }
    }
    let consumer = resources[code].id.clone();
    let owner = resources[game].id.clone();
    let image = resources[sheet].id.clone();
    let colors = resources[base].id.clone();
    let mask = resources[fade].id.clone();
    let palettes = [
        Dependency::verified("palette", &colors, LABEL),
        Dependency::verified("palette", &mask, FADE),
    ];
    let mut seen = [false; 2];
    for r in records.iter_mut().filter(|r| r.kind == "start-label") {
        let Some(Binding::InterfaceSprite {
            selector: Some(n @ 0..=1),
            ..
        }) = r.binding.as_deref()
        else {
            return Err(invalid());
        };
        if r.parent != image || std::mem::replace(&mut seen[usize::from(*n)], true) {
            return Err(invalid());
        }
        r.evidence_status = "consumer-qualified".into();
        r.evidence.extend([
            "START#8@0x801E4160,0x801E6D88:two-card-label-layout".into(),
            "START#8@0x801E6E6C,0x801E6F24:fade-and-normal-passes".into(),
        ]);
        let mut links = palettes.to_vec();
        links.push(Dependency::verified("texture-source", &image, LABEL));
        links.push(Dependency::verified("label-selection", &consumer, SLOTS));
        Dependency::resolve(&mut r.dependencies, links, &r.id)?;
        resources[fade].uses.push(r.id.clone());
    }
    if !seen.into_iter().all(|v| v) {
        return Err(invalid());
    }
    let mut links = palettes.to_vec();
    links.push(Dependency::verified("texture-page", &consumer, LABEL));
    Dependency::resolve(&mut resources[sheet].dependencies, links, &image)?;
    Dependency::resolve(
        &mut resources[base].dependencies,
        vec![
            Dependency::verified("consumer-selection", &consumer, SLOTS),
            Dependency::verified("palette-stage", &owner, LABEL),
        ],
        &colors,
    )?;
    resources[fade]
        .dependencies
        .push(Dependency::verified("consumer-selection", &consumer, FADE));
    resources[code].dependencies.extend(palettes);
    resources[code]
        .dependencies
        .push(Dependency::verified("texture-source", &image, LABEL));
    Ok(())
}

pub(crate) fn qualify(resources: &mut [Resource], records: &mut [Record]) -> Result<()> {
    let slus = executable(resources)?;
    let code = entry(resources, GAME, 1)?;
    let scene = entry(resources, SCENE, 0)?;
    let colors = entry(resources, DEMO, 7)?;
    let logo = entry(resources, MINE, 14)?;
    let mine = entry(resources, MINE, 12)?;
    let last = entry(resources, LAST, 11)?;
    let font = entry(resources, FIRST, 3)?;
    let base = entry(resources, FIRST, 8)?;
    let mut pages = Pages::new(&[])?;
    install(&mut pages, resources, FIRST)?;
    stored_logos(resources, &pages, &slus)?;
    install(&mut pages, resources, DEMO)?;
    labels(resources, records, &pages)?;
    if pages.active(0x7800, 256) != Some(base)
        || (484..=491).any(|row| pages.active(row << 6, 256) != Some(colors))
    {
        return Err(invalid());
    }
    let consumer = resources[code].id.clone();
    let palette = resources[colors].id.clone();
    let mut uses = vec![
        Dependency::verified("texture-source", &resources[font].id, TITLE),
        Dependency::verified("palette", &resources[base].id, TITLE),
        Dependency::verified("palette", &palette, TITLE),
        Dependency::verified("scenario", &resources[scene].id, IDLE),
    ];
    let mut sheets = [0; 4];
    for (j, num) in sheets.iter_mut().enumerate() {
        *num = entry(resources, DEMO, 3 + j)?;
        let r = &mut resources[*num];
        if r.transfer.as_ref().is_none_or(|t| t.slot != 607) {
            return Err(invalid());
        }
        uses.push(Dependency::verified("texture-source", &r.id, TITLE));
        Dependency::resolve(
            &mut r.dependencies,
            vec![
                Dependency::verified("palette", &palette, TITLE),
                Dependency::verified("texture-page", &consumer, TITLE),
            ],
            &r.id,
        )?;
    }
    let p = &mut resources[colors];
    Dependency::resolve(
        &mut p.dependencies,
        vec![
            Dependency::verified("consumer-selection", &consumer, TITLE),
            Dependency::verified("archive-request", &consumer, TITLE),
            Dependency::verified("palette-stage", &slus, STAGE),
        ],
        &p.id,
    )?;
    let mut count = 0;
    for r in records
        .iter_mut()
        .filter(|r| r.source == GAME && r.kind == "title-region")
    {
        let Some(Binding::ScreenRegion { selector, page, .. }) = r.binding.as_deref() else {
            return Err(invalid());
        };
        let (sheet, bank) = match *selector {
            1 => (font, base),
            4 | 5 | 15 | 16 => (sheets[0], colors),
            2 | 3 => (sheets[1], colors),
            7..=9 | 19 => (sheets[2], colors),
            11..=14 => (sheets[3], colors),
            _ => return Err(invalid()),
        };
        if pages.page(*page) != Some(sheet) {
            return Err(invalid());
        }
        r.pack = "title-rectangle-verified".into();
        Dependency::resolve(
            &mut r.dependencies,
            vec![
                Dependency::verified("texture-source", &resources[sheet].id, TITLE),
                Dependency::verified("palette", &resources[bank].id, TITLE),
            ],
            &r.id,
        )?;
        count += 1;
    }
    if count != 15
        || resources[scene]
            .transfer
            .as_ref()
            .is_none_or(|t| t.slot != 677)
    {
        return Err(invalid());
    }
    for (source, bank) in [(MINE, 12), ("BIN/WORLD00/AREA031.EMI", 8), (LAST, 11)] {
        install(&mut pages, resources, source)?;
        if pages.page(0x9d) != Some(logo)
            || pages.active(0x7b80, 256) != Some(entry(resources, source, bank)?)
        {
            return Err(invalid());
        }
    }
    let mut targets = records.iter_mut().filter(|r| r.kind == "attract-logo");
    let r = targets.next().ok_or_else(invalid)?;
    if targets.next().is_some() {
        return Err(invalid());
    }
    r.pack = "attract-rectangle-verified".into();
    let links = vec![
        Dependency::verified("scenario", &resources[scene].id, LOGO),
        Dependency::verified("texture-source", &resources[logo].id, LOGO),
        Dependency::verified("palette", &resources[mine].id, CARRY),
        Dependency::verified("palette", &resources[last].id, CARRY),
    ];
    uses.extend(links.iter().cloned());
    Dependency::resolve(&mut r.dependencies, links, &r.id)?;
    resources[last].uses.push(r.id.clone());
    tag(&mut resources[last].categories, "system-screen");
    let links = vec![
        Dependency::verified("texture-page", &consumer, LOGO),
        Dependency::verified("palette", &resources[mine].id, CARRY),
        Dependency::verified("palette", &resources[last].id, CARRY),
    ];
    let image = &mut resources[logo];
    Dependency::resolve(&mut image.dependencies, links, &image.id)?;
    let controller = resources[entry(resources, GAME, 0)?].id.clone();
    for i in [mine, last] {
        let bank = &mut resources[i];
        Dependency::resolve(
            &mut bank.dependencies,
            vec![
                Dependency::verified("consumer-selection", &consumer, CARRY),
                Dependency::verified("palette-stage", &controller, STAGE),
            ],
            &bank.id,
        )?;
    }
    let script = &mut resources[scene];
    script.findings = vec![LOGO.into(), CARRY.into()];
    Dependency::resolve(
        &mut script.dependencies,
        vec![
            Dependency::verified("attract-request", &consumer, IDLE),
            Dependency::verified("area-request", &controller, LOGO),
        ],
        &script.id,
    )?;
    Dependency::resolve(&mut resources[code].dependencies, uses, &consumer)
}

pub(crate) const LOGO_ROW: &str =
    "54a7ea6d69ff675bf1e07ba1fcd488e44ebcb50c9ad945bf1068abd43791269a";
pub(crate) const STORED: &str = "FIRST#12 and AREA024#9 match DEMO#3. FIRST#13 row 506 matches DEMO#7 row 484. Use this pairing for a stored-image preview. The title reads DEMO at X=576 with rows 484 and 491.";
const PRELOAD: &str = "SLUS 0x8014EAB4..0x8014EC20 loads FIRST and stages row 506. GAME#1 state zero calls 0x801D0C90. The completed DEMO#5 replaces (832,256) before selectors 4/5 or 15/16 draw. A skipped request leaves the incoming bytes without a title draw.";
const MINE_COPY: &str = "GAME 0x8019FB84..0x8019FBFC requests 683+24 on a change. AREA024 writes no row 506. Its FT4 at 0x801F2E18 uses X=704, Y=256. The modes at 0x801F3D7C and 0x801F3F50 precede an untextured triangle and line. SCENA16 never selects AREA024. Keep the stored copy independent.";
const MINES: &str = "BIN/WORLD00/AREA024.EMI";

fn stored_logos(resources: &mut [Resource], boot: &Pages, slus: &str) -> Result<()> {
    use crate::residency::Load;
    let first = entry(resources, FIRST, 12)?;
    let bank = entry(resources, FIRST, 13)?;
    let mine = entry(resources, MINES, 9)?;
    let game = entry(resources, GAME, 0)?;
    let control = entry(resources, MINES, 14)?;
    let title = entry(resources, DEMO, 3)?;
    let labels = entry(resources, DEMO, 5)?;
    let colors = entry(resources, DEMO, 7)?;
    if boot.page(0x9d) != Some(first)
        || boot.active(0x7e80, 256) != Some(bank)
        || resources[bank].sha256 != LOGO_ROW
    {
        return Err(invalid());
    }
    let mut pages = boot.clone();
    install(&mut pages, resources, DEMO)?;
    if pages.page(0xb9) != Some(title)
        || pages.page(0xd9) != Some(title)
        || pages.page(0x9d) != Some(labels)
        || pages.active(0x7900, 256) != Some(colors)
        || pages.active(0x7ac0, 256) != Some(colors)
    {
        return Err(invalid());
    }
    let mut field = pages.clone();
    install(&mut field, resources, MINES)?;
    if field.page(0x9d) != Some(mine)
        || field.page(0x3b) != Some(entry(resources, MINES, 7)?)
        || field.active(0x7e80, 256) != Some(bank)
    {
        return Err(invalid());
    }
    for (before, next) in [(boot, labels), (&pages, mine)] {
        for mode in [
            Load::Bypassed,
            Load::AudioOnly,
            Load::Interrupted,
            Load::Completed,
        ] {
            let mut branch = before.clone();
            branch.install(next, &resources[next], mode)?;
            let expected = match mode {
                Load::Completed => Some(next),
                Load::Interrupted => None,
                _ => before.page(0x9d),
            };
            if branch.page(0x9d) != expected
                || branch.active(0x7e80, 256) != before.active(0x7e80, 256)
            {
                return Err(invalid());
            }
        }
    }
    for (i, slot, request, owner, why) in [
        (first, 609, slus.to_string(), labels, PRELOAD),
        (mine, 707, resources[game].id.clone(), control, MINE_COPY),
    ] {
        if resources[i].sha256 != resources[title].sha256
            || resources[i]
                .transfer
                .as_ref()
                .is_none_or(|t| t.slot != slot)
        {
            return Err(invalid());
        }
        let links = vec![
            Dependency::verified("archive-request", &request, why),
            Dependency::verified("texture-page", &resources[owner].id, why),
            Dependency::verified("palette", &resources[bank].id, STORED),
            Dependency::verified("stored-layout", &resources[title].id, STORED),
        ];
        let r = &mut resources[i];
        Dependency::resolve(&mut r.dependencies, links, &r.id)?;
        r.findings = vec![STORED.into(), why.into()];
        let stored = r.id.clone();
        let palette = &mut resources[bank];
        palette.uses.push(stored);
        palette.uses.sort();
        palette.uses.dedup();
    }
    resources[bank].findings.push(STORED.into());
    Ok(())
}
