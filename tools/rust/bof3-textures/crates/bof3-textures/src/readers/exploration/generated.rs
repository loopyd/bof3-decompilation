use crate::{
    Error, Result,
    catalog::Resource,
    readers::combat::graphics::Field,
    readers::exploration::area::{bytes, half},
};

const BASE: usize = 0x801eec00;
const MASK: usize = 0x801ef904 - BASE;
const TILES: usize = 0x801f13a4 - BASE;
const CENTERS: usize = 0x801ef9d8 - BASE;

fn invalid() -> Error {
    Error::Invalid("invalid generated texture source or draw state".into())
}

fn word(code: &[u8], at: usize) -> Result<u32> {
    Ok(u32::from_le_bytes(bytes(code, at, 4)?.try_into().unwrap()))
}

pub(crate) fn inspect(r: &mut Resource, code: &[u8], n: u8) -> Result<()> {
    match n {
        64 => {
            if word(code, MASK)? != 0x3404ffff || word(code, 0x801ef970 - BASE)? != 0x0c053959 {
                return Err(invalid());
            }
            for field in [Field::MaskRed, Field::MaskGreen, Field::MaskBlue] {
                r.graphics.choice(MASK, field, 0..=31);
            }
            for (i, uv) in [[0, 0], [0, 80], [88, 0], [88, 80]].into_iter().enumerate() {
                if tile(code, i)? != uv {
                    return Err(invalid());
                }
                r.graphics.choice(TILES + 4 * i, Field::TileU, [0, 88]);
                r.graphics.choice(TILES + 4 * i + 2, Field::TileV, [0, 80]);
            }
        }
        109 => {
            for site in [0x801eedc8, 0x801ef25c] {
                if word(code, site - BASE)? != 0x0c05eaf7 {
                    return Err(invalid());
                }
            }
            for (i, center) in [[228, 168], [92, 168], [92, 92], [228, 92]]
                .into_iter()
                .enumerate()
            {
                if read_center(code, i)? != center {
                    return Err(invalid());
                }
                r.graphics.choice(CENTERS + 8 * i, Field::CopyX, [92, 228]);
                r.graphics
                    .choice(CENTERS + 8 * i + 4, Field::CopyY, [92, 168]);
            }
        }
        _ => return Err(invalid()),
    }
    r.pack = "generator-inputs-verified".into();
    Ok(())
}

fn tile(code: &[u8], i: usize) -> Result<[u8; 2]> {
    match (half(code, TILES + 4 * i)?, half(code, TILES + 4 * i + 2)?) {
        (u @ (0 | 88), v @ (0 | 80)) => Ok([u as u8, v as u8]),
        _ => Err(invalid()),
    }
}

fn read_center(code: &[u8], i: usize) -> Result<[usize; 2]> {
    match (
        word(code, CENTERS + 8 * i)?,
        word(code, CENTERS + 8 * i + 4)?,
    ) {
        (x @ (92 | 228), y @ (92 | 168)) => Ok([x as usize, y as usize]),
        _ => Err(invalid()),
    }
}
