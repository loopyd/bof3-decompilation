//! Validated owned guest image and cold service startup.
mod artifact;
mod reset;
#[cfg(test)]
mod tests;

use crate::Result;
use crate::machine::bus::Bus;
use crate::machine::bus::Ram;
use crate::machine::bus::Width;
use crate::machine::cd::drive::Drive;
use crate::machine::cd::host;
use crate::machine::cd::media::Media;
use crate::machine::cpu::Cpu;
use crate::machine::execution::Call;
use crate::machine::execution::Execution;
use crate::machine::image::executable::ram_offset;
use crate::machine::image::firmware;
use crate::machine::interconnect::DeviceProgress;
use crate::machine::interconnect::Interconnect;
use crate::machine::kernel::Bootstrap;
use crate::machine::kernel::Kernel;
use crate::machine::kernel::event::Controls;
use crate::machine::kernel::event::calls::Service;
use crate::machine::kernel::exception::calls::Dispatch;
use crate::machine::kernel::exception::calls::Environment;
use crate::machine::kernel::exception::calls::MissingHook;
use crate::machine::spu::reverb;
use crate::machine::spu::sample;
use crate::machine::spu::voice::envelope;
use crate::machine::spu::voice::ports::DisableModel;
pub(crate) use artifact::{Audio, GuestCalls, Image};
pub use artifact::{COMMANDS, Evidence, ROM_BYTES};

const EXCEPTION_VECTOR: u32 = 0x8000_0080;

pub struct Started {
    pub execution: Execution,
    pub initialization: Call,
    pub evidence: Evidence,
}

pub struct CdStarted {
    pub services: Started,
    pub initialization: Call,
}

impl Image {
    pub(crate) fn embedded() -> Result<Self> {
        Self::parse(
            include_bytes!(concat!(env!("OUT_DIR"), "/kernel.bin")).as_slice(),
            include_str!(concat!(env!("OUT_DIR"), "/kernel.sym")),
            include_str!(concat!(env!("OUT_DIR"), "/kernel.json")),
        )
    }

    pub(crate) fn ram(&self) -> Result<Ram> {
        let mut ram = Ram::default();
        let base = self.symbol("audio_kernel_image")?;
        for (offset, &byte) in self.bytes.iter().enumerate() {
            ram.write(base + offset as u32, Width::Byte, u32::from(byte))?;
        }
        Ok(ram)
    }

    /// Start owned services and execute the full CD initializer with a caller's
    /// paused drive. Attach media, then configure devices and audio scheduling
    /// before the first startup instruction. XA cue bindings are caller inputs.
    pub fn start_cd(
        &self,
        drive: Drive,
        media: Option<Media>,
        configure: &mut impl FnMut(&mut Execution) -> Result<()>,
        observer: &mut impl FnMut(&Execution) -> Result<()>,
    ) -> Result<CdStarted> {
        let initialize = self.entry("audio_cd_initialize")?;
        let mut context = Some((drive, media));
        let mut services = self.start_scheduled(
            &mut |execution| {
                let (drive, media) = context
                    .take()
                    .ok_or("owned driver: CD context is already attached")?;
                execution
                    .bus
                    .configure_cd_host_reset(host::Model::EmulatorReference)?;
                execution
                    .bus
                    .configure_cd_controller(drive, execution.clock.ticks())?;
                if let Some(media) = media {
                    execution.bus.configure_cd_media(media)?;
                }
                configure(execution)
            },
            observer,
            &mut |_, progress| progress.require_ready(),
        )?;
        let execution = &mut services.execution;
        let initialization =
            execution.call_observed(initialize, [1, 0, 0, 0], 3_000_000, observer)?;
        if initialization.result != 1 {
            return Err("owned driver: CD initialization did not succeed".into());
        }
        Ok(CdStarted {
            services,
            initialization,
        })
    }

    /// Execute the owned ROM from CPU reset and zeroed RAM. Guest instructions
    /// load the image and select stacks, GP and status. Audio initialization
    /// remains a subsequent call.
    #[cfg(feature = "reference")]
    pub fn start(&self, observer: &mut impl FnMut(&Execution) -> Result<()>) -> Result<Started> {
        self.start_scheduled(&mut |_| Ok(()), observer, &mut |_, progress| {
            progress.require_ready()
        })
    }

    /// Configure owned devices before the first startup instruction. The supplied
    /// scheduler runs after every advanced startup transition, including Ready,
    /// without resetting startup or CPU state. Errors retain advanced state.
    pub fn start_scheduled(
        &self,
        configure: &mut impl FnMut(&mut Execution) -> Result<()>,
        observer: &mut impl FnMut(&Execution) -> Result<()>,
        schedule: &mut impl FnMut(&mut Execution, DeviceProgress) -> Result<()>,
    ) -> Result<Started> {
        let mut bus = Interconnect::from_ram(Ram::default());
        bus.attach_firmware(firmware::Image::from_bytes(self.reset_rom()?)?)?;
        bus.configure_gpu_status()?;
        let base = self.symbol("audio_kernel_image")?;
        let mut kernel = Kernel::default();
        bus.configure_diagnostic_output(64 * 1024)?;
        kernel.configure_counter_flags(self.symbol("audio_counter_flags")?)?;
        kernel.configure_cd_removal(self.entry("audio_cd_remove")?)?;
        kernel.configure_event_delivery(Service {
            entry: self.entry("audio_event_deliver")?,
            scan: self.entry("audio_event_loop")?,
            mode: self.entry("audio_event_mode")?,
            callback: self.entry("audio_event_callback")?,
            return_jump: self.entry("audio_event_return")?,
        })?;
        kernel.configure_event_wait(self.entry("audio_event_wait")?)?;
        kernel.configure_event_controls(Controls {
            free: self.entry("audio_event_free")?,
            open: self.entry("audio_event_open")?,
            close: self.entry("audio_event_close")?,
            test: self.entry("audio_event_test")?,
            enable: self.entry("audio_event_enable")?,
            disable: self.entry("audio_event_disable")?,
            undeliver: self.entry("audio_event_undeliver")?,
        })?;
        kernel.configure_exception_dispatch(Dispatch {
            entry: EXCEPTION_VECTOR,
            priority: self.entry("audio_exception_priority")?,
            node: self.entry("audio_exception_node")?,
            verifier: self.entry("audio_exception_verifier")?,
            handler: self.entry("audio_exception_handler")?,
            exit: self.entry("audio_exception_hook")?,
            stack_pointer: self.symbol("audio_exception_stack_pointer")?,
        })?;
        kernel.configure_syscall_verifier(self.entry("audio_syscall_handler")?)?;
        kernel.configure_exception_hook(
            self.entry("audio_exception_hook")?,
            self.symbol("audio_exception_hook_pointer")?,
        )?;
        kernel.configure_exception_return(
            self.entry("audio_exception_return")?,
            self.entry("audio_exception_return_rfe")?,
        )?;
        kernel.configure_exception_reset(self.entry("audio_exception_reset")?)?;
        kernel.configure_bootstrap(Bootstrap {
            setjmp: self.entry("audio_kernel_setjmp")?,
            hook: self.entry("audio_kernel_hook_entry")?,
            clear_pad: self.entry("audio_kernel_clear_pad")?,
            clear_counter: self.entry("audio_kernel_clear_counter")?,
            dequeue: self.entry("audio_kernel_dequeue")?,
            puts: self.entry("audio_diagnostic_puts")?,
            printf: self.entry("audio_diagnostic_printf")?,
            pad_flag: self.data("audio_pad_auto_ack", 4)?,
        })?;
        kernel.configure_guest_vectors()?;
        let calls = self.calls()?;
        let initialize = calls.reset;
        let cpu = Cpu::pcsx_redux_reset();
        let mut execution = Execution::with_kernel(
            cpu,
            bus,
            kernel,
            Environment {
                stack_top: self.symbol("audio_exception_stack_end")?,
                global_pointer: 0,
                missing_hook: MissingHook::ReturnFromException,
            },
        )?;
        execution.configure_guest_calls(calls)?;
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
        configure(&mut execution)?;
        let initialization_limit =
            u64::from(self.symbol("audio_kernel_state_end")? - self.symbol("audio_kernel_bss")?)
                + 1_000
                + 157 * 5
                + 8 * 5
                + self.bytes.len() as u64 / 4 * 6
                + 6;
        let initialization = execution.call_scheduled(
            initialize,
            [0; 4],
            initialization_limit,
            observer,
            schedule,
        )?;
        if initialization.result != 0 {
            return Err(
                "owned driver: service initialization returned an unexpected result".into(),
            );
        }
        let vector = (self.symbol("audio_exception_vector")? - base) as usize;
        let installed = ram_offset(EXCEPTION_VECTOR, 16)?;
        if execution.bus.ram().bytes()[installed..installed + 16] != self.bytes[vector..vector + 16]
        {
            return Err(
                "owned driver: exception vector installation differs from its source bytes".into(),
            );
        }
        let vectors = (self.symbol("audio_entry_vectors")? - base) as usize;
        let installed = ram_offset(0xa0, 48)?;
        if execution.bus.ram().bytes()[installed..installed + 48]
            != self.bytes[vectors..vectors + 48]
        {
            return Err("owned driver: vector installation differs from its source bytes".into());
        }
        for (slot, entry) in self.vector_bindings()? {
            if execution.bus.read(slot, Width::Word)? != entry {
                return Err(
                    "owned driver: live vector service binding differs from its entry".into(),
                );
            }
        }
        let scheduler = self.symbol("audio_sequence_scheduler")?;
        let load = self.symbol("audio_sequence_scheduler_load")?;
        let payload = &self.bytes[(load - base) as usize..];
        let at = ram_offset(scheduler, payload.len())?;
        if &execution.bus.ram().bytes()[at..at + payload.len()] != payload {
            return Err(
                "owned driver: scheduler installation differs from its source bytes".into(),
            );
        }
        Ok(Started {
            execution,
            initialization,
            evidence: self.evidence().clone(),
        })
    }
}
