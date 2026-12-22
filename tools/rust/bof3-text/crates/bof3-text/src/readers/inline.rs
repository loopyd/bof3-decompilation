//! Source-bound text allocations inside pinned US overlay code payloads.

use std::collections::BTreeSet;
use std::path::Path;

use serde::{Deserialize, Serialize};

use crate::digest::sha256_hex;
use crate::models::{Entry, Error, Result, invalid, literal_byte, literal_char};
use crate::records::{decode_name, encode_name};

mod layouts;
use layouts::LAYOUTS;

pub const SCHEMA: &str = "bof3.inline-text/v59";

const UPPERCASE_GLYPH_LIMIT: usize = 10;

#[derive(Clone, Copy, PartialEq, Eq, Serialize, Deserialize)]
#[serde(rename_all = "kebab-case")]
pub(crate) enum Codec {
    GameLiteral,
    GameFixedLiteral,
    GameExactLiteral,
    GameKeyboardCharacter,
    GameCountedLiteral,
    GamePrefixedLiteral,
    GameGlyphs,
    GameRawGlyphs,
    GameFixedGlyphs,
    UppercaseGlyphs,
    ShiftJisDigit,
    ShiftJisTitleFormat,
    AsciiLiteral,
    AsciiUppercaseLiteral,
    AsciiCreditsLiteral,
    AsciiFormatLiteral,
    AsciiDigitGlyphLiteral,
    AsciiDashGlyphLiteral,
    AsciiDecimalFormat,
    AsciiI32DecimalFormat,
    AsciiI32WideDecimalFormat,
    AsciiI16PlusOneDecimalFormat,
    AsciiI8DecimalFormat,
    AsciiSignedDecimalPairFormat,
    AsciiI8PlusOneU8DecimalPairFormat,
    AsciiU8DecimalFormat,
    AsciiU8PlusOneDecimalFormat,
    AsciiU8DecimalFieldFormat,
    AsciiU8LabeledDecimalFormat,
    AsciiU8DecimalPairFormat,
    AsciiU8DecimalTripleFormat,
    AsciiU7DecimalFormat,
    AsciiU16DecimalFormat,
    AsciiU16DecimalFieldFormat,
    AsciiTrainingScoreFormat,
    AsciiPriceDecimalFormat,
    AsciiTotalDecimalFormat,
    AsciiFieldCountFormat,
    AsciiFieldScoreFormat,
    AsciiFieldTimeFormat,
    AsciiFieldDistanceFormat,
    AsciiFieldDigitsFormat,
    AsciiFieldByteFormat,
    AsciiPartsFormat,
    AsciiShopPriceFormat,
}

impl Codec {
    pub(crate) const GLYPHS: [Self; 4] = [
        Self::GameGlyphs,
        Self::GameRawGlyphs,
        Self::GameFixedGlyphs,
        Self::UppercaseGlyphs,
    ];

    pub(crate) fn encode(self, text: &str, capacity: usize) -> Result<Vec<u8>> {
        if self == Self::ShiftJisTitleFormat {
            return encode_title(text, capacity);
        }
        if self == Self::ShiftJisDigit {
            let mut characters = text.chars();
            let digit = match (characters.next(), characters.next()) {
                (Some(digit @ '０'..='９'), None) if capacity == 2 => {
                    (digit as u32 - '０' as u32) as u8
                }
                _ => {
                    return invalid("Shift-JIS digit requires exactly one full-width digit ０..９");
                }
            };
            return Ok(vec![0x82, 0x4f + digit]);
        }
        if text.is_ascii() && !Self::GLYPHS.contains(&self) && text.len() > capacity {
            return Err(Error::capacity(
                text.len(),
                capacity,
                format!("inline text exceeds its {capacity}-byte field"),
            ));
        }
        if self == Self::AsciiCreditsLiteral {
            if text.len() != capacity
                || !text
                    .bytes()
                    .all(|byte| byte.is_ascii_alphabetic() || byte == b' ')
            {
                return invalid(format!(
                    "credits text requires exactly {capacity} ASCII letters or spaces; pad shorter wording with spaces"
                ));
            }
            return Ok(text.as_bytes().to_vec());
        }
        if self == Self::GameExactLiteral {
            let bytes = encode_name(text, capacity)?;
            if bytes.len() != capacity {
                return invalid(format!(
                    "counted text requires exactly {capacity} literal bytes; pad shorter wording with spaces"
                ));
            }
            return Ok(bytes);
        }
        if self == Self::GameKeyboardCharacter {
            let bytes = encode_name(text, capacity)?;
            if capacity != 1 || bytes.len() != 1 || !keyboard_character(bytes[0]) {
                return invalid("keyboard cell requires exactly one active US keyboard character");
            }
            return Ok(bytes);
        }
        if matches!(
            self,
            Self::GameLiteral
                | Self::GameFixedLiteral
                | Self::GameCountedLiteral
                | Self::GamePrefixedLiteral
        ) {
            return encode_name(text, capacity);
        }
        if matches!(
            self,
            Self::GameGlyphs | Self::GameRawGlyphs | Self::GameFixedGlyphs
        ) {
            return encode_glyphs(self, text, capacity);
        }
        if self == Self::UppercaseGlyphs {
            return encode_uppercase_glyphs(text, capacity);
        }
        if self == Self::AsciiUppercaseLiteral {
            if text.len() > capacity || !text.bytes().all(|byte| byte.is_ascii_uppercase()) {
                return invalid(
                    "uppercase literal must fit its allocation and contain only ASCII A-Z",
                );
            }
            return Ok(text.as_bytes().to_vec());
        }
        if self == Self::AsciiLiteral {
            if text.len() > capacity || !text.bytes().all(|byte| (0x20..=0x7e).contains(&byte)) {
                return invalid(
                    "ASCII literal must fit its allocation and contain only printable ASCII",
                );
            }
            return Ok(text.as_bytes().to_vec());
        }
        if self != Self::AsciiDecimalFormat {
            self.max_formatted_size(text)?;
            if text.len() > capacity {
                return invalid("ASCII decimal format exceeds its allocation");
            }
            return Ok(text.as_bytes().to_vec());
        }
        if text.len() > capacity
            || !text.bytes().all(|byte| (0x20..=0x7e).contains(&byte))
            || text.matches("%3d").count() != 1
            || text.bytes().filter(|byte| *byte == b'%').count() != 1
        {
            return invalid(
                "ASCII decimal format must fit its allocation and retain exactly one %3d with no other percent sequences",
            );
        }
        Ok(text.as_bytes().to_vec())
    }

    pub(crate) fn max_formatted_size(self, text: &str) -> Result<Option<usize>> {
        if self == Self::ShiftJisTitleFormat {
            return Ok(Some(encode_title(text, 64)?.len()));
        }
        if self == Self::AsciiDashGlyphLiteral {
            if text.is_empty() || !text.bytes().all(|byte| byte == b' ' || byte == b'-') {
                return invalid("dash glyph literal requires one or more spaces or '-' glyphs");
            }
            return Ok(Some(text.len()));
        }
        if self == Self::AsciiDigitGlyphLiteral {
            if text.is_empty()
                || !text
                    .bytes()
                    .all(|byte| byte == b' ' || (b'0'..=b':').contains(&byte))
            {
                return invalid(
                    "digit glyph literal requires spaces, digits or the original ':' glyph index",
                );
            }
            return Ok(Some(text.len()));
        }
        if self == Self::AsciiFormatLiteral && (text.is_empty() || text.contains('%')) {
            return invalid(
                "ASCII format literal must be nonempty and contain no percent sequences",
            );
        }
        if self == Self::AsciiShopPriceFormat {
            if !matches!(text, "%3dZ" | "%3iZ") {
                return invalid("shop price must preserve width three and the currency slot");
            }
            return Ok(Some(5));
        }
        if self == Self::AsciiPartsFormat {
            if text != "%s" {
                return invalid("parts prompt requires a single unchanged %s");
            }
            return Ok(Some(28));
        }
        if matches!(
            self,
            Self::AsciiFieldCountFormat | Self::AsciiFieldByteFormat
        ) {
            if !matches!(text, "%d" | "%i") {
                return invalid("field counter requires one signed decimal conversion");
            }
            return Ok(Some(if self == Self::AsciiFieldCountFormat {
                4
            } else {
                3
            }));
        }
        if matches!(
            self,
            Self::AsciiFieldTimeFormat
                | Self::AsciiFieldDistanceFormat
                | Self::AsciiFieldDigitsFormat
        ) {
            return field_display_size(self, text).map(Some);
        }
        let (arguments, limit, max_width): (&[usize], usize, usize) = match self {
            Self::AsciiFormatLiteral => (&[], 7, 4),
            Self::AsciiFieldScoreFormat => (&[6], 7, 4),
            Self::AsciiI32DecimalFormat => (&[11], 11, 7),
            Self::AsciiI32WideDecimalFormat => (&[11], 11, 8),
            Self::AsciiI16PlusOneDecimalFormat => (&[6], 6, 4),
            Self::AsciiI8DecimalFormat => (&[4], 4, 4),
            Self::AsciiSignedDecimalPairFormat => (&[4, 4], 9, 4),
            Self::AsciiI8PlusOneU8DecimalPairFormat => (&[4, 3], 8, 4),
            Self::AsciiU8DecimalPairFormat => (&[3, 3], 7, 4),
            Self::AsciiU8DecimalTripleFormat => (&[3, 3, 3], 16, 4),
            Self::AsciiU8DecimalFormat
            | Self::AsciiU8PlusOneDecimalFormat
            | Self::AsciiU7DecimalFormat => (&[3], 3, 4),
            Self::AsciiU8DecimalFieldFormat => (&[3], 4, 4),
            Self::AsciiU8LabeledDecimalFormat => (&[3], 5, 4),
            Self::AsciiU16DecimalFormat => (&[5], 5, 4),
            Self::AsciiU16DecimalFieldFormat => (&[5], 9, 4),
            Self::AsciiTrainingScoreFormat => (&[5], 7, 3),
            Self::AsciiPriceDecimalFormat => (&[7], 8, 7),
            Self::AsciiTotalDecimalFormat => (&[9], 10, 9),
            _ => return Ok(None),
        };
        let size = decimal_format_size(text, arguments, max_width)?;
        if size > limit {
            return invalid(format!(
                "ASCII decimal format exceeds its {limit}-byte output bound"
            ));
        }
        Ok(Some(size))
    }

    fn decode(self, bytes: &[u8], file_offset: usize) -> Result<String> {
        if self == Self::ShiftJisTitleFormat {
            return decode_title(bytes, file_offset);
        }
        if self == Self::ShiftJisDigit {
            if bytes.len() != 3
                || bytes[0] != 0x82
                || !(0x4f..=0x58).contains(&bytes[1])
                || bytes[2] != 0
            {
                return invalid(format!("invalid Shift-JIS digit at {file_offset:#x}"));
            }
            return char::from_u32(u32::from('０') + u32::from(bytes[1] - 0x4f))
                .map(|digit| digit.to_string())
                .ok_or_else(|| {
                    Error::invalid(format!("invalid Shift-JIS digit at {file_offset:#x}"))
                });
        }
        if self == Self::AsciiCreditsLiteral {
            let text =
                std::str::from_utf8(bytes).map_err(|error| Error::invalid(error.to_string()))?;
            self.encode(text, bytes.len())?;
            return Ok(text.into());
        }
        if matches!(self, Self::GameKeyboardCharacter | Self::GameExactLiteral) {
            let text = decode_name(bytes, file_offset)?;
            self.encode(&text, bytes.len())?;
            return Ok(text);
        }
        if self.length_bytes() != 0 {
            let (&length, field) = if self == Self::GamePrefixedLiteral {
                bytes.split_first()
            } else {
                bytes.split_last()
            }
            .ok_or_else(|| Error::invalid("counted literal has no length byte".into()))?;
            let length = usize::from(length);
            if length > field.len()
                || field[..length].contains(&0)
                || field[length..].iter().any(|byte| *byte != 0)
            {
                return invalid("counted literal length or padding does not match its field");
            }
            return decode_name(&field[..length], file_offset + self.prefix_bytes());
        }
        if matches!(self, Self::GameLiteral | Self::GameFixedLiteral) {
            return decode_name(bytes, file_offset);
        }
        if matches!(
            self,
            Self::GameGlyphs | Self::GameRawGlyphs | Self::GameFixedGlyphs
        ) {
            return decode_glyphs(self, bytes, file_offset);
        }
        if self == Self::UppercaseGlyphs {
            return decode_uppercase_glyphs(bytes, file_offset);
        }
        let end = bytes.iter().position(|byte| *byte == 0).ok_or_else(|| {
            Error::invalid(format!("unterminated ASCII text at {file_offset:#x}"))
        })?;
        if bytes[end..].iter().any(|byte| *byte != 0) {
            return invalid("nonzero bytes after ASCII terminator");
        }
        let text = std::str::from_utf8(&bytes[..end])
            .map_err(|error| Error::invalid(error.to_string()))?;
        self.encode(text, bytes.len() - 1)?;
        Ok(text.into())
    }

    pub(crate) fn as_str(self) -> &'static str {
        match self {
            Self::GameLiteral => "game-literal",
            Self::GameFixedLiteral => "game-fixed-literal",
            Self::GameExactLiteral => "game-exact-literal",
            Self::GameKeyboardCharacter => "game-keyboard-character",
            Self::GameCountedLiteral => "game-counted-literal",
            Self::GamePrefixedLiteral => "game-prefixed-literal",
            Self::GameGlyphs => "game-glyphs",
            Self::GameRawGlyphs => "game-raw-glyphs",
            Self::GameFixedGlyphs => "game-fixed-glyphs",
            Self::UppercaseGlyphs => "uppercase-glyphs",
            Self::ShiftJisDigit => "shift-jis-digit",
            Self::ShiftJisTitleFormat => "shift-jis-title-format",
            Self::AsciiLiteral => "ascii-literal",
            Self::AsciiUppercaseLiteral => "ascii-uppercase-literal",
            Self::AsciiCreditsLiteral => "ascii-credits-literal",
            Self::AsciiFormatLiteral => "ascii-format-literal",
            Self::AsciiDigitGlyphLiteral => "ascii-digit-glyph-literal",
            Self::AsciiDashGlyphLiteral => "ascii-dash-glyph-literal",
            Self::AsciiDecimalFormat => "ascii-decimal-format",
            Self::AsciiI32DecimalFormat => "ascii-i32-decimal-format",
            Self::AsciiI32WideDecimalFormat => "ascii-i32-wide-decimal-format",
            Self::AsciiI16PlusOneDecimalFormat => "ascii-i16-plus-one-decimal-format",
            Self::AsciiI8DecimalFormat => "ascii-i8-decimal-format",
            Self::AsciiSignedDecimalPairFormat => "ascii-signed-decimal-pair-format",
            Self::AsciiI8PlusOneU8DecimalPairFormat => "ascii-i8-plus-one-u8-decimal-pair-format",
            Self::AsciiU8DecimalFormat => "ascii-u8-decimal-format",
            Self::AsciiU8PlusOneDecimalFormat => "ascii-u8-plus-one-decimal-format",
            Self::AsciiU8DecimalFieldFormat => "ascii-u8-decimal-field-format",
            Self::AsciiU8LabeledDecimalFormat => "ascii-u8-labeled-decimal-format",
            Self::AsciiU8DecimalPairFormat => "ascii-u8-decimal-pair-format",
            Self::AsciiU8DecimalTripleFormat => "ascii-u8-decimal-triple-format",
            Self::AsciiU7DecimalFormat => "ascii-u7-decimal-format",
            Self::AsciiU16DecimalFormat => "ascii-u16-decimal-format",
            Self::AsciiU16DecimalFieldFormat => "ascii-u16-decimal-field-format",
            Self::AsciiTrainingScoreFormat => "ascii-training-score-format",
            Self::AsciiPriceDecimalFormat => "ascii-price-decimal-format",
            Self::AsciiTotalDecimalFormat => "ascii-total-decimal-format",
            Self::AsciiFieldCountFormat => "ascii-field-count-format",
            Self::AsciiFieldScoreFormat => "ascii-field-score-format",
            Self::AsciiFieldTimeFormat => "ascii-field-time-format",
            Self::AsciiFieldDistanceFormat => "ascii-field-distance-format",
            Self::AsciiFieldDigitsFormat => "ascii-field-digits-format",
            Self::AsciiFieldByteFormat => "ascii-field-byte-format",
            Self::AsciiPartsFormat => "ascii-parts-format",
            Self::AsciiShopPriceFormat => "ascii-shop-price-format",
        }
    }

    pub(crate) const fn terminator_bytes(self) -> usize {
        match self {
            Self::GameFixedLiteral
            | Self::GameFixedGlyphs
            | Self::AsciiCreditsLiteral
            | Self::GameExactLiteral
            | Self::GameCountedLiteral
            | Self::GamePrefixedLiteral
            | Self::GameKeyboardCharacter => 0,
            _ => 1,
        }
    }

    pub(crate) const fn length_bytes(self) -> usize {
        match self {
            Self::GameCountedLiteral | Self::GamePrefixedLiteral => 1,
            _ => 0,
        }
    }

    pub(crate) const fn prefix_bytes(self) -> usize {
        match self {
            Self::GamePrefixedLiteral => 1,
            _ => 0,
        }
    }

    pub(crate) fn encode_field(self, text: &str, capacity: usize) -> Result<Vec<u8>> {
        let maximum = self.max_encoded_size(capacity)?;
        let mut bytes = self.encode(text, maximum)?;
        if self.length_bytes() != 0 {
            let length = u8::try_from(bytes.len())
                .map_err(|_| Error::invalid("inline count exceeds one byte".into()))?;
            if self == Self::GamePrefixedLiteral {
                bytes.insert(0, length);
            } else {
                bytes.resize(maximum, 0);
                bytes.push(length);
            }
        }
        Ok(bytes)
    }

    pub(crate) fn max_encoded_size(self, capacity: usize) -> Result<usize> {
        capacity
            .checked_sub(self.terminator_bytes() + self.length_bytes())
            .ok_or_else(|| Error::invalid("inline allocation cannot hold its metadata".into()))
    }

    pub(crate) fn commands(self, text: &str, capacity: usize) -> Result<Vec<GlyphCommand>> {
        if self == Self::UppercaseGlyphs {
            let bytes = self.encode(text, capacity)?;
            let terminator_offset = bytes.len();
            let mut commands: Vec<_> = bytes
                .into_iter()
                .enumerate()
                .filter(|(_, byte)| !byte.is_ascii_uppercase() && *byte != 0xff)
                .map(|(offset, code)| {
                    let glyph_index = code.wrapping_sub(0x3f);
                    GlyphCommand::Atlas {
                        offset,
                        code,
                        name: if code == 0x40 {
                            "exclamation-mark"
                        } else {
                            "byte"
                        },
                        glyph_index,
                        uv: [(glyph_index % 21) * 12, 36 + (glyph_index / 21) * 12],
                    }
                })
                .collect();
            commands.push(GlyphCommand::Terminator {
                offset: terminator_offset,
                code: 0,
                name: "nul",
            });
            return Ok(commands);
        }
        if matches!(self, Self::GameRawGlyphs | Self::GameFixedGlyphs) {
            return Ok(self
                .encode(text, capacity)?
                .into_iter()
                .enumerate()
                .filter(|(_, byte)| literal_char(*byte).is_none())
                .map(|(offset, code)| GlyphCommand::Raw {
                    offset,
                    code,
                    name: "byte",
                })
                .collect());
        }
        if self != Self::GameGlyphs {
            return Ok(Vec::new());
        }
        let bytes = self.encode(text, capacity)?;
        let mut commands = Vec::new();
        let mut offset = 0;
        while offset < bytes.len() {
            if bytes[offset] == 0x15 {
                commands.push(GlyphCommand::Game {
                    offset,
                    code: 0x15,
                    name: "glyph",
                    operands: [bytes[offset + 1]],
                });
                offset += 2;
            } else {
                offset += 1;
            }
        }
        Ok(commands)
    }

    pub(crate) fn max_nonblank_glyphs(self, capacity: usize) -> Option<usize> {
        (self == Self::UppercaseGlyphs).then_some(capacity.min(UPPERCASE_GLYPH_LIMIT))
    }
}

fn keyboard_character(byte: u8) -> bool {
    byte.is_ascii_alphanumeric() || matches!(byte, 0x3c..=0x3e | 0x5c | 0x5d | 0xff)
}

fn encode_title(text: &str, capacity: usize) -> Result<Vec<u8>> {
    let mut characters = text.chars();
    let mut bytes = Vec::new();
    let mut arguments = 0;
    while let Some(character) = characters.next() {
        let pair = match character {
            '%' if characters.next() == Some('s') => {
                arguments += 1;
                *b"%s"
            }
            '　' => [0x81, 0x40],
            '（' => [0x81, 0x69],
            '）' => [0x81, 0x6a],
            '．' => [0x81, 0x44],
            '０'..='９' => [0x82, 0x4f + (character as u32 - '０' as u32) as u8],
            'Ａ'..='Ｚ' => [0x82, 0x60 + (character as u32 - 'Ａ' as u32) as u8],
            'ａ'..='ｚ' => [0x82, 0x81 + (character as u32 - 'ａ' as u32) as u8],
            _ => {
                return invalid(
                    "Shift-JIS title requires full-width Latin letters, digits, space, parentheses or full stop, and plain %s conversions",
                );
            }
        };
        bytes.extend_from_slice(&pair);
        if bytes.len() > capacity {
            return Err(Error::capacity(
                bytes.len(),
                capacity,
                "Shift-JIS title format exceeds its allocation",
            ));
        }
    }
    if arguments != 7 || bytes.len() != 64 {
        return invalid(
            "Shift-JIS title must retain seven %s conversions and exactly 64 encoded bytes; pad with full-width spaces",
        );
    }
    Ok(bytes)
}

fn decode_title(bytes: &[u8], file_offset: usize) -> Result<String> {
    if bytes.len() != 65 || bytes[64] != 0 {
        return invalid(format!("invalid Shift-JIS title at {file_offset:#x}"));
    }
    let mut text = String::new();
    for pair in bytes[..64].as_chunks::<2>().0 {
        let scalar = match (pair[0], pair[1]) {
            (b'%', b's') => {
                text.push_str("%s");
                continue;
            }
            (0x81, 0x40) => '　' as u32,
            (0x81, 0x69) => '（' as u32,
            (0x81, 0x6a) => '）' as u32,
            (0x81, 0x44) => '．' as u32,
            (0x82, trail @ 0x4f..=0x58) => '０' as u32 + u32::from(trail - 0x4f),
            (0x82, trail @ 0x60..=0x79) => 'Ａ' as u32 + u32::from(trail - 0x60),
            (0x82, trail @ 0x81..=0x9a) => 'ａ' as u32 + u32::from(trail - 0x81),
            _ => {
                return invalid(format!(
                    "unsupported Shift-JIS title bytes at {file_offset:#x}"
                ));
            }
        };
        text.push(char::from_u32(scalar).ok_or_else(|| {
            Error::invalid(format!("invalid Shift-JIS title at {file_offset:#x}"))
        })?);
    }
    encode_title(&text, 64)?;
    Ok(text)
}

// The game replaces byte 2 after formatting. Keep the first field and separator
// fixed. The formatter dispatches both d and i to 0x8017e700.
fn field_display_size(codec: Codec, text: &str) -> Result<usize> {
    let Some(tail) = text.strip_prefix("%02d.") else {
        return invalid("field display must retain the leading %02d. and its separator");
    };
    match codec {
        Codec::AsciiFieldTimeFormat if matches!(tail, "%02d" | "%02i") => Ok(7),
        Codec::AsciiFieldDigitsFormat if matches!(tail, "%d%d" | "%d%i" | "%i%d" | "%i%i") => Ok(7),
        Codec::AsciiFieldDistanceFormat
            if matches!(
                tail.as_bytes(),
                [b'%', b'0', b'2', b'd' | b'i', b'A'..=b'Z']
            ) =>
        {
            Ok(8)
        }
        _ => invalid("field display must preserve argument order, widths and suffix length"),
    }
}

fn decimal_format_size(text: &str, arguments: &[usize], max_width: usize) -> Result<usize> {
    if !text.bytes().all(|byte| (0x20..=0x7e).contains(&byte)) {
        return invalid("ASCII decimal format requires printable ASCII");
    }
    let mut bytes = text.bytes().peekable();
    let mut argument = 0;
    let mut size = 0;
    while let Some(byte) = bytes.next() {
        if byte != b'%' {
            size += 1;
            continue;
        }
        let padded = bytes.peek() == Some(&b'0');
        if padded {
            bytes.next();
        }
        let width = match bytes.peek().copied() {
            Some(byte @ b'1'..=b'9') if usize::from(byte - b'0') <= max_width => {
                bytes.next();
                usize::from(byte - b'0')
            }
            _ if !padded => 0,
            _ => {
                return invalid(format!(
                    "zero padding requires a decimal width from 1 to {max_width}"
                ));
            }
        };
        if bytes.next() != Some(b'd') || argument >= arguments.len() {
            return invalid(format!(
                "decimal format requires its ordered %d arguments and optional width 1..{max_width}",
            ));
        }
        size += arguments[argument].max(width);
        argument += 1;
    }
    if argument != arguments.len() {
        return invalid("decimal format must retain every argument");
    }
    Ok(size)
}

#[derive(Serialize)]
#[serde(untagged)]
pub(crate) enum GlyphCommand {
    Raw {
        offset: usize,
        code: u8,
        name: &'static str,
    },
    Game {
        offset: usize,
        code: u8,
        name: &'static str,
        operands: [u8; 1],
    },
    Atlas {
        offset: usize,
        code: u8,
        name: &'static str,
        glyph_index: u8,
        uv: [u8; 2],
    },
    Terminator {
        offset: usize,
        code: u8,
        name: &'static str,
    },
}

impl GlyphCommand {
    pub(crate) fn name(&self) -> &'static str {
        match self {
            Self::Raw { name, .. }
            | Self::Game { name, .. }
            | Self::Atlas { name, .. }
            | Self::Terminator { name, .. } => name,
        }
    }

    fn is_glyph(&self) -> bool {
        !matches!(self, Self::Terminator { .. })
    }
}

pub(crate) fn uppercase_glyph_char(byte: u8) -> Option<char> {
    match byte {
        b'A'..=b'Z' => Some(char::from(byte)),
        0x40 => Some('!'),
        0xff => Some(' '),
        _ => None,
    }
}

fn uppercase_glyph_byte(character: char) -> Option<u8> {
    match character {
        'A'..='Z' => Some(character as u8),
        '!' => Some(0x40),
        ' ' => Some(0xff),
        _ => None,
    }
}

fn glyph_operand(tail: &str) -> Result<(u8, &str)> {
    let (operand, remaining) = tail
        .split_once(")}")
        .ok_or_else(|| Error::invalid("unterminated glyph operand".into()))?;
    if operand.len() != 2 || !operand.bytes().all(|byte| byte.is_ascii_hexdigit()) {
        return invalid("glyph operand requires exactly two hexadecimal digits");
    }
    let byte =
        u8::from_str_radix(operand, 16).map_err(|error| Error::invalid(error.to_string()))?;
    Ok((byte, remaining))
}

fn encode_uppercase_glyphs(text: &str, capacity: usize) -> Result<Vec<u8>> {
    let mut text = text
        .strip_suffix("{nul}")
        .ok_or_else(|| Error::invalid("uppercase glyph text must end with {nul}".into()))?;
    let mut bytes = Vec::new();
    let mut nonblank = 0;
    while let Some(character) = text.chars().next() {
        let byte = if let Some(tail) = text.strip_prefix("{byte(0x") {
            let (byte, remaining) = glyph_operand(tail)?;

            if byte == 0 || uppercase_glyph_char(byte).is_some() {
                return invalid(
                    "use trailing {nul} for NUL; write known letters, ! and spaces literally",
                );
            }
            text = remaining;
            byte
        } else {
            let byte = uppercase_glyph_byte(character).ok_or_else(|| {
                Error::invalid("uppercase glyph text requires A-Z, !, spaces or byte tokens".into())
            })?;
            text = &text[character.len_utf8()..];
            byte
        };
        bytes.push(byte);
        nonblank += usize::from(byte != 0xff);
        if bytes.len() > capacity {
            return Err(Error::capacity(
                bytes.len(),
                capacity,
                format!("uppercase glyph text exceeds its {capacity}-byte field"),
            ));
        }
        if nonblank > UPPERCASE_GLYPH_LIMIT {
            return invalid(format!(
                "uppercase glyph text exceeds its {UPPERCASE_GLYPH_LIMIT} nonblank glyph limit"
            ));
        }
    }
    Ok(bytes)
}

fn decode_uppercase_glyphs(bytes: &[u8], file_offset: usize) -> Result<String> {
    let end = bytes.iter().position(|byte| *byte == 0).ok_or_else(|| {
        Error::invalid(format!(
            "unterminated uppercase glyph text at {file_offset:#x}"
        ))
    })?;
    if bytes[end..].iter().any(|byte| *byte != 0) {
        return invalid("nonzero bytes after uppercase glyph terminator");
    }
    let mut text = String::new();
    for &byte in &bytes[..end] {
        match uppercase_glyph_char(byte) {
            Some(character) => text.push(character),
            None => text.push_str(&format!("{{byte(0x{byte:02X})}}")),
        }
    }
    text.push_str("{nul}");
    encode_uppercase_glyphs(&text, bytes.len() - 1)?;
    Ok(text)
}

fn raw_glyph(codec: Codec, byte: u8) -> bool {
    match codec {
        Codec::GameRawGlyphs => matches!(byte, 0x12 | 0x20 | 0x27 | 0xa0 | 0xb3),
        Codec::GameFixedGlyphs => matches!(
            byte,
            0xac | 0xad
                | 0xb4
                | 0xb7
                | 0xbd
                | 0xbf
                | 0xc0
                | 0xcd
                | 0xd1
                | 0xd2
                | 0xd4
                | 0xd5
                | 0xd8
                | 0xda
                | 0xe0
                | 0xe2
                | 0xf0
                | 0xf9
                | 0xfa
                | 0xfc
        ),
        _ => false,
    }
}

fn encode_glyphs(codec: Codec, mut text: &str, capacity: usize) -> Result<Vec<u8>> {
    let mut bytes = Vec::new();
    while let Some(character) = text.chars().next() {
        if let Some(tail) = text.strip_prefix("{byte(0x") {
            let (byte, remaining) = glyph_operand(tail)?;
            if !raw_glyph(codec, byte) {
                return invalid("glyph byte is outside this field's verified alphabet");
            }
            bytes.push(byte);
            text = remaining;
        } else if codec == Codec::GameGlyphs
            && let Some(tail) = text.strip_prefix("{glyph(0x")
        {
            let (operand, remaining) = glyph_operand(tail)?;

            if operand == 0 {
                return invalid("NUL glyph operand would truncate the BIOS string append");
            }
            bytes.extend_from_slice(&[0x15, operand]);
            text = remaining;
        } else {
            bytes.push(literal_byte(character).ok_or_else(|| {
                Error::invalid(format!("unsupported inline glyph character {character:?}"))
            })?);
            text = &text[character.len_utf8()..];
        }
        if bytes.len() > capacity {
            return Err(Error::capacity(
                bytes.len(),
                capacity,
                format!("inline glyph text exceeds its {capacity}-byte field"),
            ));
        }
    }
    Ok(bytes)
}

fn decode_glyphs(codec: Codec, bytes: &[u8], file_offset: usize) -> Result<String> {
    let end = match bytes.iter().position(|&byte| byte == 0) {
        Some(end) => end,
        None if codec == Codec::GameFixedGlyphs => bytes.len(),
        None => {
            return invalid(format!(
                "unterminated inline glyph text at {file_offset:#x}"
            ));
        }
    };
    if bytes[end..].iter().any(|byte| *byte != 0) {
        return invalid("nonzero bytes after inline glyph text terminator");
    }
    let mut text = String::new();
    let mut offset = 0;
    while offset < end {
        if raw_glyph(codec, bytes[offset]) {
            text.push_str(&format!("{{byte(0x{:02X})}}", bytes[offset]));
            offset += 1;
        } else if codec == Codec::GameGlyphs && bytes[offset] == 0x15 {
            if offset + 1 >= end {
                return invalid("inline glyph command has no nonzero operand before NUL");
            }
            text.push_str(&format!("{{glyph(0x{:02X})}}", bytes[offset + 1]));
            offset += 2;
        } else {
            text.push(literal_char(bytes[offset]).ok_or_else(|| {
                Error::invalid(format!(
                    "unknown inline glyph byte at {:#x}",
                    file_offset + offset
                ))
            })?);
            offset += 1;
        }
    }
    Ok(text)
}

struct Allocation {
    address: u32,
    capacity: usize,
    references: &'static [u32],
    renderers: &'static [u32],
    codec: Codec,
}

impl Allocation {
    const fn shift_jis_digit(address: u32, references: &'static [u32]) -> Self {
        Self {
            address,
            capacity: 3,
            references,
            renderers: &[],
            codec: Codec::ShiftJisDigit,
        }
    }

    const fn keyboard_character(address: u32) -> Self {
        Self {
            address,
            capacity: 1,
            references: &[],
            renderers: &[0x8014f800],
            codec: Codec::GameKeyboardCharacter,
        }
    }

    const fn ascii_literal(address: u32, capacity: usize) -> Self {
        Self {
            address,
            capacity,
            references: &[],
            renderers: &[0x80150098],
            codec: Codec::AsciiLiteral,
        }
    }

    const fn credits_literal(address: u32, capacity: usize, references: &'static [u32]) -> Self {
        Self {
            address,
            capacity,
            references,
            renderers: &[0x801f91f0],
            codec: Codec::AsciiCreditsLiteral,
        }
    }

    const fn uppercase_literal(address: u32, capacity: usize, renderers: &'static [u32]) -> Self {
        Self {
            address,
            capacity,
            references: &[],
            renderers,
            codec: Codec::AsciiUppercaseLiteral,
        }
    }

    const fn uppercase_glyphs(address: u32, capacity: usize, renderers: &'static [u32]) -> Self {
        Self {
            address,
            capacity,
            references: &[],
            renderers,
            codec: Codec::UppercaseGlyphs,
        }
    }

    const fn fixed_literal(address: u32, capacity: usize, renderers: &'static [u32]) -> Self {
        Self {
            address,
            capacity,
            references: &[],
            renderers,
            codec: Codec::GameFixedLiteral,
        }
    }

    const fn exact_literal(
        address: u32,
        capacity: usize,
        references: &'static [u32],
        renderers: &'static [u32],
    ) -> Self {
        Self {
            address,
            capacity,
            references,
            renderers,
            codec: Codec::GameExactLiteral,
        }
    }

    const fn control_label(address: u32) -> Self {
        Self {
            address,
            capacity: 7,
            references: &[],
            renderers: &[0x8014f800],
            codec: Codec::GamePrefixedLiteral,
        }
    }

    const fn counted(address: u32) -> Self {
        Self {
            address,
            capacity: 8,
            references: &[],
            renderers: &[0x8014fc90],
            codec: Codec::GameCountedLiteral,
        }
    }

    const fn literal(
        address: u32,
        capacity: usize,
        references: &'static [u32],
        renderers: &'static [u32],
    ) -> Self {
        Self {
            address,
            capacity,
            references,
            renderers,
            codec: Codec::GameLiteral,
        }
    }

    const fn decimal(address: u32, capacity: usize) -> Self {
        Self {
            address,
            capacity,
            references: &[],
            renderers: &[0x80150098],
            codec: Codec::AsciiDecimalFormat,
        }
    }

    const fn bounded_format(
        address: u32,
        capacity: usize,
        codec: Codec,
        renderers: &'static [u32],
    ) -> Self {
        Self {
            address,
            capacity,
            references: &[],
            renderers,
            codec,
        }
    }

    const fn glyphs(address: u32, capacity: usize, renderers: &'static [u32]) -> Self {
        Self {
            address,
            capacity,
            references: &[],
            renderers,
            codec: Codec::GameGlyphs,
        }
    }
}

struct Layout {
    name: &'static str,
    load: u32,
    size: usize,
    sha256: &'static str,
    consumers: &'static [u32],
    allocations: &'static [Allocation],
}

#[derive(Serialize, Deserialize)]
#[serde(deny_unknown_fields)]
pub struct Document {
    schema: String,
    pub(crate) source: String,
    pub(crate) source_sha256: String,
    pub(crate) layout: String,
    pub entry: usize,
    entry_offset: usize,
    load_address: u32,
    pub(crate) consumers: Vec<u32>,
    pub strings: Vec<Text>,
}

impl Document {
    pub(crate) fn glyph_count(&self) -> Result<usize> {
        self.strings.iter().try_fold(0, |count, row| {
            let maximum = row.codec.max_encoded_size(row.capacity)?;
            Ok(count
                + row
                    .codec
                    .commands(&row.text, maximum)?
                    .iter()
                    .filter(|command| command.is_glyph())
                    .count())
        })
    }
}

#[derive(Serialize, Deserialize)]
#[serde(deny_unknown_fields)]
pub struct Text {
    index: usize,
    pub address: u32,
    pub file_offset: usize,
    payload_offset: usize,
    pub capacity: usize,
    pub renderers: Vec<u32>,
    pub(crate) codec: Codec,
    pub(crate) references: Vec<u32>,
    pub(crate) text: String,
}

impl Layout {
    fn mask(&self, payload: &mut [u8]) {
        for allocation in self.allocations {
            let at = (allocation.address - self.load) as usize;
            payload[at..at + allocation.capacity].fill(0);
        }
    }
}

pub(super) fn mask_game(payload: &mut [u8]) {
    layouts::GAME.mask(payload);
}

fn layout_for(data: &[u8], entry: Entry, payload: &[u8]) -> Option<&'static Layout> {
    LAYOUTS.iter().find(|layout| {
        if entry.ram_ptr != layout.load || payload.len() != layout.size {
            return false;
        }
        let mut masked = payload.to_vec();
        if layout.load == crate::game::LOAD && layout.size == crate::game::PAYLOAD_SIZE {
            if entry.index != 0 || entry.offset != 0x800 || !crate::game::supports_archive(data) {
                return false;
            }
            crate::game::mask_text(&mut masked);
        } else {
            layout.mask(&mut masked);
        }

        sha256_hex(&masked) == layout.sha256
    })
}

pub fn supports(data: &[u8], entry: Entry, payload: &[u8]) -> bool {
    layout_for(data, entry, payload).is_some()
}

pub fn extract(path: &Path, data: &[u8], entry: Entry, payload: &[u8]) -> Result<Document> {
    let layout = layout_for(data, entry, payload)
        .ok_or_else(|| Error::invalid("unsupported inline text layout".into()))?;
    let strings = layout
        .allocations
        .iter()
        .enumerate()
        .map(|(index, allocation)| {
            let Allocation {
                address,
                capacity,
                references,
                renderers,
                codec,
            } = *allocation;
            let payload_offset = (address - layout.load) as usize;
            let bytes = &payload[payload_offset..payload_offset + capacity];
            if codec.terminator_bytes() != 0 && !bytes.contains(&0) {
                return invalid("inline literal string must retain its NUL terminator");
            }
            Ok(Text {
                index,
                address,
                file_offset: entry.offset + payload_offset,
                payload_offset,
                capacity,
                renderers: renderers.to_vec(),
                codec,
                references: references.to_vec(),
                text: codec.decode(bytes, entry.offset + payload_offset)?,
            })
        })
        .collect::<Result<_>>()?;
    Ok(Document {
        schema: SCHEMA.into(),
        source: path.to_string_lossy().into(),
        source_sha256: sha256_hex(data),
        layout: layout.name.into(),
        entry: entry.index,
        entry_offset: entry.offset,
        load_address: layout.load,
        consumers: layout.consumers.into(),
        strings,
    })
}

pub fn parse(data: &[u8]) -> Result<Document> {
    let document: Document = serde_json::from_slice(data)?;
    let layout = LAYOUTS
        .iter()
        .find(|layout| layout.name == document.layout)
        .ok_or_else(|| Error::invalid("unknown inline text layout".into()))?;
    if document.schema != SCHEMA
        || document.load_address != layout.load
        || document.consumers != layout.consumers
        || document.source_sha256.len() != 64
        || !document
            .source_sha256
            .bytes()
            .all(|byte| byte.is_ascii_hexdigit())
    {
        return invalid("invalid inline text document identity");
    }
    let mut seen = BTreeSet::new();
    for row in &document.strings {
        let Some(allocation) = layout.allocations.get(row.index) else {
            return invalid("unknown inline string allocation");
        };
        let Allocation {
            address,
            capacity,
            references,
            renderers,
            codec,
        } = *allocation;
        let offset = (address - layout.load) as usize;
        if !seen.insert(row.index)
            || row.address != address
            || row.payload_offset != offset
            || document.entry_offset.checked_add(offset) != Some(row.file_offset)
            || row.capacity != capacity
            || row.renderers != renderers
            || row.codec != codec
            || row.references != references
        {
            return invalid("unknown, duplicate or changed inline string allocation");
        }
        codec
            .encode(&row.text, codec.max_encoded_size(capacity)?)
            .map_err(|error| {
                error
                    .codec()
                    .at_rows(None, vec![row.index], Some(row.file_offset))
            })?;
    }
    if seen.len() != layout.allocations.len() {
        return invalid("inline text document must retain all supported strings");
    }
    Ok(document)
}

pub fn render(document: &Document) -> Result<Vec<u8>> {
    Ok(serde_json::to_vec_pretty(document)?)
}
