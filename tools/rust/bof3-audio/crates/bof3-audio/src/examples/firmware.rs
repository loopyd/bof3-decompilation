//! Bounded ROM execution with explicit RAM/register inputs; no HLE BIOS dispatch.
use crate::{
    Result,
    digest::sha256_hex,
    machine::{
        bus::Ram,
        cpu::clock,
        cpu::{Cpu, FaultKind},
        image::firmware::Image,
        interconnect::Interconnect,
        spu::reverb,
        spu::sample,
        spu::voice::envelope,
        spu::voice::ports::DisableModel,
    },
};
use serde::{Deserialize, Serialize};
use std::collections::VecDeque;

#[derive(Deserialize)]
#[serde(deny_unknown_fields)]
struct Context {
    schema: String,
    provenance: String,
    #[serde(default)]
    reset_profile: Option<String>,
    #[serde(default)]
    spu: Option<SpuModels>,
    ram: Option<String>,
    entry_pc: u32,
    status: u32,
    registers: [u32; 32],
    stop_pc: Option<u32>,
    transition_limit: u64,
}

#[derive(Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
struct SpuModels {
    sample: sample::Model,
    envelope: envelope::Model,
    disable: Option<DisableModel>,
    reverb: Option<reverb::Model>,
}

#[derive(Serialize)]
#[serde(untagged)]
enum Recent {
    Instruction {
        pc: u32,
        instruction: u32,
        delay_slot: bool,
        branch_target: Option<u32>,
    },
    Exception {
        pc: u32,
        exception: &'static str,
        vector: u32,
    },
}

impl SpuModels {
    fn configure(&self, bus: &mut Interconnect) -> Result<()> {
        bus.configure_spu_voices(self.sample, self.envelope)?;
        if let Some(model) = self.disable {
            bus.configure_spu_disable(model)?;
        }
        if let Some(model) = self.reverb {
            bus.configure_spu_reverb(model)?;
        }
        Ok(())
    }
}
pub(super) fn run(
    firmware: Vec<u8>,
    context_bytes: &[u8],
    ram: Option<Vec<u8>>,
) -> Result<serde_json::Value> {
    let context: Context = serde_json::from_slice(context_bytes)?;
    if context.schema != "bof3.bios-probe-context/v2"
        || context.provenance.trim().is_empty()
        || context.registers[0] != 0
        || context.entry_pc & 3 != 0
        || context.stop_pc.is_some_and(|pc| pc & 3 != 0)
        || !(1..=100_000_000).contains(&context.transition_limit)
    {
        return Err("invalid probe context schema/provenance, zero register, PC alignment or transition limit (1..=100000000)".into());
    }
    let image = Image::from_bytes(firmware)?;
    let rom_hash = image.sha256().to_owned();
    let ram = match (&context.ram, ram) {
        (Some(_), Some(bytes)) => Ram::from_bytes(bytes)?,
        (None, None) => Ram::default(),
        _ => return Err("probe context and RAM input disagree".into()),
    };
    let ram_hash = sha256_hex(ram.bytes());
    let mut bus = Interconnect::from_ram(ram);
    bus.attach_firmware(image)?;
    if let Some(models) = &context.spu {
        models.configure(&mut bus)?;
    }
    let mut clock = clock::Clock::default();
    let mut cpu = match context.reset_profile.as_deref() {
        None => {
            let mut cpu = Cpu::new(context.entry_pc);
            cpu.cop0_mut().write(12, context.status)?;
            cpu
        }
        Some("pcsx-redux") => {
            if context.ram.is_some()
                || context.registers != [0; 32]
                || context.entry_pc != 0xbfc0_0000
                || context.status != 0x1090_0000
            {
                return Err(
                    "PCSX-Redux reset profile requires its exact zero RAM/register seed, PC and SR"
                        .into(),
                );
            }
            Cpu::pcsx_redux_reset()
        }
        Some(_) => return Err("unsupported reset profile".into()),
    };
    if cpu.cop0().status() != context.status {
        return Err("probe status contains unsupported/reserved bits".into());
    }
    for (r, v) in context.registers.into_iter().enumerate() {
        cpu.set_register(r, v);
    }
    let mut recent = VecDeque::with_capacity(17);
    let mut exceptions = 0;
    let mut transitions = 0;
    let mut outcome = "transition_limit".to_owned();
    loop {
        if Some(cpu.pc()) == context.stop_pc {
            outcome = "stop_pc_reached".into();
            break;
        }
        if transitions == context.transition_limit {
            break;
        }
        transitions += 1;
        match cpu.step(&mut bus) {
            Ok(step) => recent.push_back(Recent::Instruction {
                pc: step.pc,
                instruction: step.instruction,
                delay_slot: step.in_delay_slot,
                branch_target: step.branch_target,
            }),
            Err(fault) if fault.kind == FaultKind::Syscall => {
                cpu.enter_exception(&fault)?;
                exceptions += 1;
                recent.push_back(Recent::Exception {
                    pc: fault.pc,
                    exception: "syscall",
                    vector: cpu.pc(),
                });
            }
            Err(fault) => {
                outcome = fault.to_string();
                break;
            }
        }
        if recent.len() > 16 {
            recent.pop_front();
        }
        clock.advance(2)?;
    }
    Ok(serde_json::json!({
        "schema":"bof3.bios-probe/v2", "rom_sha256":rom_hash,
        "context_sha256":sha256_hex(context_bytes), "provenance":context.provenance,
        "reset_profile":context.reset_profile,
        "spu_models":context.spu,
        "elapsed_clock":clock,
        "spu_ram_sha256":sha256_hex(bus.spu_transfer().ram()),
        "spu_transfer_address":bus.spu_transfer().current_address(),
        "timing_limits":"two base ticks per CPU instruction/exception; no memory stalls, scheduled device callbacks, voice frames or timer/CD clocks",
        "initial_ram_sha256":ram_hash,"final_ram_sha256":sha256_hex(bus.ram().bytes()),
        "ram_input":context.ram,"initial_entry_pc":context.entry_pc,"initial_status":context.status,
        "initial_registers":context.registers,"transition_limit":context.transition_limit,"stop_pc":context.stop_pc,
        "outcome":outcome,"transitions":transitions,"instructions":cpu.instructions(),
        "syscall_exceptions":exceptions,"pc":cpu.pc(),"cop0":cpu.cop0(),
        "registers":(0..32).map(|r|cpu.register(r)).collect::<Vec<_>>(),
        "hi":cpu.hi(),"lo":cpu.lo(),"recent":recent,"post_status":bus.post_status(),
    "initial_state_limits":"HI/LO, Cause/EPC/BadVaddr/TAR zero; PRID=2; no pending load/branch; devices use model defaults; RAM input is not a complete save-state",
        "acceptance":"unverified BIOS revision; no HLE interception, clock scheduling, hardware reset or audio fidelity claim"
    }))
}
