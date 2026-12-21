use crate::{
    Error, Result,
    codecs::png::{self, EditImage, IndexedImage, WordImage},
};

#[derive(Debug, PartialEq, Eq)]
pub(super) enum Pixels {
    Direct(WordImage),
    Indexed { image: IndexedImage, entries: usize },
}

impl Pixels {
    pub fn indexed(width: usize, height: usize, indices: Vec<u8>, palette: &[u16]) -> Result<Self> {
        let mut palette_bgra = vec![0; 1024];
        for (&word, slot) in palette.iter().zip(palette_bgra.as_chunks_mut::<4>().0) {
            let [r, g, b, a] = png::word_rgba(word);
            *slot = [b, g, r, a];
        }
        let image = IndexedImage {
            width,
            height,
            indices,
            palette_bgra,
        };
        Self::with_entries(image, palette.len())
    }

    pub fn indices(width: usize, height: usize, indices: Vec<u8>) -> Result<Self> {
        Self::with_entries(IndexedImage::diagnostic(width, height, indices), 256)
    }

    fn with_entries(image: IndexedImage, entries: usize) -> Result<Self> {
        image.validate()?;
        if !(1..=256).contains(&entries) || image.indices.iter().any(|&i| usize::from(i) >= entries)
        {
            return Err(Error::Invalid(
                "selected palette does not cover every image index".into(),
            ));
        }
        Ok(Self::Indexed { image, entries })
    }

    pub fn dimensions(&self) -> (usize, usize) {
        match self {
            Self::Direct(im) => (im.width, im.height),
            Self::Indexed { image, .. } => (image.width, image.height),
        }
    }

    pub fn encode(&self) -> Result<Vec<u8>> {
        match self {
            Self::Direct(image) => png::encode_words(image),
            Self::Indexed { image, entries } => png::encode_indexed(image, *entries),
        }
    }

    pub fn edited(&self, bytes: &[u8]) -> Result<Self> {
        let Self::Indexed {
            image: original,
            entries: count,
        } = self
        else {
            let image = png::decode_words(bytes)?;
            self.check_size(image.width, image.height)?;
            return Ok(Self::Direct(image));
        };
        let palette = &original.palette_bgra.as_chunks::<4>().0[..*count];
        let indices = match png::decode_edit(bytes)? {
            EditImage::Indexed { image, entries } => {
                self.check_size(image.width, image.height)?;
                let n = palette.len() * 4;
                if entries >= palette.len() && image.palette_bgra[..n] == original.palette_bgra[..n]
                {
                    image.indices
                } else {
                    let rgba = image.indices.iter().map(|i| {
                        let offset = 4 * usize::from(*i);
                        let p = &image.palette_bgra[offset..offset + 4];
                        [p[2], p[1], p[0], p[3]]
                    });
                    remap(original, palette, rgba)?
                }
            }
            EditImage::Rgba {
                width,
                height,
                pixels,
            } => {
                self.check_size(width, height)?;
                remap(original, palette, pixels.into_iter())?
            }
        };
        Self::with_entries(
            IndexedImage {
                width: original.width,
                height: original.height,
                indices,
                palette_bgra: original.palette_bgra.clone(),
            },
            *count,
        )
    }

    fn check_size(&self, width: usize, height: usize) -> Result<()> {
        if self.dimensions() != (width, height) {
            return Err(Error::Invalid(format!(
                "image dimensions changed to {width}x{height}"
            )));
        }
        Ok(())
    }
}

fn remap(
    original: &IndexedImage,
    palette: &[[u8; 4]],
    colors: impl Iterator<Item = [u8; 4]>,
) -> Result<Vec<u8>> {
    original
        .indices
        .iter()
        .zip(colors)
        .enumerate()
        .map(|(pos, (&old, [r, g, b, a]))| {
            let bgra = [b, g, r, a];
            if palette[usize::from(old)] == bgra {
                return Ok(old);
            }
            let mut slots = palette
                .iter()
                .enumerate()
                .filter(|(_, entry)| **entry == bgra);
            let Some((slot, _)) = slots.next() else {
                return Err(Error::Invalid(format!(
                    "pixel {pos} is absent from the exact source palette"
                )));
            };
            if slots.next().is_some() {
                return Err(Error::Invalid(format!(
                    "pixel {pos} has ambiguous source indices, use the original indexed palette"
                )));
            }
            Ok(slot as u8)
        })
        .collect()
}
