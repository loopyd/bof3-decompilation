//! Investigate rejected source cues by observing the bounded original runtime.
//! Compares direct dispatch with cue preflight; it is not a render fallback.
use crate::Result;
use crate::digest::sha256_hex;
use crate::machine::audio::bank;
use crate::machine::audio::cues;
use crate::machine::audio::effects;
use crate::machine::clock as output_clock;
use crate::machine::image::executable::Executable;
use crate::machine::image::executable::ram_offset;
use crate::machine::image::firmware::Image;
use emi_ex_v2::image::ArchiveImage;
use serde_json::{Value, json};
use std::collections::BTreeSet;

pub(super) fn run(
    executable: Vec<u8>,
    bios: Vec<u8>,
    coverage: &[u8],
    sources: &[crate::catalog::SourceInput<'_>],
) -> crate::Result<serde_json::Value> {
    let exe = Executable::from_bytes(executable)?;
    let coverage: Value = serde_json::from_slice(coverage)?;
    let mut reports = Vec::new();
    for table in coverage["tables"].as_array().ok_or("missing tables")? {
        let Some(rows) = table["report"]["rows"].as_array() else {
            continue;
        };
        for row in rows.iter().filter(|r| !r["error"].is_null()) {
            for bypass in [true, false] {
                let path = table["path"].as_str().ok_or("missing path")?;
                let source = sources
                    .iter()
                    .find(|s| s.name == path)
                    .ok_or("coverage report refers to an absent archive")?;
                let archive = ArchiveImage::from_bytes(source.bytes.to_vec())?;
                if Some(sha256_hex(archive.bytes()).as_str()) != table["sha256"].as_str() {
                    return Err("archive changed since coverage audit".into());
                }
                let mut p = crate::machine::reference::prepare_bank(
                    &exe,
                    Image::from_bytes(bios.clone())?,
                    &archive,
                    &bank::Options {
                        header_entry: table["report"]["header"].as_u64().ok_or("missing header")?
                            as usize,
                        body_entry: table["report"]["body"].as_u64().ok_or("missing body")?
                            as usize,
                        sequence_entry: None,
                        layout: None,
                    },
                    &mut |_, _| Ok(()),
                )?;
                let aux = cues::stage(
                    &mut p,
                    &archive,
                    table["aux"].as_u64().ok_or("missing aux")? as usize,
                )?;
                let index = row["row"].as_u64().ok_or("missing row")? as usize;
                let record = aux.records.get(index).ok_or("missing record")?;
                p.execution.call(0x8015ce70, [0; 4], 100_000)?;
                p.execution.enable_output(
                    output_clock::Model::PcsxReduxNtsc,
                    output_clock::Collection::Retain,
                )?;
                let mut calls = Vec::<Value>::new();
                let mut return_pc = None;
                let mut voices = BTreeSet::new();
                let mut observe = |e: &crate::machine::execution::Execution| -> Result<()> {
                    let pc = e.cpu.pc();
                    if pc == crate::machine::reference::KEY_ON {
                        let at = ram_offset(e.cpu.register(29), 32)?;
                        let arguments = std::array::from_fn::<_, 8, _>(|i| {
                            if i < 4 {
                                e.cpu.register(i + 4)
                            } else {
                                u32::from_le_bytes(
                                    e.bus.ram().bytes()[at + i * 4..at + i * 4 + 4]
                                        .try_into()
                                        .unwrap(),
                                )
                            }
                        });
                        voices.insert(arguments[0]);
                        calls.push(json!({"arguments": arguments}));
                        return_pc = Some(e.cpu.register(31));
                    } else if pc == 0x8016e5dc {
                        let address = e.cpu.register(2);
                        let at = ram_offset(address, 32)?;
                        calls.last_mut().ok_or("tone read without key-on")?["tone"] = json!({
                            "address": address,
                            "bytes": &e.bus.ram().bytes()[at..at + 32],
                        });
                    } else if Some(pc) == return_pc {
                        calls.last_mut().ok_or("return without key-on")?["result"] =
                            json!(e.cpu.register(2));
                        return_pc = None;
                    }
                    Ok(())
                };
                let result = if bypass {
                    p.execution.call_observed(
                        crate::machine::reference::DISPATCH,
                        [(u32::from(aux.game_bank_id) << 8) | index as u32, 0, 0, 0],
                        100_000,
                        &mut observe,
                    )
                } else {
                    cues::dispatch(&mut p, &aux, index, &mut observe)
                };
                let error = result.err().map(|e| e.to_string());
                let mut pcm = Vec::new();
                let rendering = (|| -> Result<()> {
                    pcm.extend(
                        p.execution
                            .take_audio_frames()?
                            .into_iter()
                            .map(crate::interchange::wave::pcm16)
                            .collect::<Vec<_>>(),
                    );
                    if error.is_none() {
                        while p.execution.output().unwrap().frames() < 1024 {
                            p.execution.call(0x801753dc, [0; 4], 100_000)?;
                            pcm.extend(
                                p.execution
                                    .take_audio_frames()?
                                    .into_iter()
                                    .map(crate::interchange::wave::pcm16)
                                    .collect::<Vec<_>>(),
                            );
                        }
                        for voice in voices {
                            effects::key_off(&mut p, voice.try_into()?, &mut |_| Ok(()))?;
                        }
                        while p.execution.output().unwrap().frames() < 45124 {
                            p.execution.call(0x801753dc, [0; 4], 100_000)?;
                            pcm.extend(
                                p.execution
                                    .take_audio_frames()?
                                    .into_iter()
                                    .map(crate::interchange::wave::pcm16)
                                    .collect::<Vec<_>>(),
                            );
                        }
                    }
                    Ok(())
                })();
                reports.push(json!({
                "adapter_preflight_bypassed": bypass,
                "path": path, "identity": p.identity, "row": index, "record": record,
                "declared_tones": p.bank.programs.iter().find(|p| p.program == record[1] & 127).map(|p| p.tones.len()),
                "calls": calls, "error": error,
                "render_error": rendering.err().map(|e| e.to_string()),
                "pcm_frames": pcm.len(), "peak": pcm.iter().flatten().map(|v| i32::from(*v).abs()).max(),
                "pcm_sha256": sha256_hex(&pcm.iter().flatten().flat_map(|s| s.to_le_bytes()).collect::<Vec<_>>()),
            }));
            }
        }
    }
    Ok(json!({
    "schema": "bof3.audio.cue-limits/v2",
        "pruning_authorized": false, "reports": reports,
    }))
}
