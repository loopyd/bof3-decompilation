use std::io::Cursor;

use ::png::{
    BitDepth, BlendOp, ColorType, DecodeOptions, Decoder, DisposeOp, Encoder, FrameControl, Limits,
    Reader, Transformations,
};

use crate::{Error, Result};

pub const MAX_PIXELS: usize = 1024 * 1024;
pub const MAX_INDEXED_PNG_BYTES: usize = MAX_PIXELS * 2 + 65536;
pub const MAX_WORD_PNG_BYTES: usize = MAX_PIXELS * 5 + 65536;
pub const MAX_APNG_PIXELS: usize = 4 * MAX_PIXELS;
pub const MAX_APNG_FRAMES: usize = 256;
pub const MAX_APNG_BYTES: usize = MAX_APNG_PIXELS * 5 + 65536;

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct WordImage {
    pub width: usize,
    pub height: usize,
    pub words: Vec<u16>,
}

impl WordImage {
    pub fn validate(&self) -> Result<()> {
        if self.words.len() != dimensions(self.width, self.height)? {
            return Err(Error::Invalid(
                "color-word image must contain width*height words".into(),
            ));
        }
        Ok(())
    }
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct IndexedImage {
    pub width: usize,
    pub height: usize,
    pub indices: Vec<u8>,
    /// Exact PNG display palette in BGRA order, with 256 entries.
    pub palette_bgra: Vec<u8>,
}

impl IndexedImage {
    pub(crate) fn diagnostic(width: usize, height: usize, indices: Vec<u8>) -> Self {
        Self {
            width,
            height,
            indices,
            palette_bgra: (0..=255)
                .flat_map(|value| [value, value, value, 255])
                .collect(),
        }
    }

    pub fn validate(&self) -> Result<()> {
        let pixels = dimensions(self.width, self.height)?;
        if self.indices.len() != pixels || self.palette_bgra.len() != 1024 {
            return Err(Error::Invalid(
                "indexed image must contain width*height indices and 256 BGRA colors".into(),
            ));
        }
        Ok(())
    }
}

fn dimensions(width: usize, height: usize) -> Result<usize> {
    width
        .checked_mul(height)
        .filter(|count| width > 0 && height > 0 && *count <= MAX_PIXELS)
        .ok_or_else(|| {
            Error::Invalid(format!(
                "PNG dimensions {width}x{height} exceed the nonempty {MAX_PIXELS}-pixel bound"
            ))
        })
}

fn invalid(reason: &str) -> Error {
    Error::Invalid(format!("PNG: {reason}"))
}

fn encoding(error: ::png::EncodingError) -> Error {
    Error::Codec(format!("PNG encode failed: {error}"))
}

fn decoding(error: ::png::DecodingError) -> Error {
    invalid(&error.to_string())
}

fn check_controls(bytes: &[u8], expected: Option<u32>) -> Result<()> {
    let mut chunks = &bytes[8..];
    let mut animations = 0;
    let mut frames = 0;
    while let Some((size, body)) = chunks.split_first_chunk::<4>() {
        let (kind, _) = body
            .split_first_chunk::<4>()
            .ok_or_else(|| invalid("missing chunk type"))?;
        match kind {
            b"acTL" => animations += 1,
            b"fcTL" => frames += 1,
            b"fdAT" if expected.is_none() => return Err(invalid("unexpected frame data")),
            _ => {}
        }
        let length = (u32::from_be_bytes(*size) as usize)
            .checked_add(8)
            .ok_or_else(|| invalid("chunk length overflow"))?;
        chunks = body
            .get(length..)
            .ok_or_else(|| invalid("truncated chunk"))?;
    }
    if animations != u32::from(expected.is_some()) || frames != expected.unwrap_or(0) {
        return Err(invalid("animation controls disagree with frame count"));
    }
    Ok(())
}

fn read<T>(
    bytes: &[u8],
    limit: usize,
    animated: bool,
    decode: impl FnOnce(&mut Reader<&mut Cursor<&[u8]>>) -> Result<T>,
) -> Result<T> {
    if bytes.len() > limit {
        return Err(invalid("compressed input exceeds the size limit"));
    }
    let mut options = DecodeOptions::default();
    options.set_ignore_checksums(false);
    options.set_skip_ancillary_crc_failures(false);
    options.set_ignore_text_chunk(true);
    options.set_ignore_iccp_chunk(true);
    let mut cursor = Cursor::new(bytes);
    let mut decoder = Decoder::new_with_options(&mut cursor, options);
    decoder.set_limits(Limits {
        bytes: 16 * 1024 * 1024,
    });
    let header = decoder.read_header_info().map_err(decoding)?;
    dimensions(header.width as usize, header.height as usize)?;
    if header.color_type == ColorType::Rgb || animated {
        decoder.set_transformations(Transformations::ALPHA | Transformations::EXPAND);
    }
    let mut reader = decoder.read_info().map_err(decoding)?;
    let info = reader.info();
    if info.animation_control.is_some() != animated {
        return Err(invalid(if animated {
            "expected APNG frame controls"
        } else {
            "expected a still image"
        }));
    }
    if let Some(control) = info.animation_control {
        animation_limit(
            info.width as usize,
            info.height as usize,
            control.num_frames as usize,
        )?;
    }
    check_controls(
        bytes,
        info.animation_control.map(|control| control.num_frames),
    )?;
    let value = decode(&mut reader)?;
    reader.finish().map_err(decoding)?;
    drop(reader);
    if cursor.position() != bytes.len() as u64 {
        return Err(invalid("trailing bytes after IEND"));
    }
    Ok(value)
}

pub fn encode(image: &IndexedImage) -> Result<Vec<u8>> {
    encode_indexed(image, 256)
}

pub(crate) fn encode_indexed(image: &IndexedImage, entries: usize) -> Result<Vec<u8>> {
    image.validate()?;
    if !(1..=256).contains(&entries) || image.indices.iter().any(|&i| usize::from(i) >= entries) {
        return Err(invalid("index exceeds the selected palette"));
    }
    let mut output = Vec::new();
    let mut encoder = Encoder::new(&mut output, image.width as u32, image.height as u32);
    encoder.set_color(ColorType::Indexed);
    encoder.set_depth(BitDepth::Eight);
    let palette = image.palette_bgra[..entries * 4].as_chunks::<4>().0;
    encoder.set_palette(
        palette
            .iter()
            .flat_map(|&[b, g, r, _]| [r, g, b])
            .collect::<Vec<_>>(),
    );
    encoder.set_trns(palette.iter().map(|entry| entry[3]).collect::<Vec<_>>());
    let mut writer = encoder.write_header().map_err(encoding)?;
    writer.write_image_data(&image.indices).map_err(encoding)?;
    writer.finish().map_err(encoding)?;
    Ok(output)
}

fn indexed(reader: &mut Reader<&mut Cursor<&[u8]>>) -> Result<(IndexedImage, usize)> {
    let info = reader.info();
    let width = info.width as usize;
    let height = info.height as usize;
    let bits = info.bit_depth as usize;
    let colors = info
        .palette
        .as_deref()
        .ok_or_else(|| invalid("missing indexed palette"))?;
    let alpha = info.trns.as_deref().unwrap_or_default();
    let entries = colors.len() / 3;
    if !(1..=1 << bits).contains(&entries)
        || !colors.len().is_multiple_of(3)
        || alpha.len() > entries
    {
        return Err(invalid("invalid indexed palette or transparency length"));
    }
    let mut palette_bgra = [0, 0, 0, 255].repeat(256);
    for (index, &[r, g, b]) in colors.as_chunks::<3>().0.iter().enumerate() {
        let a = alpha.get(index).copied().unwrap_or(255);
        palette_bgra[index * 4..index * 4 + 4].copy_from_slice(&[b, g, r, a]);
    }
    let line = (width * bits).div_ceil(8);
    let mut packed = vec![0; line * height];
    reader.next_frame(&mut packed).map_err(decoding)?;
    let indices = if bits == 8 {
        packed
    } else {
        let mut plane = Vec::with_capacity(width * height);
        for row in packed.chunks_exact(line) {
            for x in 0..width {
                let bit = x * bits;
                plane.push((row[bit / 8] >> (8 - bits - bit % 8)) & ((1 << bits) - 1));
            }
        }
        plane
    };
    if indices.iter().any(|&index| usize::from(index) >= entries) {
        return Err(invalid("pixel index exceeds PLTE"));
    }
    Ok((
        IndexedImage {
            width,
            height,
            indices,
            palette_bgra,
        },
        entries,
    ))
}

pub fn decode(bytes: &[u8]) -> Result<IndexedImage> {
    read(bytes, MAX_INDEXED_PNG_BYTES, false, |reader| {
        if reader.info().color_type != ColorType::Indexed {
            return Err(invalid("editable image must remain indexed"));
        }
        Ok(indexed(reader)?.0)
    })
}

pub(crate) enum EditImage {
    Indexed {
        image: IndexedImage,
        entries: usize,
    },
    Rgba {
        width: usize,
        height: usize,
        pixels: Vec<[u8; 4]>,
    },
}

pub(crate) fn decode_edit(bytes: &[u8]) -> Result<EditImage> {
    read(bytes, MAX_WORD_PNG_BYTES, false, |reader| {
        if reader.info().color_type == ColorType::Indexed {
            if bytes.len() > MAX_INDEXED_PNG_BYTES {
                return Err(invalid("indexed input exceeds the size limit"));
            }
            let (image, entries) = indexed(reader)?;
            return Ok(EditImage::Indexed { image, entries });
        }
        if reader.output_color_type() != (ColorType::Rgba, BitDepth::Eight) {
            return Err(invalid("expected indexed or 8-bit RGB or RGBA pixels"));
        }
        let width = reader.info().width as usize;
        let height = reader.info().height as usize;
        let mut pixels = vec![[0; 4]; width * height];
        reader
            .next_frame(pixels.as_flattened_mut())
            .map_err(decoding)?;
        Ok(EditImage::Rgba {
            width,
            height,
            pixels,
        })
    })
}

/// Expand a PSX word exactly. Alpha 0 marks zero, 128 marks STP, and 255 marks opaque color.
pub fn word_rgba(word: u16) -> [u8; 4] {
    let mut rgba = crate::codecs::formats::color_rgba(word);
    if word & 0x8000 != 0 {
        rgba[3] = 128;
    }
    rgba
}

/// Invert [`word_rgba`], rejecting colors or alpha values that require rounding.
pub fn rgba_word(rgba: [u8; 4]) -> Result<u16> {
    let mut word = 0u16;
    for (channel, value) in rgba[..3].iter().enumerate() {
        let component = value >> 3;
        if (component << 3) | (component >> 2) != *value {
            return Err(invalid("RGB is not an exact expanded 5-bit value"));
        }
        word |= u16::from(component) << (channel * 5);
    }
    match rgba[3] {
        0 if word == 0 => Ok(0),
        128 => Ok(word | 0x8000),
        255 if word != 0 => Ok(word),
        _ => Err(invalid(
            "use alpha 0 for zero, 128 for STP, or 255 for a nonzero word without STP",
        )),
    }
}

fn rgba_bytes(image: &WordImage) -> Vec<u8> {
    image
        .words
        .iter()
        .flat_map(|&word| word_rgba(word))
        .collect()
}

pub fn encode_words(image: &WordImage) -> Result<Vec<u8>> {
    image.validate()?;
    let mut output = Vec::new();
    let mut encoder = Encoder::new(&mut output, image.width as u32, image.height as u32);
    encoder.set_color(ColorType::Rgba);
    let mut writer = encoder.write_header().map_err(encoding)?;
    writer
        .write_image_data(&rgba_bytes(image))
        .map_err(encoding)?;
    writer.finish().map_err(encoding)?;
    Ok(output)
}

fn word_image(width: usize, height: usize, pixels: &[[u8; 4]]) -> Result<WordImage> {
    let words = pixels
        .iter()
        .enumerate()
        .map(|(position, &rgba)| {
            rgba_word(rgba).map_err(|error| {
                Error::Invalid(format!(
                    "pixel ({}, {}) {error}",
                    position % width,
                    position / width
                ))
            })
        })
        .collect::<Result<Vec<_>>>()?;
    Ok(WordImage {
        width,
        height,
        words,
    })
}

pub fn decode_words(bytes: &[u8]) -> Result<WordImage> {
    read(bytes, MAX_WORD_PNG_BYTES, false, |reader| {
        let info = reader.info();
        if info.bit_depth != BitDepth::Eight || info.color_type != ColorType::Rgba {
            return Err(invalid("color-word image must be 8-bit RGBA"));
        }
        let width = info.width as usize;
        let height = info.height as usize;
        let mut pixels = vec![[0; 4]; width * height];
        reader
            .next_frame(pixels.as_flattened_mut())
            .map_err(decoding)?;
        word_image(width, height, &pixels)
    })
}

#[derive(Debug, PartialEq, Eq)]
pub(crate) struct Apng {
    pub images: Vec<WordImage>,
    pub delays: Vec<[u16; 2]>,
    pub plays: u32,
}

fn animation_limit(width: usize, height: usize, count: usize) -> Result<()> {
    if !(1..=MAX_APNG_FRAMES).contains(&count)
        || dimensions(width, height)? * count > MAX_APNG_PIXELS
    {
        return Err(invalid(
            "APNG frame count or total decoded pixels exceed the limit",
        ));
    }
    Ok(())
}

pub(crate) fn encode_apng(
    images: &[WordImage],
    delays: &[[u16; 2]],
    plays: u32,
) -> Result<Vec<u8>> {
    let first = images.first().ok_or_else(|| invalid("no APNG frames"))?;
    animation_limit(first.width, first.height, images.len())?;
    if delays.len() != images.len() {
        return Err(invalid("APNG requires one delay per frame"));
    }
    let mut output = Vec::new();
    let mut encoder = Encoder::new(&mut output, first.width as u32, first.height as u32);
    encoder.set_color(ColorType::Rgba);
    encoder
        .set_animated(images.len() as u32, plays)
        .map_err(encoding)?;
    encoder.validate_sequence(true);
    let mut writer = encoder.write_header().map_err(encoding)?;
    for (image, &[numerator, denominator]) in images.iter().zip(delays) {
        image.validate()?;
        if image.width != first.width || image.height != first.height {
            return Err(invalid("frames require one APNG canvas"));
        }
        writer
            .set_frame_delay(numerator, denominator)
            .map_err(encoding)?;
        writer
            .write_image_data(&rgba_bytes(image))
            .map_err(encoding)?;
    }
    writer.finish().map_err(encoding)?;
    if output.len() > MAX_APNG_BYTES {
        return Err(invalid("encoded APNG exceeds the compressed input bound"));
    }
    Ok(output)
}

fn over(foreground: [u8; 4], background: [u8; 4]) -> [u8; 4] {
    if foreground[3] == 0 {
        return background;
    }
    if foreground[3] == 255 || background[3] == 0 {
        return foreground;
    }
    let alpha = u32::from(foreground[3]);
    let front = alpha * 255;
    let back = u32::from(background[3]) * (255 - alpha);
    let combined = front + back;
    let mut output = [0; 4];
    for channel in 0..3 {
        let value = u32::from(foreground[channel]) * front + u32::from(background[channel]) * back;
        output[channel] = ((value + combined / 2) / combined) as u8;
    }
    output[3] = ((combined + 127) / 255) as u8;
    output
}

fn composite(
    canvas: &mut [[u8; 4]],
    width: usize,
    pixels: &[[u8; 4]],
    stride: usize,
    control: FrameControl,
) -> Result<WordImage> {
    let height = canvas.len() / width;
    let (x, y) = (control.x_offset as usize, control.y_offset as usize);
    let (w, h) = (control.width as usize, control.height as usize);
    if x.checked_add(w).is_none_or(|end| end > width)
        || y.checked_add(h).is_none_or(|end| end > height)
    {
        return Err(invalid("APNG subframe exceeds canvas"));
    }
    let previous = (control.dispose_op == DisposeOp::Previous).then(|| canvas.to_vec());
    for row in 0..h {
        let start = (row + y) * width + x;
        let input = &pixels[row * stride..row * stride + w];
        let target = &mut canvas[start..start + w];
        match control.blend_op {
            BlendOp::Source => target.copy_from_slice(input),
            BlendOp::Over => {
                for (dest, &src) in target.iter_mut().zip(input) {
                    *dest = over(src, *dest);
                }
            }
        }
    }
    let image = word_image(width, height, canvas)?;
    if let Some(previous) = previous {
        canvas.copy_from_slice(&previous);
    } else if control.dispose_op == DisposeOp::Background {
        for row in y..y + h {
            canvas[row * width + x..row * width + x + w].fill([0; 4]);
        }
    }
    Ok(image)
}

pub(crate) fn decode_apng(bytes: &[u8]) -> Result<Apng> {
    read(bytes, MAX_APNG_BYTES, true, |reader| {
        let info = reader.info();
        let animation = info
            .animation_control
            .ok_or_else(|| invalid("missing APNG control"))?;
        if reader.output_color_type() != (ColorType::Rgba, BitDepth::Eight) {
            return Err(invalid(
                "APNG must decode to 8-bit RGBA without quantization",
            ));
        }
        let width = info.width as usize;
        let height = info.height as usize;
        let interlaced = info.interlaced;
        let count = animation.num_frames as usize;
        let separate_default = info.frame_control.is_none();
        if separate_default && width * height * (count + 1) > MAX_APNG_PIXELS {
            return Err(invalid("default image exceeds the total APNG pixel limit"));
        }
        let mut canvas = vec![[0; 4]; width * height];
        let mut pixels = vec![[0; 4]; width * height];
        let mut images = Vec::with_capacity(count);
        let mut delays = Vec::with_capacity(count);
        if separate_default {
            reader
                .next_frame(pixels.as_flattened_mut())
                .map_err(decoding)?;
        }
        for index in 0..count {
            let output = reader
                .next_frame(pixels.as_flattened_mut())
                .map_err(decoding)?;
            let control = reader
                .info()
                .frame_control
                .ok_or_else(|| invalid("missing APNG frame controls"))?;
            if (output.width, output.height) != (control.width, control.height) {
                return Err(invalid("APNG frame dimensions disagree with controls"));
            }
            let stride = if interlaced {
                width
            } else {
                control.width as usize
            };
            let image = composite(&mut canvas, width, &pixels, stride, control)
                .map_err(|error| invalid(&format!("frame {index} {error}")))?;
            images.push(image);
            delays.push([control.delay_num, control.delay_den]);
        }
        Ok(Apng {
            images,
            delays,
            plays: animation.num_plays,
        })
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    fn indexed() -> IndexedImage {
        let mut palette_bgra = [0, 0, 0, 255].repeat(256);
        palette_bgra[3] = 0;
        palette_bgra[4..12].copy_from_slice(&[0, 0, 255, 128, 0, 0, 255, 128]);
        IndexedImage {
            width: 3,
            height: 1,
            indices: vec![0, 2, 1],
            palette_bgra,
        }
    }

    #[test]
    fn indexed_png_round_trip_keeps_distinct_slots_with_equal_colors() {
        let original = indexed();
        let data = encode(&original).unwrap();
        assert_eq!(decode(&data).unwrap(), original);
        let data = encode_indexed(&original, 3).unwrap();
        let EditImage::Indexed { image, entries } = decode_edit(&data).unwrap() else {
            panic!()
        };
        assert_eq!(entries, 3);
        assert_eq!(image, original);
        assert!(encode_indexed(&original, 2).is_err());
        for (depth, packed) in [(BitDepth::Two, 0x24), (BitDepth::Four, 0x02)] {
            let mut data = Vec::new();
            let mut encoder = Encoder::new(&mut data, 3, 1);
            encoder.set_color(ColorType::Indexed);
            encoder.set_depth(depth);
            encoder.set_palette(vec![0, 0, 0, 255, 0, 0, 255, 0, 0]);
            encoder.set_trns(vec![0, 128, 128]);
            let mut writer = encoder.write_header().unwrap();
            let row = [packed, 0x10];
            writer
                .write_image_data(&row[..if depth == BitDepth::Four { 2 } else { 1 }])
                .unwrap();
            writer.finish().unwrap();
            assert_eq!(decode(&data).unwrap(), original);
        }
    }

    #[test]
    fn exact_word_png_round_trip_preserves_zero_and_every_stp_bit() {
        let original = WordImage {
            width: 256,
            height: 256,
            words: (0..=u16::MAX).collect(),
        };
        let bytes = encode_words(&original).unwrap();
        assert_eq!(decode_words(&bytes).unwrap(), original);
        assert!(decode(&bytes).is_err());
        assert!(decode_words(&bytes[..bytes.len() - 1]).is_err());
        let mut trailing = bytes.clone();
        trailing.push(0);
        assert!(decode_words(&trailing).is_err());
        let mut corrupt = bytes;
        corrupt[32] ^= 1;
        assert!(decode_words(&corrupt).is_err());
    }

    #[test]
    fn decoded_limits_apply_before_allocating_all_frames() {
        for (edge, count) in [(1, 257), (1024, 5), (1025, 1)] {
            let mut bytes = Vec::new();
            let mut encoder = Encoder::new(&mut bytes, edge, edge);
            encoder.set_color(ColorType::Rgba);
            encoder.set_animated(count, 0).unwrap();
            let mut writer = encoder.write_header().unwrap();
            writer
                .write_image_data(&vec![0; (edge * edge * 4) as usize])
                .unwrap();
            writer.finish().unwrap();
            assert!(
                decode_apng(&bytes)
                    .unwrap_err()
                    .to_string()
                    .contains("exceed")
            );
        }
        let mut bytes = Vec::new();
        let mut encoder = Encoder::new(&mut bytes, 1, 1);
        encoder.set_color(ColorType::Rgb);
        let mut writer = encoder.write_header().unwrap();
        writer.write_image_data(&[255, 8, 33]).unwrap();
        writer.finish().unwrap();
        let EditImage::Rgba {
            pixels,
            width,
            height,
        } = decode_edit(&bytes).unwrap()
        else {
            panic!()
        };
        assert_eq!((width, height), (1, 1));
        assert_eq!(pixels, [[255, 8, 33, 255]]);
        assert!(rgba_word([1, 0, 0, 255]).is_err());
        assert!(rgba_word([0, 0, 0, 255]).is_err());
        assert!(rgba_word([255, 0, 0, 0]).is_err());
    }

    #[test]
    fn subframes_restore_previous_clear_background_and_blend_over() {
        let mut data = Vec::new();
        let mut encoder = Encoder::new(&mut data, 2, 1);
        encoder.set_color(ColorType::Rgba);
        encoder.set_animated(4, 1).unwrap();
        let mut writer = encoder.write_header().unwrap();
        writer.set_frame_delay(1, 60).unwrap();
        writer
            .write_image_data(&[255, 0, 0, 255, 0, 0, 0, 0])
            .unwrap();
        writer.set_frame_dimension(1, 1).unwrap();
        writer.set_frame_position(1, 0).unwrap();
        writer.set_dispose_op(DisposeOp::Previous).unwrap();
        writer.set_blend_op(BlendOp::Over).unwrap();
        writer.write_image_data(&[0, 0, 0, 128]).unwrap();
        writer.set_frame_position(0, 0).unwrap();
        writer.set_dispose_op(DisposeOp::Background).unwrap();
        writer.write_image_data(&[0, 0, 0, 0]).unwrap();
        writer.set_frame_position(1, 0).unwrap();
        writer.set_dispose_op(DisposeOp::None).unwrap();
        writer.write_image_data(&[0, 255, 0, 255]).unwrap();
        writer.finish().unwrap();
        let decoded = decode_apng(&data).unwrap();
        assert_eq!(
            decoded
                .images
                .iter()
                .map(|image| image.words.clone())
                .collect::<Vec<_>>(),
            [[31, 0], [31, 0x8000], [31, 0], [0, 0x03e0]]
        );
        assert_eq!(decoded.delays, [[1, 60]; 4]);
        assert_eq!(decoded.plays, 1);
        let full = encode_apng(&decoded.images, &decoded.delays, 1).unwrap();
        assert_eq!(decode_apng(&full).unwrap(), decoded);
        let mut duplicate = full.clone();
        let start = duplicate
            .windows(4)
            .position(|name| name == b"acTL")
            .unwrap()
            - 4;
        duplicate.splice(start..start, full[start..start + 20].iter().copied());
        assert!(decode_apng(&duplicate).is_err());
        assert!(decode_words(&full).is_err());
        assert!(decode_apng(&full[..full.len() - 3]).is_err());
    }
}
