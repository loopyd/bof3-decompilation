use crate::{
    Error, Result,
    palette::{Clut, Color, Stage},
    vram::{Vram, Word},
};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Texel {
    pub word: Word,
    pub index: Option<u8>,
    pub color: Color,
}

fn invalid() -> Error {
    Error::Invalid("missing texture word, page, or staged palette".into())
}

pub fn clut(address: u16, bits: u8) -> Result<Clut> {
    let c = Clut {
        origin: [usize::from(address & 63) * 16, usize::from(address >> 6)],
        length: match bits {
            4 => 16,
            8 => 256,
            _ => return Err(invalid()),
        },
    };
    c.address()?;
    Ok(c)
}

pub fn location(page: u16, [u, v]: [u8; 2]) -> Result<([usize; 2], u8, u8)> {
    let bits = match page >> 7 {
        0 => 4,
        1 => 8,
        2 => 16,
        _ => return Err(invalid()),
    };
    let packed = 16 / bits;
    let x = (usize::from(page & 15) * 64 + usize::from(u / packed)) % 1024;
    let y = usize::from(page & 16) * 16 + usize::from(v);
    Ok(([x, y], bits, (u % packed) * bits))
}

pub fn sample(
    vram: &Vram,
    palette: &Stage,
    page: u16,
    colors: Option<u16>,
    uv: [u8; 2],
    mut read: impl FnMut(Word) -> Option<u16>,
) -> Result<Texel> {
    if let Some(address) = colors {
        let x = usize::from(address & 63) * 16;
        let y = usize::from(address >> 6);
        if x >= 256 || y < 480 {
            let (at, bits, shift) = location(page, uv)?;
            if bits == 16 || x + (1 << bits) > 1024 {
                return Err(invalid());
            }
            let word = vram.word(at).ok_or_else(invalid)?;
            let index = ((read(word).ok_or_else(invalid)? >> shift) & ((1 << bits) - 1)) as u8;
            let source = vram.word([x + usize::from(index), y]).ok_or_else(invalid)?;
            let value = read(source).ok_or_else(invalid)?;
            return Ok(Texel {
                word,
                index: Some(index),
                color: Color {
                    source: Some(source),
                    value: Some(value),
                },
            });
        }
    }
    let colors = colors
        .map(|address| clut(address, location(page, uv)?.1))
        .transpose()?;
    sample_bank(vram, palette, page, colors, uv, read)
}

pub fn sample_bank(
    vram: &Vram,
    palette: &Stage,
    page: u16,
    colors: Option<Clut>,
    uv: [u8; 2],
    read: impl FnOnce(Word) -> Option<u16>,
) -> Result<Texel> {
    let (at, bits, shift) = location(page, uv)?;
    let word = vram.word(at).ok_or_else(invalid)?;
    let value = read(word).ok_or_else(invalid)?;
    if bits == 16 {
        if colors.is_some() {
            return Err(invalid());
        }
        return Ok(Texel {
            word,
            index: None,
            color: Color {
                source: Some(word),
                value: Some(value),
            },
        });
    }
    let clut = colors.ok_or_else(invalid)?;
    clut.address()?;
    let index = ((value >> shift) & ((1u16 << bits) - 1)) as u8;
    if clut.length > 1 << bits || usize::from(index) >= clut.length {
        return Err(invalid());
    }
    let [x, y] = clut.origin;
    let color = palette.word([x + usize::from(index), y])?;
    if color.value.is_none() {
        return Err(invalid());
    }
    Ok(Texel {
        word,
        index: Some(index),
        color,
    })
}
