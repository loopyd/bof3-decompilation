//! Reversible US game text and literal codecs.

use crate::{Error, Result, command, models};

/// Decode a row, keeping unknown bytes and incomplete commands as byte escapes.
///
/// # Examples
///
/// ```
/// use bof3_text::codecs::{decode,encode};
/// let row = [b'A', 5, 0, 9, 0];
/// assert_eq!(decode(&row), "A{color(0x00)}{byte(0x09)}{end}");
/// assert_eq!(encode(&decode(&row))?, row);
/// # Ok::<(), bof3_text::Error>(())
/// ```
#[must_use]
pub fn decode(bytes: &[u8]) -> String {
    command::deserialize(bytes)
}

/// Encode editable commands and literals without adding padding or a terminator.
///
/// # Errors
/// Unknown characters, malformed commands and operands outside 0..=255 fail.
pub fn encode(text: &str) -> Result<Vec<u8>> {
    command::serialize(text).map_err(Error::codec)
}

/// Decode one literal. A command or an unmapped byte has no literal spelling.
#[must_use]
pub fn decode_literal(byte: u8) -> Option<char> {
    models::literal_char(byte)
}

/// Return the original game byte for a supported literal.
#[must_use]
pub fn encode_literal(character: char) -> Option<u8> {
    models::literal_byte(character)
}
