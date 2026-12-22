//! File-backed memory in the two digest-qualified US executables.
//! All addresses below are load addresses. An overlay destination may extend
//! beyond this image, but only bytes stored in the executable count here.

use std::ops::Range;

use bof3_textures::ranges::NontextRange;

use crate::executable::Text;

const HEADER: usize = 0x800;
const ALIGNMENT: &str =
    "Zero alignment between a terminated executable allocation and the next aligned object";
const SDK_ID: &str =
    "Psy-Q source revision string and alignment, reached by the SDK module identification word";
const SDK_TAG: &str =
    "Eight-byte Ps object marker between complete Psy-Q sections, outside control flow";
const BIOS: &str = "Psy-Q BIOS call veneers, A0/B0/C0 vector and selector in the JR delay slot";
const DIRECTORY: &str = "US file sector directory. SLUS 0x8016216C indexes the same 888 increasing words as LOGO 0x801CEE1C";
const INTERRUPTS: &str = "Psy-Q video and timer registers, VSync and interrupt state, handlers and DMA channels. SLUS 0x80174704, 0x801748E8, 0x8017513C and LOGO 0x801CEF18, 0x801CF0FC, 0x801CF950";
const CD: &str = "Psy-Q command and interrupt names by pointer, CD buffers, status bytes and port addresses. SLUS 0x801755F0, 0x80175624, 0x80175DA4, 0x80176E20 and LOGO 0x801CFE34, 0x801CFE68, 0x801D05E8, 0x801D1664";
const GRAPHICS: &str = "Psy-Q GPU driver vectors, debug callback and register, queue, environment and DMA state. SLUS 0x8017A768, 0x8017AF68, 0x8017CB44 and LOGO 0x801D35AC, 0x801D3DAC, 0x801D5988";

struct Image<'a> {
    data: &'a [u8],
    load: u32,
    fields: Vec<NontextRange>,
}

impl<'a> Image<'a> {
    fn open(data: &'a [u8], load: u32, pc: u32) -> Option<Self> {
        let header = data.get(..HEADER)?;
        let word = |at: usize| {
            let bytes = header.get(at..at + 4)?.try_into().ok()?;
            Some(u32::from_le_bytes(bytes))
        };
        if !header.starts_with(b"PS-X EXE")
            || word(0x10)? != pc
            || word(0x18)? != load
            || word(0x1c)? as usize != data.len() - HEADER
            || word(0x30)? != 0x801f_fff0
            || !header[0x4c..].starts_with(b"Sony Computer Entertainment Inc. for ")
        {
            return None;
        }
        Some(Self {
            data,
            load,
            fields: vec![NontextRange {
                offset: 0,
                length: HEADER,
                evidence: "PS-X EXE header. Entry PC, load interval, stack address, territory identification and sector fill",
            }],
        })
    }

    fn offset(&self, address: u32) -> Option<usize> {
        HEADER.checked_add(address.checked_sub(self.load)? as usize)
    }

    fn bytes(&self, addresses: Range<u32>) -> Option<&[u8]> {
        self.data
            .get(self.offset(addresses.start)?..self.offset(addresses.end)?)
    }

    fn add(&mut self, addresses: Range<u32>, evidence: &'static str) -> Option<()> {
        let length = self.bytes(addresses.clone())?.len();
        self.fields.push(NontextRange {
            offset: self.offset(addresses.start)?,
            length,
            evidence,
        });
        Some(())
    }

    fn zero(&mut self, addresses: Range<u32>, evidence: &'static str) -> Option<()> {
        if self.bytes(addresses.clone())?.iter().any(|&b| b != 0) {
            return None;
        }
        self.add(addresses, evidence)
    }

    fn words(&self, addresses: Range<u32>) -> Option<impl Iterator<Item = u32> + '_> {
        let (words, tail) = self.bytes(addresses)?.as_chunks::<4>();
        tail.is_empty()
            .then(|| words.iter().copied().map(u32::from_le_bytes))
    }

    fn pointers(
        &mut self,
        addresses: Range<u32>,
        target: Range<u32>,
        evidence: &'static str,
    ) -> Option<()> {
        if !self
            .words(addresses.clone())?
            .all(|p| p.is_multiple_of(4) && target.contains(&p))
        {
            return None;
        }
        self.add(addresses, evidence)
    }

    fn sectors(&mut self, start: u32) -> Option<()> {
        let addresses = start..start + 888 * 4;
        if !self
            .words(addresses.clone())?
            .is_sorted_by(|left, right| left < right)
        {
            return None;
        }
        self.add(addresses, DIRECTORY)
    }

    fn align_strings(&mut self, strings: &[Text], stop: u32) -> Option<()> {
        for row in strings.iter().filter(|row| row.address < stop) {
            let end = row.address.checked_add(u32::try_from(row.capacity).ok()?)?;
            if !end.is_multiple_of(4) {
                self.zero(end..end.checked_next_multiple_of(4)?, ALIGNMENT)?;
            }
        }
        Some(())
    }

    fn overlay_storage(&mut self) -> Option<()> {
        for (start, end, id) in [
            (0x8009_6800, 0x800c_1800, 9),
            (0x800c_1800, 0x800f_5000, 10),
            (0x800f_5000, 0x8011_7000, 13),
            (0x8011_7000, 0x8014_9800, 8),
            (0x8019_5800, 0x801c_e400, 6),
            (0x801c_e400, 0x801d_0c00, 7),
            (0x801d_0c00, 0x801e_ec00, 11),
            (0x801e_ec00, 0x801f_2c00, 12),
            (0x801f_2c00, 0x801f_6c00, 14),
            (0x801f_6c00, 0x801f_7000, 15),
        ] {
            if self.words(start..start + 4)?.next()? != id {
                return None;
            }
            self.add(start..start+4, "Initial resident slot word at a US EMI destination. SLUS 0x801625E4 dispatches the type-0 copy and 0x80162C14 writes its contents")?;
            self.zero(start+4..end, "Zero-initialized overlay and shared work memory in the stored image, ending at the next slot, resident data or end of file")?;
        }
        Some(())
    }
}

pub(super) fn slus(data: &[u8], strings: &[Text]) -> Option<Vec<NontextRange>> {
    let mut image = Image::open(data, 0x8009_6800, 0x8014_aa0c)?;
    image.overlay_storage()?;
    image.align_strings(strings, 0x8014_aa04)?;
    slus_constants(&mut image)?;
    slus_code(&mut image)?;
    game_tables(&mut image)?;
    slus_sdk(&mut image)?;
    image.zero(
        0x8018_b2b8..0x8019_0c60,
        "BSS cleared by the startup loop at 0x8014AA0C through 0x8014AA28",
    )?;
    image.zero(
        0x8019_0c60..0x8019_5800,
        "Zero-filled storage from the heap start at 0x8014AA98 up to the first GAME load slot",
    )?;
    Some(image.fields)
}

fn slus_constants(image: &mut Image<'_>) -> Option<()> {
    let game = 0x8014_aac8..0x8016_82e0;
    image.add(
        0x8014_9800..0x8014_9811,
        "Executable path passed to the BIOS loader at 0x8014AEE8 and 0x8014AEF0",
    )?;
    image.zero(0x8014_9811..0x8014_9814, ALIGNMENT)?;
    image.pointers(0x8014_9998..0x8014_9b0c, game.clone(), "Indexed control targets at 0x8014CEB8, 0x8014ED7C, 0x8015052C, 0x801507D0, 0x801510F0, 0x8015154C, 0x80151908 and 0x80152308")?;
    image.pointers(
        0x8014_9b0c..0x8014_9b30,
        0x8009_6800..0x8020_0000,
        "Resident and overlay task callbacks copied by 0x80158C80",
    )?;
    image.pointers(0x8014_9b30..0x8014_9bf0, game.clone(), "Task and effect dispatch at 0x80158F94, 0x80158FF4, 0x80159908, 0x80159A34, 0x8015A3A8 and 0x8015A578")?;
    image.zero(
        0x8014_9bf0..0x8014_9c00,
        "Zero vector template loaded at 0x8015AD34 and 0x8015B2D0",
    )?;
    image.pointers(
        0x8014_9c00..0x8014_9c78,
        game.clone(),
        "Handler vectors indexed at 0x8015B888, 0x80162D28 and 0x8016307C",
    )?;
    image.add(
        0x8014_9c78..0x8014_9c90,
        "Twenty-one byte selectors 8 or 9 at 0x80164514 and three zero alignment bytes",
    )?;
    let mut start = 0x8014_9c90;
    for end in [
        0x8014_9de4,
        0x8014_9ec4,
        0x8014_9f24,
        0x8014_9f3c,
        0x8014_9f54,
        0x8014_9f6c,
        0x8014_9f84,
        0x8014_9f9c,
    ] {
        image.pointers(start..end, game.clone(), "Opcode and job vectors indexed at 0x8016490C, 0x80164E08, 0x801657D4, 0x80165998, 0x80165BB8, 0x80165D64, 0x80165ED8, 0x80165F80, 0x801666E0 and 0x80166958")?;
        if end != 0x8014_9f9c {
            image.zero(end..end + 4, "Null word between indexed opcode tables")?;
        }
        start = end + 4;
    }
    image.pointers(
        0x8014_a008..0x8014_a048,
        0x8016_93d8..0x8016_94e4,
        "SPU dispatch at 0x801693C8 and 0x80169498",
    )?;
    image.pointers(
        0x8014_a084..0x8014_a0dc,
        0x8016_bd88..0x8016_dae8,
        "Indexed sound command dispatch at 0x8016BD78, 0x8016BE40 and 0x8016DA44",
    )?;
    image.add(0x8014_a0ec..0x8014_a120, SDK_ID)?;
    image.zero(
        0x8014_a350..0x8014_a354,
        "Alignment before the CD command dispatch at 0x80175EC4",
    )?;
    image.pointers(
        0x8014_a354..0x8014_a368,
        0x8017_5c60..0x8017_61e8,
        "CD command dispatch at 0x80175C60",
    )?;
    image.add(0x8014_a39c..0x8014_a3d0, SDK_ID)?;
    image.add(
        0x8014_a4ac..0x8014_a4b4,
        "ISO volume signature CD001 compared at 0x801776AC",
    )?;
    image.add(0x8014_a59c..0x8014_a5a4, "Current and parent directory names read as fixed constants at 0x80177B10, 0x80177B20 and 0x80177B28")?;
    image.add(0x8014_a6f4..0x8014_a728, SDK_ID)?;
    image.add(
        0x8014_a928..0x8014_a950,
        "Hexadecimal digit alphabets indexed by the formatter at 0x8017E970 and 0x8017E980",
    )?;
    image.pointers(
        0x8014_a950..0x8014_aa04,
        0x8017_e6bc..0x8017_eb50,
        "Forty-five conversion handler addresses dispatched by JR at 0x8017E6B4",
    )
}

fn slus_code(image: &mut Image<'_>) -> Option<()> {
    image.add(0x8014_aa04..0x8014_aab8, "Return stub and PS-X entry 0x8014AA0C. Clear BSS, initialize stack and heap, call the main loop")?;
    image.add(
        0x8014_aab8..0x8014_aac8,
        "Four RAM and stack constants used by startup at 0x8014AA44 through 0x8014AA58",
    )?;
    image.add(0x8014_aac8..0x8016_40c0, "US MIPS instructions from the main loop through the indexed copier. Direct calls include GAME, slot 610 at 0x8014EC94 and AREA189 at 0x80152804. Checked transfers and delay slots stop before the JR table")?;
    image.pointers(0x8016_40c0..0x8016_40d4, 0x8016_40d4..0x8016_41fc, "Five copy routine targets selected by JR at 0x801640B8. Entry 0x80164324 also computes a twelve-byte instruction stride")?;
    image.add(0x8016_40d4..0x8016_82e0, "MIPS copy, command dispatch and stream routines. Checked local branches, switch destinations and delay slots up to libspu")?;
    image.add(0x8016_82e0..0x8017_8658, "Psy-Q SPU, sequence, interrupt and CD routines. Original instructions and delay slots bounded by SDK functions and the next Ps marker")?;
    image.add(0x8017_8658..0x8017_8660, SDK_TAG)?;
    image.add(0x8017_8660..0x8017_e334, "Psy-Q math and graphics instruction bodies including the square root routines with shared branch destinations at 0x80178730 and 0x801787C8")?;
    image.add(0x8017_e334..0x8017_e33c, SDK_TAG)?;
    image.add(0x8017_e33c..0x8017_e34c, BIOS)?;
    image.zero(
        0x8017_e34c..0x8017_e354,
        "Zero fill following the BIOS veneer",
    )?;
    image.add(0x8017_e354..0x8017_ed0c, "Psy-Q library instructions, including the bounded conversion dispatch in sprintf at 0x8017E3F4")?;
    image.add(0x8017_ed0c..0x8017_ed14, SDK_TAG)?;
    image.add(0x8017_ed14..0x8017_ed24, BIOS)?;
    image.zero(
        0x8017_ed24..0x8017_ed2c,
        "Zero fill following the BIOS veneer",
    )?;
    image.add(0x8017_ed2c..0x8017_f44c, "Psy-Q BIOS and controller routines, checked through the last return before the build stamp")
}

fn game_tables(image: &mut Image<'_>) -> Option<()> {
    image.add(
        0x8017_f44c..0x8017_f470,
        "CAPCOM build stamp, date and time at the code to data boundary",
    )?;
    image.pointers(
        0x8017_f470..0x8017_f53c,
        0x8014_9814..0x8014_9990,
        "Diagnostic label pointers read at 0x8014B490. Only the pointed-to strings are editable",
    )?;
    image.add(
        0x8017_f55c..0x8017_f580,
        "State flags and timer values indexed at 0x8014D304 and 0x8014EB28",
    )?;
    image.add(0x8017_f580..0x8017_f5a0, "Byte pairs indexed at 0x8014F84C")?;
    image.add(0x8017_f5a0..0x8017_f620, "Paired glyph coordinates and widths indexed at 0x8014FCF8, 0x8014FD04, 0x80150C04 and 0x80150D40")?;
    image.add(0x8017_f620..0x8017_f668, "Work values and sixteen words referenced by dispatch arms at 0x8015207C and 0x80152388 through 0x801526E0")?;
    image.pointers(0x8017_f668..0x8017_f79c, 0x8015_6000..0x801f_077c, "Seventy-seven handlers dispatched at 0x80155C88. Four external destinations match the four MAGIC102 entry 3 cell renderers")?;
    image.add(
        0x8017_f79c..0x8017_f8e0,
        "Effect geometry tables at 0x801565E0, 0x8015673C, 0x80156754, 0x80156538 and 0x8015666C",
    )?;
    image.add(
        0x8017_f8e0..0x8017_f8f0,
        "Four packed effect words referenced at 0x80157F4C",
    )?;
    image.pointers(
        0x8017_f8f0..0x8017_f90c,
        0x8015_81b4..0x8015_8944,
        "Three setup and four control handlers selected at 0x80158008 and 0x80158510",
    )?;
    image.add(0x8017_f90c..0x8017_f974, "Indexed bytes, pairs and short vectors at 0x80159168, 0x80159668, 0x80159318 and 0x8015A0E8")?;
    image.pointers(0x8017_f974..0x8017_fc94, 0x801f_2c00..0x801f_6c00, "Two hundred AREA descriptor pointers indexed at 0x8015139C and GAME 0x8019FBE8. Descriptor +0x34 selects the handler table for 0x801513B8 and 0x8015175C")?;
    image.add(0x8017_fc94..0x8018_1164, "Six hundred sixty-six eight-byte AREA records grouped by the following directory at 0x80181164")?;
    image.pointers(
        0x8018_1164..0x8018_1484,
        0x8017_fc94..0x8018_1164,
        "Two hundred AREA list starts indexed by GAME at 0x801A04A0",
    )?;
    image.add(0x8018_1484..0x8018_1b10, "Even and odd work bytes at 0x8014DE30 and 0x8014DE44, with the tail used by AREA030 and AREA040")?;
    image.add(0x8018_1b10..0x8018_1bd4, "Action selectors, three-byte combinations and signed vector limits read by AREA042, GAME, AREA044 and PLP012")?;
    image.add(
        0x8018_1bd4..0x8018_1c7c,
        "Action bit masks and records used by GAME 0x801A0B5C and SLUS 0x8015BEC8",
    )?;
    image.pointers(
        0x8018_1c7c..0x8018_1ca8,
        0x8018_1bdc..0x8018_1c7c,
        "Eleven record starts indexed at 0x8014D788",
    )?;
    image.add(
        0x8018_1ca8..0x8018_1eb8,
        "Action records indexed by GAME 0x801BF658 and the battle menu",
    )?;
    image.add(0x8018_1eb8..0x8018_217c, "Music and sample selectors used by BATTLE, AREA075 and GAME. Initial mixer bytes at 0x8015AB98 through 0x8015ABF8")?;
    image.pointers(
        0x8018_217c..0x8018_21a4,
        0x8015_b000..0x8015_c000,
        "Audio callback vectors selected by GAME at 0x801A3FF4",
    )?;
    image.zero(0x8018_21a4..0x8018_21a8, "Null audio callback at index ten")?;
    image.pointers(
        0x8018_21a8..0x8018_21e0,
        0x8015_b000..0x8015_d000,
        "Audio callback vectors selected by GAME and the sound dispatcher at 0x8015C2B0",
    )?;
    image.add(0x8018_21e0..0x8018_232c, "Audio parameters and volume curves indexed at 0x8015EA40, 0x8015D7E8 and 0x8015D8BC through 0x8015DBD4")?;
    image.pointers(
        0x8018_232c..0x8018_2348,
        0x8015_e994..0x8016_0e3c,
        "Seven cue handlers selected at 0x8015DF44",
    )?;
    image.add(0x8018_2348..0x8018_2444, "Three sets of numeric cue parameters indexed by the seven handlers at 0x8016182C through 0x80161AA0")?;
    image.sectors(0x8018_2444)?;
    image.add(
        0x8018_3224..0x8018_3230,
        "MATH_TBL loader signature checked at 0x80162540",
    )?;
    image.add(
        0x8018_3230..0x8018_3248,
        "Three lengths and three source pointers read at 0x80163770 and 0x801637D8",
    )?;
    image.pointers(
        0x8018_3248..0x8018_3298,
        0x8016_2500..0x8016_3e40,
        "Eleven transfer and nine loader callbacks at 0x801622EC and 0x801638D8",
    )?;
    image.add(0x8018_3298..0x8018_39ec, "High-bit tagged halfword streams read at 0x80163784 through the three length and pointer pairs")?;
    image.add(0x8018_39ec..0x8018_3a60, "Stat adjustment programs ending in opcode 14 and their pointer vector. Signed operands at 0x801648D0 through 0x80164A28")?;
    image.pointers(
        0x8018_3a60..0x8018_3a70,
        0x8016_73ac..0x8016_784c,
        "Four handlers selected at 0x80167378 and called at 0x80167394",
    )?;
    image.add(
        0x8018_3a70..0x8018_3ab0,
        "Halfword IDs read at 0x80167E1C with 0xFFFF terminator and alignment",
    )
}

fn slus_sdk(image: &mut Image<'_>) -> Option<()> {
    image.add(0x8018_3ab0..0x8018_3b78, "SPU register, DMA and voice state indexed from 0x8016832C, 0x80168460, 0x801687D8 and 0x80168F4C")?;
    image.zero(
        0x8018_3b78..0x8018_3f8c,
        "SPU work area and initial state at 0x8016F494 and 0x80169000",
    )?;
    image.add(0x8018_3f8c..0x8018_445c, "SPU reverb, sequencing and bank data at 0x80168F70, 0x8016E990, 0x80169920, 0x80178438 and 0x8016B1DC")?;
    image.add(0x8018_445c..0x8018_45dc, "Halfword lookup at 0x80171B20")?;
    image.add(
        0x8018_45dc..0x8018_45f0,
        "Sound bank and heap initialization constants used by SPU setup and 0x8014AA70",
    )?;
    image.add(0x8018_45f0..0x8018_45f8, SDK_TAG)?;
    image.add(0x8018_45f8..0x8018_57a4, INTERRUPTS)?;
    image.add(0x8018_57a4..0x8018_5ac4, CD)?;
    image.add(
        0x8018_5ac4..0x8018_6458,
        "Psy-Q math tables indexed at 0x80178354, 0x80178664 and 0x8017874C",
    )?;
    image.zero(
        0x8018_6458..0x8018_646c,
        "Zero words between the Psy-Q math tables",
    )?;
    image.add(
        0x8018_646c..0x8018_65ec,
        "GTE halfword lookup at 0x80178874",
    )?;
    image.add(
        0x8018_65ec..0x8018_65f8,
        "Psy-Q msc02 object data following the normalized halfword lookup",
    )?;
    image.add(
        0x8018_65f8..0x8018_6888,
        "Psy-Q mtx_006 matrix stack, before the two referenced diagnostics",
    )?;
    image.add(0x8018_68e2..0x8018_6908, "Unreferenced Psy-Q mtx_006 object residue at .data+0x2EA and alignment. The only diagnostic relocations address +0x290 and +0x2C1")?;
    image.add(
        0x8018_6908..0x8018_a908,
        "GTE table of 4096 signed halfword pairs",
    )?;
    image.add(
        0x8018_a908..0x8018_b114,
        "Psy-Q ratan2 lookup indexed at 0x8017A1FC",
    )?;
    image.add(0x8018_b114..0x8018_b284, GRAPHICS)?;
    image.add(0x8018_b284..0x8018_b2b8, "Formatter state, controller and interrupt register addresses and global pointer before BSS")
}

pub(super) fn logo(data: &[u8], strings: &[Text]) -> Option<Vec<NontextRange>> {
    let mut image = Image::open(data, 0x801c_e000, 0x801c_e724)?;
    image.align_strings(strings, 0x801c_e724)?;
    image.add(0x801c_e010..0x801c_e044, SDK_ID)?;
    image.zero(
        0x801c_e274..0x801c_e278,
        "Alignment before the CD command dispatch",
    )?;
    image.pointers(
        0x801c_e278..0x801c_e28c,
        0x801d_0710..0x801d_0968,
        "Five CD interrupt targets dispatched at 0x801D0708",
    )?;
    image.add(0x801c_e2c0..0x801c_e2f4, SDK_ID)?;
    image.add(0x801c_e444..0x801c_e478, SDK_ID)?;
    image.add(0x801c_e724..0x801c_ee7c, "PS-X entry, BSS loop and twelve original boot routines through the sector reader at 0x801CEE1C")?;
    image.add(0x801c_ee7c..0x801d_7544, "Psy-Q interrupt, CD, graphics and MDEC routines. Original branch targets and delay slots end before the writable VLC word")?;
    image.add(
        0x801d_7544..0x801d_7548,
        "VLC state word addressed by the decoder routines at 0x801D7548 and 0x801D7578",
    )?;
    image.add(0x801d_7548..0x801d_78b8, "MIPS VLC state and decoding routines including the two lookup paths at 0x801D7788 and 0x801D77A4")?;
    image.zero(
        0x801d_78b8..0x801d_78dc,
        "Zero tail between the last VLC return and the next object",
    )?;
    image.add(0x801d_78dc..0x801d_78e4, SDK_TAG)?;
    image.add(0x801d_78e4..0x801d_78f4, BIOS)?;
    image.zero(
        0x801d_78f4..0x801d_78fc,
        "Zero fill following the BIOS veneer",
    )?;
    image.add(0x801d_78fc..0x801d_793c, BIOS)?;
    image.add(0x801d_793c..0x801d_7944, SDK_TAG)?;
    image.add(0x801d_7944..0x801d_7954, BIOS)?;
    image.zero(
        0x801d_7954..0x801d_795c,
        "Zero fill following the BIOS veneer",
    )?;
    image.add(
        0x801d_795c..0x801d_7de4,
        "Psy-Q BIOS and controller code through the last return before the sector directory",
    )?;
    image.sectors(0x801d_7de4)?;
    image.add(0x801d_8bc4..0x801d_8bcc, SDK_TAG)?;
    image.add(0x801d_8bcc..0x801d_9d88, INTERRUPTS)?;
    image.add(0x801d_9d88..0x801d_a170, CD)?;
    image.add(0x801d_a170..0x801d_a178, SDK_TAG)?;
    image.add(0x801d_a178..0x801d_a2e0, GRAPHICS)?;
    image.add(
        0x801d_a2e0..0x801d_a424,
        "MDEC transform matrices, quantizers and register addresses preceding the VLC tables",
    )?;
    image.add(
        0x801d_a424..0x801d_ac24,
        "DC coefficient lookup at 0x801D7650",
    )?;
    image.zero(0x801d_ac24..0x801d_ad24, "First 32 eight-byte VLC records. A zero first word selects the secondary table at 0x801D7788, leaving the second word unused")?;
    image.add(
        0x801d_ad24..0x801e_ac24,
        "Primary VLC records at 0x801D7748",
    )?;
    image.add(
        0x801e_ac24..0x801e_b424,
        "Secondary VLC records at 0x801D7788",
    )?;
    image.add(
        0x801e_b424..0x801e_b430,
        "Controller flags and register addresses used at 0x801D79EC, 0x801D7C40 and 0x801D7CA8",
    )?;
    image.zero(0x801e_b430..0x801e_b800, "File-backed portion of the BSS cleared at 0x801CE724 through 0x801CE740. The runtime zero fill continues to 0x801ECEC0")?;
    Some(image.fields)
}
