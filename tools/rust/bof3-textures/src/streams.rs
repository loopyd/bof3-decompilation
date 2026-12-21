use crate::{
    Error, Result,
    area::{bytes, half},
    catalog::{Dependency, Resource},
    interface::{entry, executable},
    sources::RELEASE,
};
use serde::{Deserialize, Serialize};

pub(crate) const LOGO: &str = "LOGO/LOGO.EXE";
const MOVIE: &str = "LOGO/CAPCOM30.STR";
const XA: [&str; 3] = [
    "BIN/SCE_XA/S_XA00.STR",
    "BIN/BMAG_XA/MAGIC00.STR",
    "BIN/SCE_XA/VOICE.STR",
];
const SIZE: usize = 2336;
const CHUNK: usize = 2016;
const LAST: u32 = 220;
const BOOT: &str = "SYSTEM.CNF starts SLUS at 0x8014AA0C. bootMainLoop calls runLogoExe, which reads the path at 0x80149800 and calls Exec. On return the full VRAM clear precedes initMainLookupState. Reset re-enters lookup without replaying LOGO.";
const TITLE: &str = "0x8014EAB4 requests FIRST (609), waits and stages its palette. Slot callback 0x8014EC64 requests GAME (610) and waits before calling 0x801D0C04. Its first dispatch requests DEMO (607) at 0x801D0CA0. No warning image is requested or submitted on these US paths.";
const STREAM: &str = "LOGO 0x801CE724 enters playCapcomStream. 0x801CE930 installs file 1 channel 1 and primes frame 1. At 0x801CEA98, the previous frame goes to MDEC while the new frame is decoded into the other VLC buffer. Start or a read timeout can end the sequence early.";
const OUTPUT: &str = "0x801CECA4 submits twenty 24-word by 240-line RGB24 strips to the selected buffer. 0x801CE8DC flips Y 0/240 after VSync(2). Frames 173..220 skip the transfer wait. The stop test uses the prior number, so 221 is lookahead and 222..231 remain in the file. This is a display copy, with no texture-page read.";
const SELECT: &str = "SLUS 0x801636A0 and 0x80163744 take the table and file from the high nibble. Bit 15 advances the channel and skips the end marker. 0x80163B1C sets file 1 and the selected channel. The position check at 0x80163CE4 uses the following boundary minus 150 sectors, not the last audio sector.";
const XA_FILL: &str = "After each channel EOF, submodes 0 and 0x80 fill unused interleave slots. These Form 1 sectors retain 2048 data bytes and the 280-byte EDC/ECC trailer. Nonzero filler is preserved. XA audio uses 18 sound groups of 128 bytes followed by 24 reserved bytes.";
const VIDEO_FILL: &str = "MDEC sectors have duplicate XA subheaders, a 32-byte frame header, 2016 bytes of frame data or fill and a 280-byte trailer. After the declared size the first four chunks use FF. A fifth chunk uses zeros. The silent channel-0 sector at 1152 is outside the audio filter.";

fn invalid() -> Error {
    Error::Invalid("US boot path or stream sector layout disagrees with the original loader".into())
}

fn word(b: &[u8], pos: usize) -> Result<u32> {
    Ok(u32::from_le_bytes(bytes(b, pos, 4)?.try_into().unwrap()))
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Track {
    pub channel: u8,
    pub coding: u8,
    pub first: usize,
    pub stride: usize,
    pub sectors: usize,
    pub last: usize,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Frame {
    pub number: u32,
    pub sectors: Vec<usize>,
    pub data_bytes: usize,
    pub ff_fill: usize,
    pub zero_fill: usize,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Cue {
    pub id: u16,
    pub address: u32,
    pub channel: u8,
    pub first: usize,
    pub sectors: usize,
    pub start_lba: u32,
    pub stop_threshold_lba: u32,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Inventory {
    pub slot: u16,
    pub lba: u32,
    pub sectors: usize,
    pub tracks: Vec<Track>,
    pub audio_sectors: usize,
    pub fill_sectors: usize,
    pub nonzero_fill_sectors: usize,
    pub eof_sectors: Vec<usize>,
    #[serde(skip_serializing_if = "Vec::is_empty", default)]
    pub frames: Vec<Frame>,
    #[serde(skip_serializing_if = "Vec::is_empty", default)]
    pub cues: Vec<Cue>,
    pub unselected_audio_sectors: usize,
}

fn subheader(b: &[u8]) -> Result<[u8; 4]> {
    let h: [u8; 4] = b[..4].try_into().unwrap();
    if b[4..8] != h || h[0] != 1 {
        return Err(invalid());
    }
    Ok(h)
}

fn audio(b: &[u8]) -> Result<()> {
    if b[2312..].iter().any(|&v| v != 0) {
        return Err(invalid());
    }
    Ok(())
}

impl Inventory {
    fn track(&mut self, i: usize, index: usize, coding: u8) -> Result<()> {
        let t = self.tracks.get_mut(index).ok_or_else(invalid)?;
        if t.first + t.sectors * t.stride != i || coding != t.coding {
            return Err(invalid());
        }
        t.sectors += 1;
        t.last = i;
        self.audio_sectors += 1;
        Ok(())
    }

    fn xa(&mut self, id: usize, data: &[u8]) -> Result<()> {
        let stride = if id == 0 { 8 } else { 16 };
        let channels = [8, 16, 5][id];
        self.tracks = (0..channels)
            .map(|c| Track {
                channel: c as u8,
                coding: u8::from(id == 0),
                first: c,
                stride,
                sectors: 0,
                last: 0,
            })
            .collect();
        let mut ended = vec![false; channels];
        for (i, b) in data.as_chunks::<SIZE>().0.iter().enumerate() {
            let [_, channel, mode, coding] = subheader(b)?;
            let lane = i % stride;
            let last = i + 1 == self.sectors;
            if mode & 128 != 0 {
                self.eof_sectors.push(i)
            }
            if ended.get(lane).copied().unwrap_or(true) {
                if channel != 0
                    || coding != 0
                    || mode != if last { 128 } else { 0 }
                    || b[8..44].iter().any(|&x| x != 0)
                {
                    return Err(invalid());
                }
                self.fill_sectors += 1;
                self.nonzero_fill_sectors += usize::from(b[44..2056].iter().any(|&x| x != 0));
            } else {
                if mode & 127 != 0x64 || usize::from(channel) != lane {
                    return Err(invalid());
                }
                audio(b)?;
                self.track(i, lane, coding)?;
                if id == 0 && lane >= 4 {
                    self.unselected_audio_sectors += 1;
                }
                ended[lane] = mode & 128 != 0;
            }
        }
        if ended.contains(&false)
            || self.audio_sectors != [11302, 14856, 297][id]
            || self.nonzero_fill_sectors != if id == 2 { 0 } else { self.fill_sectors }
        {
            return Err(invalid());
        }
        Ok(())
    }
    fn movie(&mut self, data: &[u8]) -> Result<()> {
        self.tracks.push(Track {
            channel: 1,
            coding: 1,
            first: 8,
            stride: 8,
            sectors: 0,
            last: 0,
        });
        let mut header = &[][..];
        let mut terminal = Vec::new();
        let mut chunks = 0;
        for (i, b) in data.as_chunks::<SIZE>().0.iter().enumerate() {
            let [_, channel, mode, coding] = subheader(b)?;
            if mode & 128 != 0 {
                self.eof_sectors.push(i)
            }
            if i > 0 && i.is_multiple_of(8) {
                if mode != 0x64 {
                    return Err(invalid());
                }
                audio(b)?;
                if i == 1152 {
                    if channel != 0 || coding != 0 || b[8..].iter().any(|&x| x != 0) {
                        return Err(invalid());
                    }
                    self.unselected_audio_sectors += 1;
                    self.audio_sectors += 1;
                } else {
                    if channel != 1 {
                        return Err(invalid());
                    }
                    self.track(i, 0, coding)?;
                }
                continue;
            }
            if channel != 1 || mode & 127 != 0x42 || coding != 128 || word(b, 8)? != 0x80010160 {
                return Err(invalid());
            }
            let chunk = half(b, 12)?;
            let number = word(b, 16)?;
            if chunk == 0 {
                chunks = half(b, 14)?;
                let data_bytes = word(b, 20)? as usize;
                if number as usize != self.frames.len() + 1
                    || !(4..=5).contains(&chunks)
                    || !(8..=4 * CHUNK).contains(&data_bytes)
                    || !data_bytes.is_multiple_of(4)
                    || half(b, 24)? != 320
                    || half(b, 26)? != 240
                    || half(b, 30)? != 0x3800
                    || half(b, 34)? != 2
                    || b[28..36] != b[40..48]
                    || word(b, 36)? as usize != i
                {
                    return Err(invalid());
                }
                header = &b[14..40];
                self.frames.push(Frame {
                    number,
                    sectors: Vec::new(),
                    data_bytes,
                    ff_fill: 4 * CHUNK - data_bytes,
                    zero_fill: (chunks - 4) * CHUNK,
                });
            }
            let f = self.frames.last_mut().ok_or_else(invalid)?;
            if &b[14..40] != header || f.sectors.len() != chunk || chunk >= chunks {
                return Err(invalid());
            }
            f.sectors.push(i);
            let payload = &b[40..2056];
            let used = f.data_bytes.saturating_sub(chunk * CHUNK).min(CHUNK);
            if payload[used..]
                .iter()
                .any(|&v| v != if chunk < 4 { 255 } else { 0 })
            {
                return Err(invalid());
            }
            if number == LAST {
                terminal.extend_from_slice(&payload[..used]);
            } else if number > LAST
                && (terminal.len() != f.data_bytes
                    || used > 0
                        && terminal.get(chunk * CHUNK..chunk * CHUNK + used)
                            != Some(&payload[..used]))
            {
                return Err(invalid());
            }
        }
        if self.eof_sectors != [1154]
            || self.frames.len() != 231
            || self.audio_sectors != 144
            || self
                .frames
                .iter()
                .any(|f| f.sectors.len() * CHUNK != f.data_bytes + f.ff_fill + f.zero_fill)
        {
            return Err(invalid());
        }
        Ok(())
    }

    pub fn read(path: &str, data: &[u8]) -> Result<Self> {
        let family = XA.iter().position(|&s| s == path);
        let (slot, lba, sectors) = match family {
            Some(0) => (681, 65798, 40416),
            Some(1) => (434, 20081, 15408),
            Some(2) => (682, 106214, 3536),
            None if path == MOVIE => (883, 186252, 1155),
            _ => return Err(invalid()),
        };
        if data.len() != sectors * SIZE {
            return Err(invalid());
        }
        let mut inv = Self {
            slot,
            lba,
            sectors,
            tracks: vec![],
            audio_sectors: 0,
            fill_sectors: 0,
            nonzero_fill_sectors: 0,
            eof_sectors: vec![],
            frames: vec![],
            cues: vec![],
            unselected_audio_sectors: 0,
        };
        if let Some(id) = family {
            inv.xa(id, data)?
        } else {
            inv.movie(data)?
        }
        if inv.audio_sectors
            + inv.fill_sectors
            + inv.frames.iter().map(|f| f.sectors.len()).sum::<usize>()
            != sectors
        {
            return Err(invalid());
        }
        Ok(inv)
    }

    fn select(&mut self, slus: &[u8], id: usize) -> Result<()> {
        let base = 0x80096000;
        let slot = word(slus, 0x80183230 - base + 4 * id)?;
        let ptr = word(slus, 0x8018323c - base + 4 * id)? as usize;
        if slot != u32::from(self.slot) || ptr != [0x801839c4, 0x801832c4, 0x80183298][id] {
            return Err(invalid());
        }
        let table = bytes(slus, ptr - base, 2 * [15, 896, 10][id])?;
        let mut channel = 0;
        let mut pos = 0;
        let mut covered = vec![0; self.tracks.len()];
        while pos + 4 <= table.len() {
            let t = self.tracks.get(channel).ok_or_else(invalid)?;
            let w = half(table, pos)?;
            let first = w & 0x7fff;
            let end = half(table, pos + 2)? & 0x7fff;
            if first != covered[channel] || end <= first || end > t.sectors {
                return Err(invalid());
            }
            let start = t.first + first * t.stride;
            self.cues.push(Cue {
                id: ((id << 12) | self.cues.len()) as u16,
                address: (ptr + pos) as u32,
                channel: channel as u8,
                first: start,
                sectors: end - first,
                start_lba: self.lba + start as u32,
                stop_threshold_lba: self.lba + (t.first + end * t.stride) as u32 - 150,
            });
            covered[channel] = end;
            pos += 2;
            if w & 0x8000 != 0 {
                if end != t.sectors {
                    return Err(invalid());
                }
                channel += 1;
                pos += 2;
            }
        }
        if pos != table.len() || self.cues.len() != [11, 880, 5][id] || channel != [4, 16, 5][id] {
            return Err(invalid());
        }
        if self.unselected_audio_sectors != [340, 0, 0][id]
            || self.audio_sectors != covered.iter().sum::<usize>() + self.unselected_audio_sectors
        {
            return Err(invalid());
        }
        Ok(())
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Pump {
    pub frame: u32,
    pub lookahead: u32,
    pub wait_for_transfer: bool,
    pub stop_after_flip: bool,
    pub columns: [[u16; 4]; 20],
}

pub fn pump(
    previous: u32,
    incoming: u32,
    display_index: u8,
    start: bool,
    timed_out: bool,
) -> Result<Option<Pump>> {
    if start || timed_out {
        return Ok(None);
    }
    if previous == 0 || previous > LAST || incoming != previous + 1 || display_index > 1 {
        return Err(invalid());
    }
    Ok(Some(Pump {
        frame: previous,
        lookahead: incoming,
        wait_for_transfer: !(173..255).contains(&previous),
        stop_after_flip: previous >= LAST,
        columns: std::array::from_fn(|i| [24 * i as u16, u16::from(display_index) * 240, 24, 240]),
    }))
}

fn image(data: &[u8], base: u32, entry: u32) -> Result<()> {
    if data.get(..8) != Some(b"PS-X EXE")
        || word(data, 16)? != entry
        || word(data, 24)? != base
        || word(data, 28)? as usize + 2048 != data.len()
    {
        return Err(invalid());
    }
    Ok(())
}

fn check_call(data: &[u8], site: u32, to: u32) -> Result<()> {
    let offset = site.checked_sub(word(data, 24)?).ok_or_else(invalid)? as usize + 2048;
    if word(data, offset)? != 0x0c000000 | ((to >> 2) & 0x03ffffff) {
        return Err(invalid());
    }
    Ok(())
}

fn boot(resource: &mut Resource, data: &[u8]) -> Result<()> {
    match resource.source.as_str() {
        "SYSTEM.CNF" => {
            if !data.starts_with(b"BOOT = cdrom:\\SLUS_004.22;1\r\n") {
                return Err(invalid());
            }
            resource.kind = "disc-boot-record".into();
            resource.storage = "psx-system-cnf".into();
            resource.evidence_status = "owner-qualified".into();
            resource.decode = "disc-metadata".into();
            resource.pack = "fixed-boot-record-verified".into();
            resource.evidence.push("SYSTEM.CNF:BOOT-SLUS_004.22".into());
            resource.findings = vec![BOOT.into()];
            return Ok(());
        }
        RELEASE => {
            image(data, 0x80096800, 0x8014aa0c)?;
            if !bytes(data, 0x80149800 - 0x80096000, 17)?.starts_with(b"\\LOGO\\LOGO.EXE;1\0") {
                return Err(invalid());
            }
            for (site, to) in [
                (0x8014aaac, 0x8014aac8),
                (0x8014aae8, 0x8014aee0),
                (0x8014aef0, 0x8014e0fc),
                (0x8014af3c, 0x8017ecdc),
                (0x8014af94, 0x8014e564),
                (0x8014ab08, 0x8014b854),
                (0x8014eab4, 0x80161fdc),
                (0x8014ec44, 0x8014b854),
                (0x8014ec6c, 0x80161fdc),
                (0x8014ec94, 0x801d0c04),
                (0x80163708, 0x80163744),
                (0x80163b1c, 0x801756b0),
            ] {
                check_call(data, site, to)?;
            }
            resource.categories = vec!["interface".into(), "system-screen".into(), "font".into()];
            resource.evidence.extend([
                "SYSTEM.CNF:BOOT-SLUS_004.22,PS-X-EXE+0x10:0x8014AA0C".into(),
                "0x8015012C,0x8014FA58:glyph-consumers".into(),
                "0x8014EAB4:FIRST-request".into(),
            ]);
            resource.findings = vec![BOOT.into(), TITLE.into(), SELECT.into()];
        }
        LOGO => {
            image(data, 0x801ce000, 0x801ce724)?;
            if word(data, 0x801d8bb0 - 0x801cd800)? != 186252
                || word(data, 0x801eb428 - 0x801cd800)? != 0x1f801040
                || word(data, 0x801eb42c - 0x801cd800)? != 0x1f801070
                || bytes(data, 0x801eb430 - 0x801cd800, 0x3d0)?
                    .iter()
                    .any(|&v| v != 0)
                || word(data, 0x801ce750 - 0x801cd800)?
                    != 0x08000000 | ((0x801cedfcu32 >> 2) & 0x03ffffff)
            {
                return Err(invalid());
            }
            for (site, to) in [
                (0x801cee20, 0x801ce760),
                (0x801cee3c, 0x801cea98),
                (0x801ce970, 0x801d7088),
                (0x801cea64, 0x801d7578),
                (0x801ceb58, 0x801d6f50),
                (0x801ceb68, 0x801d6fcc),
                (0x801ceb98, 0x801d7578),
                (0x801cebd8, 0x801ce8dc),
            ] {
                check_call(data, site, to)?;
            }
            resource.categories = vec!["system-screen".into()];
            resource.decode = "mdec-display-controller-verified".into();
            resource.pack = "fixed-video-code-and-tables-verified".into();
            resource.evidence.extend([
                "0x801CEA98:CAPCOM30-MDEC-consumer".into(),
                "0x801D7578:DecDCTvlc-loads-0x801DAC24-and-0x801EAC24".into(),
            ]);
            resource.findings=vec![STREAM.into(),OUTPUT.into(),"The executable supplies the scheduler, decoder lookup tables and display state. Its graphics input is the separate STR stream.".into()];
        }
        _ => return Err(invalid()),
    }
    resource.kind = "executable".into();
    resource.storage = "ps-x-exe".into();
    Ok(())
}

pub(crate) fn annotate(r: &mut Resource, data: &[u8]) -> Result<()> {
    if !r.source.ends_with(".STR") {
        return boot(r, data);
    }
    let inventory = Inventory::read(&r.source, data)?;
    let video = !inventory.frames.is_empty();
    r.stream = Some(inventory);
    r.kind = if video {
        "media-owned-stream"
    } else {
        "audio-owned-stream"
    }
    .into();
    r.storage = "2336-byte-sector-stream".into();
    r.decode = if video {
        "mdec-and-xa-sectors-verified"
    } else {
        "xa-sectors-verified"
    }
    .into();
    r.pack = "owner-stream-preservation-verified".into();
    r.evidence_status = "owner-qualified".into();
    r.evidence.extend([
        "tools/rust/bof3-audio/src/xa/reference.rs:complete-original-disc-extent".into(),
        "tools/rust/bof3-audio/src/archive/mod.rs:XaImage-sector-inventory".into(),
        format!(
            "bin/harness media str inspect {} --json:qualified-original-sector-and-frame-inventory",
            r.source
        ),
    ]);
    r.dependencies.push(Dependency::verified("audio-owner","tools/rust/bof3-audio/src/xa/extraction.rs",
        "The audio owner handles XA sound groups. The texture package retains all original sectors, including every unused slot."));
    if video {
        r.categories = vec!["system-screen".into()];
        r.evidence.extend([
            "LOGO/LOGO.EXE@0x801CEDFC:CAPCOM30-playback-entry".into(),
            "LOGO/LOGO.EXE@0x801CEA98:MDEC-frame-consumer".into(),
        ]);
        r.dependencies.push(Dependency::verified("video-owner","tools/python/harness/media/str_media.py",
            "The media owner inspects STR frame chunks and provides reversible sector wrapping and desktop conversion."));
        r.findings = vec![STREAM.into(), OUTPUT.into(), VIDEO_FILL.into()];
    } else {
        r.findings = vec![SELECT.into(), XA_FILL.into()];
        if r.source == XA[0] {
            r.findings.push("S_XA00 channels 4..7 contain 340 audio sectors outside the cue table. Channels 4 and 7 repeat the sound groups in cues 4 and 7. Channels 5 and 6 include distinct audio.".into());
        }
    }
    Ok(())
}

pub(crate) fn qualify(resources: &mut [Resource], slus: &[u8]) -> Result<()> {
    let index = |path: &str| {
        resources
            .iter()
            .position(|r| r.source == path)
            .ok_or_else(invalid)
    };
    let boot = index("SYSTEM.CNF")?;
    let code = index(RELEASE)?;
    let logo = index(LOGO)?;
    let movie = index(MOVIE)?;
    let exe = executable(resources)?;
    let player = resources[logo].id.clone();
    let mut links = vec![Dependency::verified("boot-executable", &player, BOOT)];
    for (file, num, slot) in [("FIRST", 3, 609), ("GAME", 1, 610), ("DEMO", 3, 607)] {
        let i = entry(resources, &format!("BIN/ETC/{file}.EMI"), num)?;
        if resources[i]
            .transfer
            .as_ref()
            .is_none_or(|t| t.slot != slot)
        {
            return Err(invalid());
        }
        links.push(Dependency::verified(
            "boot-archive",
            &resources[i].id,
            TITLE,
        ));
    }
    resources[boot]
        .dependencies
        .push(Dependency::verified("boot", &exe, BOOT));
    let video = resources[movie].id.clone();
    resources[logo].dependencies.extend([
        Dependency::verified("boot-caller", &exe, BOOT),
        Dependency::verified("video-input", &video, STREAM),
    ]);
    let lba = |i: usize| word(slus, 0x80182444 - 0x80096000 + 4 * i);
    if lba(884)? != 187407 || lba(885)? != 187467 {
        return Err(invalid());
    }
    for r in resources.iter_mut() {
        if let Some(inv) = &mut r.stream {
            let i = usize::from(inv.slot);
            if inv.lba != lba(i)? || inv.lba + inv.sectors as u32 > lba(i + 1)? {
                return Err(invalid());
            }
            if let Some(id) = XA.iter().position(|&s| s == r.source) {
                inv.select(slus, id)?;
                links.push(Dependency::verified("xa-input", &r.id, SELECT));
                r.dependencies.push(Dependency::verified(
                    "stream-byte-disposition",
                    &exe,
                    XA_FILL,
                ));
            } else {
                r.dependencies.extend([
                    Dependency::verified("stream-byte-disposition", &player, VIDEO_FILL),
                    Dependency::verified("display-handoff", &player, OUTPUT),
                ]);
            }
        }
    }
    resources[code].dependencies.extend(links);
    Ok(())
}
