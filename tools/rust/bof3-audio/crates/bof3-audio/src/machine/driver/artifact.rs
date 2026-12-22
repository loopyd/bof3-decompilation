use crate::{Result, digest::sha256_hex};
use serde::{Deserialize, Serialize};
use std::{borrow::Cow, collections::BTreeMap};

pub const COMMANDS: u32 = 0x1f70_0000;
pub const ROM_BYTES: usize = 512 * 1024;
const ENTRY: u32 = 0xbfc0_0000;
pub(super) const PAYLOAD: usize = 0x1000;
const FOREGROUND_STACK: u32 = 0x801f_ff00;
const FOREGROUND_STACK_START: u32 = 0x801f_0000;

#[derive(Deserialize)]
#[serde(deny_unknown_fields)]
struct Manifest {
    schema: String,
    abi: String,
    image_sha256: String,
    symbols_sha256: String,
}

/// Verified identity and load bounds of the source-built MIPS guest.
#[derive(Clone, Debug, Serialize)]
pub struct Evidence {
    /// Startup report format.
    pub schema: &'static str,
    /// Guest instruction set, byte order and calling convention.
    pub abi: &'static str,
    /// Start of the image and guest call dispatcher.
    pub entry: u32,
    /// First byte after the initialized image.
    pub image_end: u32,
    /// First byte after the low image, mutable state and interrupt stacks.
    pub allocation_end: u32,
    /// SHA-256 of the exact manifest bytes.
    pub manifest_sha256: String,
    /// SHA-256 of the guest binary.
    pub image_sha256: String,
    /// SHA-256 of the defined symbol listing.
    pub symbols_sha256: String,
    /// Length of the initialized image in bytes.
    pub image_bytes: usize,
    /// Initial foreground stack pointer.
    pub foreground_stack: u32,
    /// Initial processor status word.
    pub initial_status: u32,
}

pub struct Image {
    pub(super) bytes: Cow<'static, [u8]>,
    symbols: BTreeMap<String, (u32, char)>,
    evidence: Evidence,
}

#[derive(Clone, Copy)]
pub struct GuestCalls {
    pub reset: u32,
    pub start: u32,
    pub enter: u32,
    pub returned: u32,
    pub end: u32,
    pub arguments: u32,
}

#[derive(Clone, Copy)]
pub struct Audio {
    pub initialize: u32,
    pub layout: u32,
    pub slot_table: u32,
    pub header_capacities: u32,
    pub sequence_capacities: u32,
    pub open_head: u32,
    pub transfer: u32,
    pub completed: u32,
    pub sequence_open: u32,
    pub callbacks: u32,
    pub sequence_handles: u32,
    pub play: u32,
    pub stop: u32,
    pub idle: u32,
    pub key_on: u32,
    pub key_off: u32,
    pub cue_dispatch: u32,
    pub cue_refresh: u32,
    pub auxiliary_end: u32,
    #[cfg(test)]
    pub cue_gate: u32,
    #[cfg(test)]
    pub cue_work: u32,
    #[cfg(test)]
    pub voice_status: u32,
    pub cue_lookup: u32,
    pub tone_read: u32,
    pub loop_start: u32,
    pub infinite_loop: u32,
    pub sequence_end: u32,
}

impl Image {
    pub fn parse(
        bytes: impl Into<Cow<'static, [u8]>>,
        metadata: &str,
        manifest: &str,
    ) -> Result<Self> {
        let bytes = bytes.into();
        let manifest_sha256 = sha256_hex(manifest.as_bytes());
        let manifest: Manifest = serde_json::from_str(manifest)?;
        let image_sha256 = sha256_hex(&bytes);
        let symbols_sha256 = sha256_hex(metadata.as_bytes());
        if manifest.schema != "bof3.audio-driver/v1"
            || manifest.abi != "mips1-le-o32"
            || manifest.image_sha256 != image_sha256
            || manifest.symbols_sha256 != symbols_sha256
        {
            return Err("owned driver: unsupported manifest or mismatched artifact hashes".into());
        }
        let mut symbols = BTreeMap::new();
        for line in metadata.lines().filter(|line| !line.trim().is_empty()) {
            let fields: Vec<_> = line.split_whitespace().collect();
            if fields.len() != 3 || fields[0].len() != 8 || fields[1].len() != 1 {
                return Err("owned driver: expected defined nm address/type/name rows".into());
            }
            let address = u32::from_str_radix(fields[0], 16)?;
            let kind = char::from(fields[1].as_bytes()[0]);
            if symbols
                .insert(fields[2].to_owned(), (address, kind))
                .is_some()
            {
                return Err(format!("owned driver: duplicate symbol {}", fields[2]).into());
            }
        }
        let address = |name: &str| {
            symbols
                .get(name)
                .map(|&(address, _)| address)
                .ok_or_else(|| format!("owned driver: missing symbol {name}"))
        };
        let image = Self {
            evidence: Evidence {
                schema: "bof3.audio-startup/v1",
                abi: "mips1-le-o32",
                entry: address("audio_calls_start")?,
                image_end: address("audio_kernel_image_end")?,
                allocation_end: address("audio_kernel_bss_end")?,
                manifest_sha256,
                image_sha256,
                symbols_sha256,
                image_bytes: bytes.len(),
                foreground_stack: FOREGROUND_STACK,
                initial_status: 0x401,
            },
            bytes,
            symbols,
        };
        image.validate()?;
        Ok(image)
    }

    pub fn evidence(&self) -> &Evidence {
        &self.evidence
    }

    pub fn symbol(&self, name: &str) -> Result<u32> {
        self.symbols
            .get(name)
            .map(|&(address, _)| address)
            .ok_or_else(|| format!("owned driver: missing symbol {name}").into())
    }

    pub fn entry(&self, name: &str) -> Result<u32> {
        let address = self.symbol(name)?;
        let kind = self.symbols[name].1;
        let low = self.symbol("audio_kernel_image")?..self.symbol("audio_entry_vectors")?;
        let scheduler = self.symbol("audio_sequence_scheduler")?
            ..self.symbol("audio_sequence_scheduler_end")?;
        if !matches!(kind, 'T' | 't')
            || address & 3 != 0
            || !(low.contains(&address) || scheduler.contains(&address))
        {
            return Err(
                format!("owned driver: code symbol {name} is outside executable sections").into(),
            );
        }
        Ok(address)
    }

    fn validate(&self) -> Result<()> {
        let base = self.symbol("audio_kernel_image")?;
        let end = self.symbol("audio_kernel_image_end")?;
        let bss = self.symbol("audio_kernel_bss")?;
        let state_end = self.symbol("audio_kernel_state_end")?;
        let init_stack = self.symbol("audio_initialization_stack")?;
        let init_top = self.symbol("audio_initialization_stack_end")?;
        let exception_stack = self.symbol("audio_exception_stack")?;
        let exception_top = self.symbol("audio_exception_stack_end")?;
        let bss_end = self.symbol("audio_kernel_bss_end")?;
        if self.bytes.is_empty()
            || base != 0x8002_0000
            || end.checked_sub(base) != Some(u32::try_from(self.bytes.len())?)
            || !(end <= bss
                && bss < state_end
                && state_end.checked_add(7).map(|v| v & !7) == Some(init_stack))
            || init_top.checked_sub(init_stack) != Some(1024)
            || init_top != exception_stack
            || exception_top.checked_sub(exception_stack) != Some(4096)
            || exception_top != bss_end
            || bss_end > 0x8005_0000
            || state_end & 3 != 0
            || [bss, init_stack, init_top, exception_top]
                .iter()
                .any(|v| v & 7 != 0)
        {
            return Err("owned driver: image and allocation metadata is inconsistent".into());
        }
        self.validate_reset()?;
        let transfer = self.symbol("audio_staging_transfer")?;
        let transfer_end = self.symbol("audio_staging_transfer_end")?;
        if transfer & 63 != 0
            || transfer < bss
            || transfer_end.checked_sub(transfer) != Some(2048)
            || transfer_end > state_end
        {
            return Err("owned driver: sample staging allocation is inconsistent".into());
        }
        let scheduler = self.symbol("audio_sequence_scheduler")?;
        let scheduler_end = self.symbol("audio_sequence_scheduler_end")?;
        let load = self.symbol("audio_sequence_scheduler_load")?;
        let load_end = self.symbol("audio_sequence_scheduler_load_end")?;
        if scheduler != 0x8016_c548
            || scheduler_end != 0x8016_c7bc
            || load & 3 != 0
            || load < base
            || load_end.checked_sub(load) != Some(628)
            || load_end != end
            || bss_end > scheduler
        {
            return Err("owned driver: scheduler metadata is inconsistent".into());
        }
        if bss_end > FOREGROUND_STACK_START
            || scheduler_end > FOREGROUND_STACK_START
            || self.symbol("audio_exception_global_pointer")? != 0
            || self.symbol("audio_foreground_stack")? != FOREGROUND_STACK
            || self.symbol("audio_initial_status")? != self.evidence.initial_status
        {
            return Err(
                "owned driver: foreground stack, status or exception GP conflicts with startup policy"
                    .into(),
            );
        }
        for (name, bytes) in [
            ("audio_counter_flags", 16),
            ("audio_exception_hook_pointer", 4),
            ("audio_exception_stack_pointer", 4),
            ("audio_exception_default_hook", 48),
            ("audio_entry_vectors", 48),
            ("audio_exception_vector", 16),
            ("audio_a0_services", 0x73 * 4),
            ("audio_b0_services", 0x5c * 4),
            ("audio_c0_services", 0x0b * 4),
        ] {
            let address = self.symbol(name)?;
            if address & 3 != 0
                || address < base
                || address.checked_add(bytes).is_none_or(|a| a > end)
            {
                return Err(
                    format!("owned driver: data symbol {name} is outside its image").into(),
                );
            }
        }
        if self
            .symbol("audio_entry_vectors_end")?
            .checked_sub(self.symbol("audio_entry_vectors")?)
            != Some(48)
        {
            return Err("owned driver: vector metadata is inconsistent".into());
        }
        if self
            .symbol("audio_exception_vector_end")?
            .checked_sub(self.symbol("audio_exception_vector")?)
            != Some(16)
        {
            return Err("owned driver: exception vector metadata is inconsistent".into());
        }
        self.entry("audio_a0_dispatch")?;
        self.entry("audio_b0_dispatch")?;
        self.entry("audio_c0_dispatch")?;
        self.entry("audio_driver_start")?;
        self.calls()?;
        self.audio()?;
        for entry in [
            "audio_staging_copy",
            "audio_cd_initialize",
            "audio_event_free",
            "audio_exception_priority",
            "audio_exception_node",
            "audio_exception_verifier",
            "audio_exception_handler",
            "audio_exception_hook",
            "audio_syscall_handler",
            "audio_exception_return_rfe",
            "audio_exception_reset",
            "audio_sequence_note_to_pitch",
            "audio_cd_command_core",
            "audio_cd_spu_initialize",
            "audio_vsync",
            "audio_xa_tick",
            "audio_xa_start",
        ] {
            self.entry(entry)?;
        }
        for state in 0..9 {
            self.entry(&format!("audio_xa_state_{state}"))?;
        }
        for (name, bytes) in [
            ("audio_pad_auto_ack", 4),
            ("audio_cue_dispatch_prefix", 32),
            ("audio_cue_work", 264),
            ("audio_sequence_voice_globals", 1616),
            ("audio_music_cue_table", 662),
            ("audio_xa_disc_lbas", 12),
            ("audio_xa_handlers", 36),
            ("audio_xa_file_lbas", 12),
            ("audio_xa_state", 4),
            ("audio_xa_file_slots", 12),
            ("audio_xa_table_pointers", 12),
            ("audio_spu_pitch_table", 386),
            ("audio_sequence_pitch_adjacent_data", 86),
            ("audio_sequence_pitch_table", 386),
            ("audio_sequence_selected_tone_block", 1),
            ("audio_sequence_allocation_mask", 24),
            ("audio_sequence_selected_tones", 4),
        ] {
            self.data(name, bytes)?;
        }
        for (name, bytes) in [("scene", 30), ("magic", 1792), ("voice", 20)] {
            let table = format!("audio_xa_{name}_table");
            let start = self.data(&table, bytes)?;
            if self.symbol(&format!("{table}_end"))?.checked_sub(start) != Some(bytes) {
                return Err(format!("owned driver: invalid {name} XA table extent").into());
            }
        }
        for (slot, entry) in self.vector_bindings()? {
            let at = (slot - base) as usize;
            if u32::from_le_bytes(self.bytes[at..at + 4].try_into()?) != entry {
                return Err("owned driver: vector service binding differs from its entry".into());
            }
        }
        Ok(())
    }

    pub(super) fn vector_bindings(&self) -> Result<[(u32, u32); 18]> {
        let a0 = self.symbol("audio_a0_services")?;
        let b0 = self.symbol("audio_b0_services")?;
        let c0 = self.symbol("audio_c0_services")?;
        Ok([
            (a0 + 0x13 * 4, self.entry("audio_kernel_setjmp")?),
            (a0 + 0x3f * 4, self.entry("audio_diagnostic_printf")?),
            (a0 + 0x72 * 4, self.entry("audio_cd_remove")?),
            (b0 + 0x07 * 4, self.entry("audio_event_deliver")?),
            (b0 + 0x08 * 4, self.entry("audio_event_open")?),
            (b0 + 0x09 * 4, self.entry("audio_event_close")?),
            (b0 + 0x0a * 4, self.entry("audio_event_wait")?),
            (b0 + 0x0b * 4, self.entry("audio_event_test")?),
            (b0 + 0x0c * 4, self.entry("audio_event_enable")?),
            (b0 + 0x0d * 4, self.entry("audio_event_disable")?),
            (b0 + 0x17 * 4, self.entry("audio_exception_return")?),
            (b0 + 0x18 * 4, self.entry("audio_exception_reset")?),
            (b0 + 0x19 * 4, self.entry("audio_kernel_hook_entry")?),
            (b0 + 0x20 * 4, self.entry("audio_event_undeliver")?),
            (b0 + 0x3f * 4, self.entry("audio_diagnostic_puts")?),
            (b0 + 0x5b * 4, self.entry("audio_kernel_clear_pad")?),
            (c0 + 0x03 * 4, self.entry("audio_kernel_dequeue")?),
            (c0 + 0x0a * 4, self.entry("audio_kernel_clear_counter")?),
        ])
    }

    pub fn calls(&self) -> Result<GuestCalls> {
        let calls = GuestCalls {
            reset: ENTRY,
            start: self.entry("audio_calls_start")?,
            enter: self.entry("audio_call_enter")?,
            returned: self.entry("audio_call_return")?,
            end: self.symbol("audio_calls_end")?,
            arguments: self.symbol("audio_call_arguments")?,
        };
        if calls.start != self.symbol("audio_kernel_image")?
            || calls.arguments != COMMANDS
            || calls.enter != calls.start + 16
            || calls.enter >= calls.returned
            || calls.returned.checked_add(8) != Some(calls.end)
            || calls.end > self.entry("audio_driver_start")?
        {
            return Err("owned driver: call dispatcher metadata is inconsistent".into());
        }
        Ok(calls)
    }

    pub fn data(&self, name: &str, bytes: u32) -> Result<u32> {
        let address = self.symbol(name)?;
        let end = self.symbol("audio_kernel_bss_end")?;
        if address < self.symbol("audio_kernel_image")?
            || address.checked_add(bytes).is_none_or(|limit| limit > end)
        {
            return Err(format!("owned driver: audio data {name} exceeds its allocation").into());
        }
        Ok(address)
    }

    pub fn audio(&self) -> Result<Audio> {
        Ok(Audio {
            initialize: self.entry("audio_sound_initialize")?,
            layout: self.entry("audio_loader_initialize_layout")?,
            slot_table: self.data("audio_loader_slots", 140)?,
            header_capacities: self.data("audio_loader_header_capacities", 84)?,
            sequence_capacities: self.data("audio_loader_sequence_capacities", 84)?,
            open_head: self.entry("audio_bank_open_head_sticky")?,
            transfer: self.entry("audio_bank_transfer_partial")?,
            completed: self.entry("audio_bank_transfer_completed")?,
            sequence_open: self.entry("audio_sequence_open")?,
            callbacks: self.entry("audio_music_start_callbacks")?,
            sequence_handles: self.data("audio_sequence_handles", 8)?,
            play: self.entry("audio_sequence_play")?,
            stop: self.entry("audio_sequence_stop_record")?,
            idle: self.entry("audio_video_get_mode")?,
            key_on: self.entry("audio_effects_key_on")?,
            key_off: self.entry("audio_effects_key_off")?,
            cue_dispatch: self.entry("audio_cue_dispatch")?,
            cue_refresh: self.entry("audio_effects_refresh_status")?,
            auxiliary_end: self.data("audio_sound_gains", 12)?,
            #[cfg(test)]
            cue_gate: self.data("audio_cue_dispatch_prefix", 32)? + 2,
            #[cfg(test)]
            cue_work: self.data("audio_cue_work", 264)?,
            #[cfg(test)]
            voice_status: self.data("audio_sequence_voice_globals", 1616)? + 0x5f0,
            cue_lookup: self.data("audio_cue_lookup", 256)?,
            tone_read: self.entry("audio_effects_tone_read")?,
            loop_start: self.entry("audio_sequence_loop_start_store")?,
            infinite_loop: self.entry("audio_sequence_infinite_loop_store")?,
            sequence_end: self.entry("audio_sequence_end_event")?,
        })
    }

    fn validate_reset(&self) -> Result<()> {
        let start = self.entry("audio_reset_start")?;
        let end = self.symbol("audio_reset_end")?;
        if self.symbol("audio_reset_payload")? != ENTRY + PAYLOAD as u32
            || end & 3 != 0
            || end
                .checked_sub(start)
                .is_none_or(|n| n == 0 || n > PAYLOAD as u32)
            || end > self.symbol("audio_sequence_scheduler_load")?
            || self.bytes.len() & 3 != 0
            || self.bytes.len() > ROM_BYTES - PAYLOAD
        {
            return Err("owned driver: reset ROM layout is inconsistent".into());
        }
        Ok(())
    }
}
