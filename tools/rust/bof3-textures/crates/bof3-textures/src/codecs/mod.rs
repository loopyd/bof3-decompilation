//! Lossless conversion between indexed texels, little-endian palette words and PNG pixels.

pub(crate) mod bank;
pub(crate) mod bank_image;
pub(crate) mod formats;
pub(crate) mod lzss;
pub(crate) mod packed;
pub(crate) mod palette;
pub(crate) mod png;

pub use formats::{indices, words_from_indices};
pub use palette::Palette;
pub use png::{IndexedImage, WordImage, rgba_word, word_rgba};

#[derive(Debug, Clone, Copy, PartialEq, Eq, serde::Serialize)]
pub struct AreaSample {
    pub texture_byte: usize,
    pub nibble: u8,
    pub index: u8,
    pub palette_byte: usize,
    pub color_word: u16,
}

pub fn area_sample(
    image: (u32, &[u8]),
    colors: (u32, &[u8]),
    clut: u16,
    [u, v]: [u8; 2],
) -> Option<AreaSample> {
    let upload = formats::Upload::from_argument(image.0, image.1.len()).ok()?;
    let x = 704 + usize::from(u) / 4;
    let y = 256 + usize::from(v);
    let tile = (0..upload.chunks)
        .rev()
        .find(|&i| upload.position(i) == (x & !31, y & !31))?;
    let texture_byte =
        tile * formats::CHUNK_BYTES + 2 * ((y % 32) * 32 + x % 32) + usize::from((u >> 1) & 1);
    let nibble = u & 1;
    let index = (image.1.get(texture_byte)? >> (nibble * 4)) & 15;
    let palette = palette::PaletteUpload::from_argument(colors.0, colors.1.len())?;
    let column = usize::from(clut & 63) * 16 + usize::from(index);
    if column >= 256 {
        return None;
    }
    let address = usize::from(clut >> 6) * 256 + column;
    let relative = address.checked_sub(palette.vram_y * 256 + palette.vram_x_words)?;
    let palette_byte = relative * 2;
    let color_word = u16::from_le_bytes(
        colors
            .1
            .get(palette_byte..palette_byte + 2)?
            .try_into()
            .ok()?,
    );
    Some(AreaSample {
        texture_byte,
        nibble,
        index,
        palette_byte,
        color_word,
    })
}

pub struct AreaPage {
    pub indices: Vec<u8>,
    pub palettes: [u8; 512],
}

pub fn area_page(image: (u32, &[u8]), colors: (u32, &[u8])) -> Option<AreaPage> {
    let upload = formats::Upload::from_argument(image.0, image.1.len()).ok()?;
    let palette = palette::PaletteUpload::from_argument(colors.0, colors.1.len())?;
    let start = (483usize * 256).checked_sub(palette.vram_y * 256 + palette.vram_x_words)? * 2;
    let palettes = colors.1.get(start..start + 512)?.try_into().ok()?;
    let mut indices = vec![u8::MAX; 256 * 256];
    for (tile, bytes) in image
        .1
        .as_chunks::<{ formats::CHUNK_BYTES }>()
        .0
        .iter()
        .enumerate()
    {
        let (x, y) = upload.position(tile);
        if !(704..768).contains(&x) || !(256..512).contains(&y) {
            continue;
        }
        for (line, src) in bytes.as_chunks::<64>().0.iter().enumerate() {
            let offset = (y - 256 + line) * 256 + (x - 704) * 4;
            let dst = &mut indices[offset..offset + 128];
            for (pair, byte) in dst.as_chunks_mut::<2>().0.iter_mut().zip(src) {
                pair.copy_from_slice(&[byte & 15, byte >> 4]);
            }
        }
    }
    indices
        .iter()
        .all(|&v| v < 16)
        .then_some(AreaPage { indices, palettes })
}

#[test]
fn area_page_matches_samples_and_requires_complete_uploads() {
    let mut data = vec![0; 16 * 2048];
    for (i, value) in data.iter_mut().enumerate() {
        *value = (i.wrapping_mul(73) ^ (i >> 10)) as u8;
    }
    let mut colors = [0; 512];
    colors[510..].copy_from_slice(&0x8000u16.to_le_bytes());
    let image = (0x16080200, &data[..]);
    let palette = (0x80033e00, &colors[..]);
    let page = area_page(image, palette).unwrap();
    assert_eq!(page.palettes, colors);
    for y in 0..=255u8 {
        for x in 0..=255u8 {
            let sample = area_sample(image, palette, 0x78cf, [x, y]).unwrap();
            assert_eq!(
                page.indices[usize::from(y) * 256 + usize::from(x)],
                sample.index
            );
        }
    }
    assert!(area_page((image.0, &data[2048..]), palette).is_none());
    assert!(area_page(image, (palette.0, &colors[..480])).is_none());
}

#[test]
fn distinct_area_indices() {
    let mut image = [0u8; 2048];
    image[0] = 0x52;
    let mut colors = [0u8; 32];
    for i in [2, 5] {
        colors[i * 2..i * 2 + 2].copy_from_slice(&0x8123u16.to_le_bytes());
    }
    let read = |u| area_sample((0x16080100, &image), (0x80033e00, &colors), 0x78c0, [u, 0]);
    let a = read(0).unwrap();
    let b = read(1).unwrap();
    assert_eq!((a.index, b.index, a.nibble, b.nibble), (2, 5, 0, 1));
    assert_eq!((a.color_word, b.color_word), (0x8123, 0x8123));
    assert_eq!((a.palette_byte, b.palette_byte), (4, 10));
    assert_eq!(read(128), None);
}
