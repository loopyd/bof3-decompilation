use super::{Image, ROM_BYTES, artifact::PAYLOAD};
use crate::Result;

impl Image {
    /// Build the same immutable owned ROM used by cold production startup.
    /// Native references can execute it from reset without a retail BIOS,
    /// executable handoff, imported RAM or capture-time guest writes.
    pub fn reset_rom(&self) -> Result<Vec<u8>> {
        let base = self.symbol("audio_kernel_image")?;
        let start = (self.symbol("audio_reset_start")? - base) as usize;
        let end = (self.symbol("audio_reset_end")? - base) as usize;
        let mut rom = vec![0; ROM_BYTES];
        rom[..end - start].copy_from_slice(&self.bytes[start..end]);
        rom[PAYLOAD..PAYLOAD + self.bytes.len()].copy_from_slice(&self.bytes);
        Ok(rom)
    }
}
