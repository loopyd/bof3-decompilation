//! Native primary DATA backing and independently selected raw CDDA extents.
use crate::{Result, archive::disc::RawTrack};
use std::sync::Arc;

pub struct Extent {
    pub file: Arc<[u8]>,
    pub first_lba: i32,
    pub file_sector: u64,
    pub sectors: u32,
}

pub struct Media {
    data: RawTrack,
    data_cache: Option<[u8; 2352]>,
    audio: Vec<Extent>,
}

pub(crate) enum DataSector {
    Complete([u8; 2352]),
    Retained([u8; 2352]),
}

impl Media {
    pub fn new(data: impl Into<Arc<[u8]>>, audio: Vec<Extent>) -> Result<Self> {
        let data = RawTrack::try_from(data.into())?;
        if audio.len() > 99 {
            return Err("CD media supports at most 99 CDDA extents".into());
        }
        let mut previous_end = 0;
        for extent in &audio {
            let end = i64::from(extent.first_lba) + i64::from(extent.sectors);
            let file_end = extent
                .file_sector
                .checked_add(u64::from(extent.sectors))
                .and_then(|sectors| sectors.checked_mul(2352))
                .ok_or("CD media extent overflow")?;
            if extent.first_lba < previous_end
                || extent.sectors == 0
                || end > i64::from(i32::MAX)
                || file_end > extent.file.len() as u64
            {
                return Err(
                    "CD media requires ordered nonnegative extents within their files".into(),
                );
            }
            previous_end = i32::try_from(end)?;
        }
        Ok(Self {
            data,
            data_cache: None,
            audio,
        })
    }

    pub(crate) fn read_data_sector(&mut self, lba: i32) -> Result<DataSector> {
        let index = usize::try_from(lba)
            .map_err(|_| "CD DATA backing requires a nonnegative global LBA")?;
        if let Some(&bytes) = self.data.sectors().get(index) {
            self.data_cache = Some(bytes);
            return Ok(DataSector::Complete(bytes));
        }
        self.data_cache
            .map(DataSector::Retained)
            .ok_or_else(|| "CD DATA EOF requires a previously defined complete buffer".into())
    }

    pub(crate) fn read_audio_sector(&self, lba: i32) -> Result<[u8; 2352]> {
        let extent = self
            .audio
            .iter()
            .find(|extent| {
                lba >= extent.first_lba
                    && i64::from(lba) < i64::from(extent.first_lba) + i64::from(extent.sectors)
            })
            .ok_or("CD media position has no backing extent")?;
        let sector = extent
            .file_sector
            .checked_add(u64::try_from(lba - extent.first_lba)?)
            .ok_or("CD media extent overflow")?;
        extent
            .file
            .as_chunks::<2352>()
            .0
            .get(usize::try_from(sector)?)
            .copied()
            .ok_or_else(|| "CD audio sector exceeds its backing extent".into())
    }
}
