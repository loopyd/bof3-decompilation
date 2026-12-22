//! Explicit original EXE/BIOS development execution. Production callers use driver::Image.
use crate::machine::audio::bank;
#[cfg(any(test, feature = "reference"))]
use crate::machine::boot;
#[cfg(any(test, feature = "reference"))]
use crate::machine::driver::Audio;
#[cfg(any(test, feature = "reference"))]
use crate::machine::execution::Execution;
use crate::machine::image::executable::Executable;
#[cfg(any(test, feature = "reference"))]
use crate::machine::image::firmware::Image;
use crate::machine::image::profile::Profile;
#[cfg(any(test, feature = "reference"))]
use crate::machine::spu::reverb;
#[cfg(any(test, feature = "reference"))]
use crate::machine::spu::sample;
#[cfg(any(test, feature = "reference"))]
use crate::machine::spu::voice::envelope;
#[cfg(any(test, feature = "reference"))]
use crate::machine::spu::voice::ports::DisableModel;
pub mod mapping;
#[cfg(any(test, feature = "reference"))]
pub mod tuning;
use crate::Result;
use emi_ex_v2::image::ArchiveImage;

#[cfg(any(test, feature = "reference"))]
pub const KEY_ON: u32 = 0x8016e400;
#[cfg(any(test, feature = "reference"))]
pub const DISPATCH: u32 = 0x8015df18;
#[cfg(any(test, feature = "reference"))]
pub const REFRESH: u32 = 0x8015d044;

#[cfg(any(test, feature = "reference"))]
fn audio(executable: &Executable) -> Result<Audio> {
    let profile = Profile::identify(executable)?;
    Ok(Audio {
        initialize: profile.sound_initialize,
        layout: 0x80161808,
        slot_table: 0x8014677c,
        header_capacities: 0x8018239c,
        sequence_capacities: 0x801823f0,
        open_head: 0x80173c50,
        transfer: 0x80174354,
        completed: 0x80174598,
        sequence_open: 0x8016b38c,
        callbacks: 0x8015ce70,
        sequence_handles: 0x80190308,
        play: 0x8016b9cc,
        stop: 0x8016d534,
        idle: 0x801753dc,
        key_on: KEY_ON,
        key_off: 0x8016e794,
        cue_dispatch: DISPATCH,
        cue_refresh: 0x8015d044,
        auxiliary_end: 0x80148a04,
        cue_gate: 0x8018232a,
        cue_work: 0x8018b308,
        voice_status: 0x8018e140,
        cue_lookup: 0x801821e0,
        tone_read: 0x8016e5dc,
        loop_start: 0x8016a308,
        infinite_loop: 0x8016a374,
        sequence_end: 0x8016cf1c,
    })
}

pub fn plan_bank<'a>(
    executable: &Executable,
    archive: &'a ArchiveImage,
    options: &bank::Options,
) -> Result<bank::Plan<'a>> {
    Profile::identify(executable)?;
    bank::plan_with_layout(archive, options, |selector| {
        mapping::initialize_layout(executable, selector)
    })
}

#[cfg(any(test, feature = "reference"))]
pub fn prepare_bank(
    executable: &Executable,
    firmware: Image,
    archive: &ArchiveImage,
    options: &bank::Options,
    observer: &mut impl FnMut(bank::Stage, &Execution) -> Result<()>,
) -> Result<bank::Prepared<boot::Evidence>> {
    prepare_bank_output(executable, firmware, archive, options, false, observer)
}

#[cfg(any(test, feature = "reference"))]
fn prepare_bank_output(
    executable: &Executable,
    firmware: Image,
    archive: &ArchiveImage,
    options: &bank::Options,
    continuous_output: bool,
    observer: &mut impl FnMut(bank::Stage, &Execution) -> Result<()>,
) -> Result<bank::Prepared<boot::Evidence>> {
    let audio = audio(executable)?;
    let plan = plan_bank(executable, archive, options)?;
    let machine = boot::load_us(firmware, executable, 3_000_000)?;
    let mut execution = Execution::new(machine.cpu, machine.bus);
    execution.bus.configure_spu_voices(
        sample::Model::EmulatorReference,
        envelope::Model::EmulatorReference,
    )?;
    execution.bus.configure_spu_key_on_delay(6)?;
    execution
        .bus
        .configure_spu_native_output(crate::machine::spu::mixer::NativeSettings {
            volume: 3,
            mono: false,
            muted: false,
        })?;
    execution
        .bus
        .configure_spu_disable(DisableModel::EmulatorReference)?;
    execution
        .bus
        .configure_spu_reverb(reverb::Model::EmulatorReference)?;
    if continuous_output {
        execution.bus.configure_spu_ram_control(
            crate::machine::spu::transfer::RamControlModel::EmulatorReference,
        )?;
        execution.enable_output(
            crate::machine::clock::Model::PcsxReduxNtsc,
            crate::machine::clock::Collection::Discard,
        )?;
    }
    bank::load(
        execution,
        machine.evidence,
        Vec::new(),
        audio,
        plan,
        bank::Staging::Direct,
        observer,
    )
}

#[cfg(any(test, feature = "reference"))]
pub fn prepare_music(
    executable: &Executable,
    firmware: Image,
    archive: &ArchiveImage,
    layout: Option<u8>,
    sequence: usize,
) -> Result<crate::machine::audio::music::Prepared<boot::Evidence>> {
    prepare_music_observed(
        executable,
        firmware,
        archive,
        layout,
        sequence,
        &mut |_, _| Ok(()),
    )
}

#[cfg(any(test, feature = "reference"))]
pub fn prepare_music_observed(
    executable: &Executable,
    firmware: Image,
    archive: &ArchiveImage,
    layout: Option<u8>,
    sequence: usize,
    observer: &mut impl FnMut(bank::Stage, &Execution) -> Result<()>,
) -> Result<crate::machine::audio::music::Prepared<boot::Evidence>> {
    Profile::identify(executable)?;
    crate::machine::audio::music::prepare_with(
        archive,
        layout,
        sequence,
        observer,
        |options, observer| prepare_bank(executable, firmware, archive, options, observer),
    )
}

#[cfg(test)]
pub fn progress_instructions() -> crate::machine::audio::progress::Instructions {
    crate::machine::audio::progress::Instructions {
        loop_start: 0x8016a308,
        infinite_loop: 0x8016a374,
        end: 0x8016cf1c,
    }
}

#[cfg(test)]
pub fn render_music(
    executable: &Executable,
    firmware: Image,
    archive: &ArchiveImage,
    options: &crate::render::psx::Options,
) -> Result<crate::render::psx::Rendered<boot::Evidence>> {
    options.validate()?;
    let runtime = crate::machine::audio::music::prepare_with(
        archive,
        options.layout,
        options.sequence,
        &mut |_, _| Ok(()),
        |options, observer| {
            prepare_bank_output(executable, firmware, archive, options, true, observer)
        },
    )?;
    crate::render::psx::render_prepared(
        runtime,
        options,
        "original_us_runtime",
        vec![
            "Development original EXE/BIOS execution with host-fed archive buffers and explicit functional clocks.",
            "Functional output advances from before sound initialization; retained PCM begins before play without resetting device phase. Independent PCM/native timing acceptance remains separate.",
        ],
    )
}

#[cfg(test)]
mod tests;
