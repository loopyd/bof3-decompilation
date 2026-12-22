use super::Identity;
use crate::{
    Result,
    bank::Tone,
    catalog::model::Layout,
    codec::adpcm,
    digest::sha256_hex,
    machine::audio::{bank, cues},
    soundfont::{PORTABLE_SAMPLE_FRAMES, Sample},
};
use emi_ex_v2::image::ArchiveImage;
use serde::Serialize;

const DRG04_CUE: u16 = 0x0305;
const DRG04_SLOT: u32 = (DRG04_CUE >> 8) as u32;

pub(super) struct Media<'a> {
    pub image: &'a ArchiveImage,
    pub layouts: &'a [Layout],
}

#[derive(Clone, Debug, Serialize)]
pub struct DmaEnd {
    model: &'static str,
    cue: u16,
    voice: u8,
    layout: u8,
    archive_offset: usize,
    pub spu_address: u32,
    padding_bytes: usize,
    padding_sha256: String,
    pub pcm_frames: usize,
    pub sf2_frames: usize,
}

impl Media<'_> {
    pub(super) fn decode_end(
        &self,
        identity: &Identity,
        program: u8,
        tone: &Tone,
        rate: u32,
    ) -> Result<(DmaEnd, Sample)> {
        if (program, tone.index, tone.sample_reference) != (2, 0, 3)
            || (
                identity.header_entry,
                identity.body_entry,
                identity.game_bank_id,
            ) != (0, 2, DRG04_SLOT)
        {
            return Err("no verified DMA end for this selector".into());
        }
        let plan = bank::plan_with_layout(
            self.image,
            &bank::Options {
                header_entry: identity.header_entry,
                body_entry: identity.body_entry,
                sequence_entry: None,
                layout: Some(1),
            },
            |selector| {
                self.layouts
                    .iter()
                    .find(|layout| layout.selector == selector)
                    .cloned()
                    .ok_or_else(|| "US layout missing".into())
            },
        )?;
        let voice = self.verify_cue(&plan, program, tone)?;
        let body_bytes = plan.identity.body_bytes;
        let spu_address = plan
            .identity
            .slot
            .spu_base
            .checked_add(u32::try_from(body_bytes)?)
            .ok_or("SPU address overflow")?;
        let table = crate::bank::sample_table_offset(plan.bank.declared_programs);
        let unused = table + 2 * usize::try_from(tone.sample_reference)?;
        if plan.bank.declared_samples != 2
            || plan.bank.body_prefix_bytes != 0
            || plan.header.get(unused..unused + 2) != Some(&[0, 0])
            || spu_address != 0x5ee10
        {
            return Err("unverified terminal VAB address table".into());
        }
        let archive_offset = self.image.entries()[identity.body_entry].offset as usize + body_bytes;
        let padding = &plan.transfer[body_bytes..];
        if padding.len() != 32
            || self.image.entries().iter().any(|entry| {
                (archive_offset..archive_offset + padding.len()).contains(&(entry.offset as usize))
            })
        {
            return Err("expected 32 bytes of preserved final DMA padding".into());
        }
        let (block, rest) = padding
            .split_first_chunk::<{ adpcm::BLOCK_BYTES }>()
            .ok_or("truncated DMA end block")?;
        if rest != block {
            return Err("unverified final DMA padding".into());
        }
        let mut pcm = adpcm::redux_dma_end(block)?;
        let pcm_frames = pcm.len();
        pcm.resize(PORTABLE_SAMPLE_FRAMES, 0);
        let end = DmaEnd {
            model: "pcsx-redux-dma-end",
            cue: DRG04_CUE,
            voice,
            layout: plan.identity.layout,
            archive_offset,
            spu_address,
            padding_bytes: padding.len(),
            padding_sha256: sha256_hex(padding),
            pcm_frames,
            sf2_frames: pcm.len(),
        };
        let sample = Sample {
            name: "BOF3 DMA end".into(),
            pcm,
            rate,
            root_key: 60,
            correction_cents: 0,
            loop_range: None,
        };
        Ok((end, sample))
    }

    fn verify_cue(&self, plan: &bank::Plan<'_>, program: u8, tone: &Tone) -> Result<u8> {
        let entries = self.image.entries();
        if entries[1].file_type != 8 || entries[..3].iter().any(|e| e.ram_ptr != DRG04_SLOT) {
            return Err("DRG04 cue table and samples require the same load slot".into());
        }
        let (records, remainder) = self.image.entry(1)?.as_chunks::<4>();
        let row = usize::from(DRG04_CUE & 0xff);
        if !remainder.is_empty() || records.len() != row + 1 {
            return Err("unverified DRG04 cue table size".into());
        }
        let (cue, owner) = cues::local_cue(&records[row], &plan.bank)?;
        if owner.program != program || cue.first_tone != tone.index || cue.first_voice != 18 {
            return Err("DRG04 cue does not select the verified voice and tone".into());
        }
        Ok(cue.first_voice)
    }
}
