//! Development evidence for an explicit original-runtime SFX tone.
use crate::Result;
use crate::digest::sha256_hex;
use crate::driver::closure;
use crate::driver::closure::Root;
use crate::driver::trace::Trace;
use crate::interchange::wave::Wave;
use crate::machine::audio::bank;
use crate::machine::audio::effects;
use crate::machine::audio::effects::Note;
use crate::machine::bus::Bus;
use crate::machine::bus::Width;
use crate::machine::clock as output_clock;
use crate::machine::execution::Execution;
use crate::machine::image::executable::Executable;
use crate::machine::image::firmware::Image;
use emi_ex_v2::image::ArchiveImage;
use std::collections::BTreeSet;

fn registers(e: &mut Execution, voice: u8) -> Result<Vec<u32>> {
    (0..8)
        .map(|i| {
            e.bus
                .read(0x1f801c00 + u32::from(voice) * 16 + i * 2, Width::Half)
                .map_err(Into::into)
        })
        .collect()
}

pub(super) fn run(
    runtime: super::Runtime,
    probe: super::BankProbe,
    note: Note,
) -> Result<(serde_json::Value, Vec<u8>)> {
    let super::BankProbe {
        header,
        body,
        frames,
        tail,
    } = probe;
    if frames == 0 || frames > 441_000 || tail > 441_000 {
        return Err("probe body must be 1..441000 frames and tail 0..441000".into());
    }
    let exe = Executable::from_bytes(runtime.executable)?;
    let archive = ArchiveImage::from_bytes(runtime.archive)?;
    let mut trace = Trace::default();
    let mut prepared = crate::machine::reference::prepare_bank(
        &exe,
        Image::from_bytes(runtime.firmware)?,
        &archive,
        &bank::Options {
            header_entry: header,
            body_entry: body,
            sequence_entry: None,
            layout: None,
        },
        &mut |stage, e| trace.observe(&exe, &format!("{stage:?}"), e),
    )?;
    let callbacks = prepared
        .execution
        .call_observed(0x8015ce70, [0; 4], 100_000, &mut |e| {
            trace.observe(&exe, "Callbacks", e)
        })?;
    prepared.execution.enable_output(
        output_clock::Model::PcsxReduxNtsc,
        output_clock::Collection::Retain,
    )?;
    let key_on = effects::key_on(&mut prepared, note, &mut |e| {
        trace.observe(&exe, "KeyOn", e)
    })?;
    let e = &mut prepared.execution;
    let mut pcm = Vec::new();
    while e.output().unwrap().frames() < u64::from(frames) {
        e.call_observed(0x801753dc, [0; 4], 100_000, &mut |e| {
            trace.observe(&exe, "Playback", e)
        })?;
        pcm.extend(
            e.take_audio_frames()?
                .into_iter()
                .flat_map(crate::interchange::wave::pcm16),
        );
    }
    let body_frames = e.output().unwrap().frames();
    let playing_registers = registers(e, note.voice)?;
    let release = effects::key_off(&mut prepared, note.voice, &mut |e| {
        trace.observe(&exe, "Release", e)
    })?;
    let e = &mut prepared.execution;
    while e.output().unwrap().frames() < body_frames + u64::from(tail) {
        e.call_observed(0x801753dc, [0; 4], 100_000, &mut |e| {
            trace.observe(&exe, "Tail", e)
        })?;
        pcm.extend(
            e.take_audio_frames()?
                .into_iter()
                .flat_map(crate::interchange::wave::pcm16),
        );
    }
    pcm.extend(
        e.take_audio_frames()?
            .into_iter()
            .flat_map(crate::interchange::wave::pcm16),
    );
    let released_registers = registers(e, note.voice)?;
    let peak = pcm.iter().map(|&v| i32::from(v).abs()).max().unwrap_or(0);
    let nonzero = pcm.iter().filter(|&&v| v != 0).count();
    let wave = Wave::new(2, 44_100, pcm)?;
    let bytes = wave.to_bytes()?;
    let mut roots = prepared
        .calls
        .iter()
        .chain([&callbacks, &key_on, &release])
        .map(|call| Root {
            address: call.entry,
            reason: "host-directed original runtime call".into(),
        })
        .collect::<Vec<_>>();
    roots.push(Root {
        address: 0x801753dc,
        reason: "guest idle service boundary".into(),
    });
    for &(source, target) in trace.indirect.keys().chain(trace.reentries.keys()) {
        if closure::location(&exe, target).file_offset.is_some() {
            roots.push(Root { address: target, reason: format!("observed register target or external re-entry after {source:#x}; not a proven function entry") });
        }
    }
    let mut seen = BTreeSet::new();
    roots.retain(|root| seen.insert(root.address));
    let audit = closure::audit(&exe, &roots, 200_000)?;
    let covered: BTreeSet<_> = audit.instructions.iter().map(|at| at.address).collect();
    let missing: Vec<_> = trace
        .pcs
        .keys()
        .filter(|pc| !covered.contains(pc))
        .copied()
        .collect();
    let report = serde_json::json!({
        "schema":"bof3.audio.driver-effects/v1", "boot":prepared.startup,
        "identity":prepared.identity,"note":note,"calls":prepared.calls,
        "callbacks":callbacks,"key_on":key_on,"release":release,
        "requested_body_frames":frames,"body_frames":body_frames,"tail_frames":tail,
        "frames":wave.frames(),"peak":peak,"nonzero_samples":nonzero,"wav_sha256":sha256_hex(&bytes),
        "playing_registers":playing_registers,"released_registers":released_registers,
        "register_order":["left","right","pitch","start","adsr1","adsr2","envelope","repeat"],
        "observed_original_instructions":trace.pcs.len(),"closure":audit,
        "memory_footprints":trace.memory.iter().map(|((source,address,width,kind),count)|serde_json::json!({"source":source,"address":address,"width":width,"kind":kind,"count":count})).collect::<Vec<_>>(),
        "observed_not_in_closure":missing,
        "external_reentries":trace.reentries.iter().map(|((source,target),count)|serde_json::json!({"after_external_pc":source,"target":target,"count":count})).collect::<Vec<_>>(),
        "regions":trace.regions.iter().map(|((stage,region),count)|serde_json::json!({"stage":stage,"region":region,"count":count})).collect::<Vec<_>>(),
        "services":trace.services.iter().map(|((stage,vector,selector),count)|serde_json::json!({"stage":stage,"vector":vector,"selector":selector,"count":count})).collect::<Vec<_>>(),
        "indirect":trace.indirect.iter().map(|((source,target),count)|serde_json::json!({"source":source,"target":target,"count":count})).collect::<Vec<_>>(),
        "limitations":["Explicit SDK tone, not game cue dispatch or automatic voice allocation.","BIOS boot excluded from observation; BIOS and original EXE still required.","Memory footprints decode executable-resident instructions only; merged accesses report the aligned word, not exact byte enables. BIOS/kernel data and DMA accesses remain outside this trace.","Fixed body and release tail, reference instruction clock; not independent fidelity or pruning acceptance."]
    });
    Ok((report, bytes))
}
