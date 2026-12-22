use bof3_textures::ranges::NontextRange;

use super::overlay::{HEADER, accepts, callbacks, stored};
use crate::{digest::sha256_hex, models::Entry};

const EFFECT_CODE: &str = "US SCE10EFF or SCE15EF MIPS instructions. SCENA10 0x801F8C40 and SCENA15 0x801FAFE0, 0x801FB7C0, 0x801FCC28 and 0x801FD090 select slots 656 through 660 respectively. Per-image branch and call walks from the original bodies and local handler targets include the delay words. Ordinary returns assumed. No selector bound or execution claim.";
const ALIGNMENT: &str = "US fishing label or format tail before the next word-aligned object. Preserve every byte, including the nonzero bytes following the NUL at 0x801D0C18.";

pub(super) fn nontext(entry: Entry, data: &[u8]) -> Vec<NontextRange> {
    if !accepts(entry, data) {
        return Vec::new();
    }
    match (entry.index, entry.offset, entry.check_word, data.len()) {
        (0, 0x800, 0x119..=0x11d, _) => effects(entry.check_word, data),
        (4, 0x2c000, 0x16, 0x12615)
            if sha256_hex(data)
                == "d869b1540648c3fb98fe64cb9ec62a95b4f8082a111cfd15331a102b0d7a7dd2" =>
        {
            fishing(data)
        }
        _ => None,
    }
    .unwrap_or_default()
}

fn effects(identifier: u32, data: &[u8]) -> Option<Vec<NontextRange>> {
    let (code, digest) = match (identifier, data.len()) {
        (0x119, 0x1b48) => (
            0x10..0x1b08,
            "a40c9c496614c26fb8696627451d0d91773b7ada6168a01b569315ebdf745ba4",
        ),
        (0x11a, 0x13b8) => (
            4..0x1388,
            "f04b7de19b4be5235e5c789548eb3ef59d6fcb3afdfbf017f8108c614aff4277",
        ),
        (0x11b, 0x34b8) => (
            4..0x2d18,
            "0af89b01778db26d220b3fe5975f766edf0b798c96dc6df1c82031fb9cbea361",
        ),
        (0x11c, 0xf54) => (
            4..0xf1c,
            "6dd876c298aca9421c2986458a6832edf9db679e6ba04c8d179a608e3ec7b7e8",
        ),
        (0x11d, 0x1c18) => (
            4..0x1bb0,
            "110ab6719b115fca56f0a273e6c344c196da317798e448cddf072429a74ab426",
        ),
        _ => return None,
    };
    if sha256_hex(data) != digest {
        return None;
    }
    let table = |bytes, evidence| callbacks(data, &code, bytes, evidence);
    let mut ranges = vec![stored(0..4, HEADER)];
    if identifier == 0x119 {
        ranges.push(table(4..0x10, "US SCE10EFF stage handlers. 0x801D0C24..0x801D0C3C copies all three words to the stack for the indexed call at 0x801D0C58.")?);
    }
    ranges.push(stored(code.clone(), EFFECT_CODE));
    match identifier {
        0x119 => ranges.extend([
            table(0x1b08..0x1b44, "US SCE10EFF callback tables read at 0x801D0EC0, 0x801D0FD0, 0x801D123C and 0x801D1D7C.")?,
            stored(0x1b44..0x1b48, "US SCE10EFF cached object pointer at 0x801D2744. Set at 0x801D0CA0 and read at 0x801D1078."),
        ]),
        0x11a => ranges.extend([
            table(0x1388..0x13a8, "US SCE15EF0 work step table. 0x801D0C28 indexes eight local handlers at 0x801D1F88.")?,
            stored(0x13a8..0x13b8, "US SCE15EF0 four reserved zero words after the eight handlers. The 0x801D0C28 load would read these null words for indices 8 through 11. The original indirect call has no bounds check."),
        ]),
        0x11b => ranges.extend([
            table(0x2d18..0x2d3c, "US SCE15EF1 first nine work step pointers read at 0x801D0C28.")?,
            stored(0x2d3c..0x2d54, "US SCE15EF1 halfword pattern grid accessed at 0x801D2298, 0x801D22AC, 0x801D23F0 and 0x801D2404."),
            table(0x2d54..0x2da8, "US SCE15EF1 local handler rows indexed at 0x801D2194, 0x801D2B88 and 0x801D2E10.")?,
            stored(0x2da8..0x2f28, "US SCE15EF1 effect work. 0x801D199C..0x801D19BC clears the first byte in each of sixteen 24-byte records."),
            stored(0x2f28..0x34a8, "US SCE15EF1 effect work. 0x801D0E94..0x801D0EF4 walks 32 records at stride 44. 0x801D11D0..0x801D1210 initializes the second group of sixteen."),
            stored(0x34a8..0x34b8, "US SCE15EF1 aligned counters and state words. Stores at 0x801D2440, 0x801D21EC, 0x801D2430 and 0x801D2438."),
        ]),
        0x11c => ranges.push(table(0xf1c..0xf54, "US SCE15EF2 step pointers read at 0x801D0C28, 0x801D0DC8, 0x801D0F1C and 0x801D10C8.")?),
        0x11d => ranges.extend([
            stored(0x1bb0..0x1bc0, "US SCE15EF3 eight signed position pairs read at 0x801D1A00 and 0x801D1A18."),
            table(0x1bc0..0x1c18, "US SCE15EF3 step tables read at 0x801D0C28, 0x801D0D5C, 0x801D0ED0, 0x801D108C, 0x801D1400 and 0x801D15AC.")?,
        ]),
        _ => return None,
    }
    Some(ranges)
}

fn fishing(data: &[u8]) -> Option<Vec<NontextRange>> {
    let code = 0x90..0x110d4;
    let table = |bytes, evidence| callbacks(data, &code, bytes, evidence);
    let mut ranges = vec![
        stored(0..4, HEADER),
        stored(0xd..0x10, ALIGNMENT),
        stored(0x13..0x14, ALIGNMENT),
        stored(0x19..0x1c, ALIGNMENT),
        table(
            0x1c..0x30,
            "US fishing five local switch targets at 0x801D0C1C, selected at 0x801DEED4.",
        )?,
        stored(
            0x30..0x38,
            "US fishing decoration coordinates. 0x801E1034..0x801E1044 copies six bytes, followed by word alignment.",
        ),
        stored(
            0x3c..0x8c,
            "US fishing summary icons and thresholds. 0x801E133C and 0x801E13FC copy thirteen four-byte icon records and the aligned halfword thresholds. The comparison uses the low halfword of the slot total.",
        ),
        stored(
            code.clone(),
            "US fishing MIPS instructions. 0x801D0C90 returns in two words. The dispatcher at 0x801D0C98 indexes 0x801E1CD4, including 0x801D0CDC and 0x801D0C90. A walk from function starts, branches, calls and table targets covers all instructions and delay words. Ordinary returns assumed. Storage only.",
        ),
        table(
            0x110d4..0x1110c,
            "US fishing work dispatchers at 0x801D0CBC, 0x801D0E64, 0x801D0F3C and 0x801D12EC.",
        )?,
        stored(
            0x1110c..0x11110,
            "US fishing cursor bytes accessed at 0x801D1898.",
        ),
        table(
            0x11110..0x11138,
            "US fishing callbacks indexed at 0x801D1B34 and 0x801D20EC.",
        )?,
        stored(
            0x11138..0x11178,
            "US fishing movement word pairs accessed at 0x801D2274, 0x801D2290, 0x801D2500 and 0x801D251C.",
        ),
        table(
            0x11178..0x111a0,
            "US fishing panel and transition handlers indexed at 0x801D299C, 0x801D2C14 and 0x801D337C.",
        )?,
        stored(
            0x111a0..0x111ac,
            "US fishing panel cue halfwords referenced at 0x801D3460, including final alignment.",
        ),
    ];
    ranges.extend(panel());
    ranges.extend([
        stored(0x11320..0x11344, "US fishing message indices and flags. 0x801D371C and 0x801D37D4 index four-byte rows."),
        table(0x11344..0x113e8, "US fishing panel handlers indexed at 0x801D3630, 0x801D42C4, 0x801D574C and 0x801D5790.")?,
        stored(0x113e8..0x11400, "US fishing panel resource and step bytes read at 0x801D598C and 0x801D59A4."),
        table(0x11400..0x11408, "US fishing gradient handlers indexed at 0x801D5C6C.")?,
        stored(0x11408..0x11414, "US fishing bounce steps read at 0x801D5DC4, 0x801D5DDC and 0x801D5F00."),
        table(0x11414..0x11424, "US fishing scroll handlers indexed at 0x801D6024.")?,
        stored(0x11424..0x11448, "US fishing panel mode records read at 0x801D6160, 0x801D6178 and 0x801D6218."),
        table(0x11448..0x11450, "US fishing grid handlers indexed at 0x801D6578.")?,
        stored(0x11450..0x11474, "US fishing grid selectors and marker bytes at 0x801E2050 and 0x801E2070. Reads at 0x801D673C and 0x801D67F8."),
        table(0x11474..0x1147c, "US fishing marker handlers indexed at 0x801D6A0C.")?,
        stored(0x1147c..0x114c4, "US fishing four-byte motion steps with FF end marker. Fields read at 0x801D6CE4, 0x801D6CFC, 0x801D6DEC and 0x801D6E08."),
        table(0x114c4..0x114cc, "US fishing count handlers indexed at 0x801D6EE8.")?,
        stored(0x114cc..0x11514, "US fishing four-byte panel steps with FF end marker. Fields read at 0x801D6F6C, 0x801D6F84, 0x801D7160 and 0x801D717C."),
        stored(0x11514..0x1158c, "US fishing six heading and 54 strip message IDs. 0x801D76C8 and 0x801D75C0..0x801D762C resolve text in the bank at 0x80010000. FFFF skips a strip cell."),
        stored(0x1158c..0x115c0, "US fishing textured quad edge rows and word alignment. 0x801D7A14..0x801D7B18 reads page, UV, width and height."),
        stored(0x115cf..0x115d0, ALIGNMENT),
        stored(0x115de..0x115e0, ALIGNMENT),
        table(0x115e0..0x11730, "US fishing selection, pad and view handler tables. Indexed calls include 0x801D9B38, 0x801D9D18, 0x801DA90C, 0x801DAEF8, 0x801DC498, 0x801DC868, 0x801DCCD4, 0x801DDBEC and 0x801DE4C0.")?,
        stored(0x11730..0x11740, "US fishing animation and flip pairs. 0x801DEA0C writes work +0x2A and 0x801DEA38 passes the request to 0x8014D8D4."),
        table(0x11740..0x11754, "US fishing phase handlers indexed at 0x801DFFCC and 0x801E0104.")?,
        stored(0x11754..0x11784, "US fishing sequence limits. 0x801E0200 indexes halfwords using work byte +6 and compares work +0x58. Includes word alignment."),
        stored(0x11784..0x11cc4, "US fishing ten 16-byte texture page rows and 74 sprite geometry rows. 0x801E0C80 and 0x801E0DCC derive the page and sprite fields."),
        stored(0x11cdc..0x11d14, "US fishing timed input patterns, alignment and four pointer/index pairs. 0x801DE018 compares low bits with 0 or 1, uses bit 7 to finish and applies a 12-frame timer. 0x801DE130 selects a numeric limit increment."),
        stored(0x11d14..0x11eb8, "US fishing equipment parameters. 0x801DDE7C forms 0x801E2748 + 10 times upper index (46..51). 0x801DDE4C forms 0x801E2720 + 20 times lower index (28..45). These describe stored rows, not selector bounds."),
        stored(0x11eb8..0x121f4, "US fishing 23 scale records. 0x801DE1C0 multiplies the column by 36 and reads amount and limit fields. 0x801DF390 consumes the leading bytes."),
        stored(0x121f4..0x1237c, "US fishing count rows and word alignment. 0x801DE1F4 uses 23 times the area selector and walks 23 columns."),
        stored(0x1237c..0x12534, "US fishing 55 eight-byte item descriptors. Companion entry 5 indexes 0x801E2F7C at 0x800F52F0 and 0x800F52FC and uses the remaining fields at 0x800F682C and 0x800F688C."),
        stored(0x12534..0x125e0, "US fishing seventeen ten-byte lists of item indices plus final word alignment. Companion entry 5 at 0x800F66D4 scans up to ten indices for FF at 0x801E3134 + 10 times the area selector."),
        stored(0x125e0..0x12615, "US fishing counters, timers, selector bytes and pointers with word alignment. Readers and stores include 0x801DE038, 0x801DE040, 0x801DDFE0, 0x801DA678, 0x801D9BB4, 0x801D2904, 0x801DDE58 and 0x801DDE88. 0x801D9BC4 accesses the final byte."),
    ]);
    Some(ranges)
}

fn panel() -> Vec<NontextRange> {
    let mut ranges = [
        0x111b6..0x111b8,
        0x111c9..0x111cc,
        0x111db..0x111dc,
        0x11205..0x11208,
        0x11215..0x11218,
        0x1121a..0x1121c,
        0x1121e..0x11220,
        0x11239..0x1123c,
        0x11252..0x11254,
        0x11272..0x11274,
        0x11275..0x11278,
    ]
    .into_iter()
    .map(|bytes| stored(bytes, ALIGNMENT))
    .collect::<Vec<_>>();
    for start in (0x11278..0x11314).step_by(12) {
        ranges.push(stored(start..start + 4, "US fishing help length and alignment. 0x801D386C reads the byte count and 0x801D3878 reads the separate literal pointer at +4."));
        ranges.push(stored(start + 8..start + 12, "US fishing help token selector, cell position and alignment. 0x801D3B60 and 0x801D3BA4 read the last word of each 12-byte row."));
    }
    for start in (0x11314..0x1131d).step_by(3) {
        ranges.push(stored(start + 1..start + 3, "US fishing token NUL and color. 0x801D3CF8 and 0x801D3D04 select one glyph and its separate color with a three-byte stride. 0x801D3D08 calls 0x801D9740."));
    }
    ranges.push(stored(0x1131d..0x11320, ALIGNMENT));
    ranges
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn panel_protects_widths_and_colors_around_literal_pointers_and_tokens() {
        let mut covered = [false; 0x11320 - 0x111ac];
        for range in panel() {
            let offset = range.offset - 0x111ac;
            let span = &mut covered[offset..offset + range.length];
            assert!(!span.is_empty() && !span.iter().any(|&b| b));
            span.fill(true);
        }
        assert_eq!(&covered[..10], &[false; 10]);
        assert_eq!(&covered[10..12], &[true; 2]);
        for row in covered[0xcc..0x168].as_chunks::<12>().0 {
            assert_eq!(&row[..4], &[true; 4]);
            assert_eq!(&row[4..8], &[false; 4]);
            assert_eq!(&row[8..], &[true; 4]);
        }
        for token in covered[0x168..0x171].as_chunks::<3>().0 {
            assert_eq!(token, &[false, true, true]);
        }
        assert_eq!(&covered[0x171..], &[true; 3]);
    }
}
