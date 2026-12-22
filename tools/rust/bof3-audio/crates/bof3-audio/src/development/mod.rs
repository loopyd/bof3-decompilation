//! Prepare US source material and the development PS-X EXE player.
//! The host owns files, compiler invocation, graphics and publication.
mod sfx;
mod vocal;

pub use crate::digest::sha256_hex;
use crate::{
    AudioError, AudioResult, Result,
    interchange::{Delivery, Member},
    machine::{
        audio::bank,
        image::{executable::Executable, profile::Profile},
    },
    sequence::{SequenceSet, events::Kind, timeline},
};
use emi_ex_v2::image::ArchiveImage;
use serde_json::Value;

const VERSION: &str = env!("CARGO_PKG_VERSION");

/// Owned input buffers for exactly one development player.
pub enum Player {
    /// A sequence in a single archive.
    Music {
        archive: Member,
        sequence: usize,
        layout: Option<u8>,
    },
    /// One or more banks with auxiliary game cue records.
    Effects {
        archives: Vec<Member>,
        layout: Option<u8>,
    },
    /// Original CUE sheet and the two tracks it names.
    Vocal {
        sheet: Member,
        data: Member,
        audio: Member,
    },
}

/// Prepare player resources and a report without running the compiler.
///
/// # Errors
///
/// Rejects an unsupported original executable, selection or disc profile.
pub fn prepare_player(executable: Vec<u8>, player: Player) -> AudioResult<Delivery<Value>> {
    prepare(executable, player).map_err(AudioError::from)
}

fn prepare(executable: Vec<u8>, player: Player) -> Result<Delivery<Value>> {
    let exe = Executable::from_bytes(executable)?;
    let profile = Profile::identify(&exe)?;
    let (mode, archives, layout, sequence, vocal) = match player {
        Player::Music {
            archive,
            sequence,
            layout,
        } => ("music", vec![archive], layout, sequence, None),
        Player::Effects { archives, layout } if !archives.is_empty() => {
            ("sfx", archives, layout, 0, None)
        }
        Player::Effects { .. } => return Err("compile requires at least one SFX bank".into()),
        Player::Vocal { sheet, data, audio } => (
            "vocal",
            Vec::new(),
            None,
            0,
            Some(vocal::prepare(&exe, sheet, data, audio)?),
        ),
    };
    let (music, effects) = (mode == "music", mode == "sfx");
    let mut names = Vec::with_capacity(archives.len());
    let archives = archives
        .into_iter()
        .map(|member| {
            names.push(member.name);
            ArchiveImage::from_bytes(member.bytes)
        })
        .collect::<std::result::Result<Vec<_>, _>>()?;
    let plans: Vec<_> = archives
        .iter()
        .map(|archive| {
            crate::machine::reference::plan_bank(
                &exe,
                archive,
                &bank::Options {
                    header_entry: unique(archive, &[6])?,
                    body_entry: unique(archive, &[7])?,
                    sequence_entry: if effects {
                        None
                    } else {
                        Some(unique(archive, &[9, 10])?)
                    },
                    layout,
                },
            )
        })
        .collect::<Result<_>>()?;
    let plan = plans.first();
    let sequence_bytes = if music {
        plan.ok_or("music player requires a bank")?.sequence
    } else {
        &[]
    };
    let sequences = if music {
        SequenceSet::parse(sequence_bytes)?.sequences
    } else {
        Vec::new()
    };
    if music && (sequence >= sequences.len() || sequences.len() > 4) {
        return Err(
            "compile sequence must select an existing index within four US SEP slots".into(),
        );
    }
    let mut timing = Vec::with_capacity(sequences.len());
    for selected in &sequences {
        if selected.resolution == 0
            || selected.resolution > 32767
            || selected.time_numerator == 0
            || selected.time_denominator_power > 7
        {
            return Err(
                "compile requires PPQN 1..32767 and a valid MIDI time signature for every track"
                    .into(),
            );
        }
        let bytes =
            &sequence_bytes[selected.data_offset..selected.data_offset + selected.data_bytes];
        let track = timeline::trace(bytes, &timeline::Limits::default())
            .map_err(|error| format!("compile track {}: {error}", selected.sequence_index + 1))?;
        let mut channels = 0u16;
        for step in &track.steps {
            if matches!(step.kind, Kind::Note { velocity, .. } if velocity != 0) {
                channels |= 1 << (step.status & 0xf);
            }
        }
        timing.push(format!(
            "{{{}, {}, {}, {channels:#06x}}}",
            selected.resolution, selected.time_numerator, selected.time_denominator_power
        ));
    }

    let mut files = vec![Member {
        name: "runtime.bin".into(),
        bytes: exe.text().to_vec(),
    }];
    let banks = if effects {
        sfx::prepare(&mut files, &exe, &archives, &plans, &names)?
    } else {
        if let Some(plan) = plan {
            for (name, bytes) in [
                ("bank.vh", plan.header),
                ("bank.vb", plan.transfer),
                ("song.sep", plan.sequence),
            ] {
                files.push(Member {
                    name: name.into(),
                    bytes: bytes.to_vec(),
                });
            }
            files.push(Member{name:"banks.s".into(),bytes:b".balign 64\n.globl player_header\nplayer_header: .incbin \"bank.vh\"\n.balign 64\n.globl player_body\nplayer_body: .incbin \"bank.vb\"\n.balign 4\n.globl player_sequence\nplayer_sequence: .incbin \"song.sep\"\n".to_vec()});
        } else {
            files.push(Member {
                name: "banks.s".into(),
                bytes: Vec::new(),
            });
        }
        serde_json::Value::Null
    };
    files.push(Member{
        name:"runtime.s".into(),
        bytes:if music {
            b".incbin \"runtime.bin\", 0, 0xd421c\n.word __note_call\n.incbin \"runtime.bin\", 0xd4220\n".as_slice()
        } else {
            b".incbin \"runtime.bin\"\n".as_slice()
        }.to_vec(),
    });
    let mut config = String::new();
    for (name, value) in [
        ("MODE_MUSIC", u32::from(music)),
        ("MODE_SFX", u32::from(effects)),
        ("MODE_VOCAL", u32::from(vocal.is_some())),
        ("BANK_COUNT", plans.len() as u32),
        ("SEQUENCE_COUNT", sequences.len() as u32),
        ("SEQUENCE_INDEX", sequence as u32),
    ] {
        config.push_str(&format!("#define PLAYER_{name} {value:#x}\n"));
    }
    if let Some(plan) = plan {
        let slot = &plan.identity.slot;
        for (name, value) in [
            ("LAYOUT", u32::from(plan.identity.layout)),
            ("BANK", u32::from(slot.vab_id)),
            ("SPU_BASE", slot.spu_base),
            ("HEADER_ADDRESS", slot.header_address),
            ("SEQUENCE_ADDRESS", slot.sequence_address),
            ("HEADER_BYTES", plan.header.len() as u32),
            ("BODY_BYTES", plan.identity.body_bytes as u32),
            ("SEQUENCE_BYTES", plan.sequence.len() as u32),
        ] {
            config.push_str(&format!("#define PLAYER_{name} {value:#x}\n"));
        }
    }
    if let Some(media) = &vocal {
        config.push_str(&format!(
            "#define PLAYER_VOCAL_CUE {id:#06x}\n#define PLAYER_VOCAL_ID \"{id:04X}\"\n#define PLAYER_VOCAL_FORMAT \"FILE {}  CHANNEL {}  CODING {:02X}\"\n",
            media.cue.filter_file, media.cue.channel, media.coding, id = media.cue.packed_id,
        ));
    }
    config.push_str(&format!(
        "#define PLAYER_TIMING {{{}}}\n",
        timing.join(", ")
    ));
    let source = vocal
        .as_ref()
        .map(|media| media.cue.disc_path)
        .or_else(|| names.first().map(String::as_str))
        .ok_or("compile requires a source")?;
    let literal = literal(source);
    config.push_str(&format!(
        "#define PLAYER_SONG {literal}\n#define PLAYER_VERSION \"{VERSION}\"\n"
    ));
    files.push(Member {
        name: "config.h".into(),
        bytes: config.into_bytes(),
    });

    let report = serde_json::json!({
        "schema": "bof3.audio-player/v1", "version": VERSION, "author": "deitydragon",
        "song": source,
        "timecode": {"smpte": "30_ndf", "midi": music.then_some("bar:beat:tick"), "glyph_sizes": [[8,8],[6,6]]},
        "mode": mode, "vocal": vocal,
        "sequence": music.then_some(sequence), "bank": plan.map(|plan| &plan.identity), "banks": banks, "runtime_sha256": profile.exe_sha256,
        "tracks": sequences.len(),
        "controls": match mode {
            "sfx" => serde_json::json!({"left_right": "bank", "up_down": "physical_sample", "cross": "play_selected_sample", "square": "halt", "l1": "modal_help"}),
            "vocal" => serde_json::json!({"left_right": "none", "up_down": "single_qualified_cue", "cross": "play_retrigger", "circle": "stop", "square": "toggle_repeat", "l1": "modal_help"}),
            _ => serde_json::json!({"up_down": "track", "left_right": "seek_5_seconds", "cross": "play_pause", "square": "restart", "l1": "modal_help"}),
        },
        "compiler": "gcc-2.7.2-psx", "playback": match mode { "sfx" => "manual_game_cue_or_sdk_note", "vocal" => "original_xa", _ => "repeat_forever" },
        "runtime_patches": if music { vec!["midi_voice_meter_note_call"] } else { Vec::<&str>::new() },
        "runtime": "complete_original_us_image", "independent_fidelity_validated": false,
    });

    Ok(Delivery { files, report })
}

/// Validate a compiled player before publication and return its SHA-256.
///
/// # Errors
///
/// Rejects invalid PS-X headers or an unexpected load, stack or entry address.
pub fn validate_player(bytes: Vec<u8>) -> AudioResult<String> {
    let result = Executable::from_bytes(bytes)?;
    if result.header().entry_pc != 0x80010000
        || result.header().load_address != 0x80010000
        || result.header().stack_base != 0x80096000
    {
        return Err(AudioError::new(
            crate::AudioErrorKind::Integrity,
            "compiled player has unexpected PS-X EXE load/entry/stack",
        ));
    }
    Ok(sha256_hex(result.bytes()))
}

fn unique(archive: &ArchiveImage, types: &[u16]) -> Result<usize> {
    let rows: Vec<_> = archive
        .entries()
        .iter()
        .enumerate()
        .filter(|(_, entry)| types.contains(&entry.file_type))
        .map(|(index, _)| index)
        .collect();
    match rows.as_slice() {
        [index] => Ok(*index),
        _ => Err(format!("compile needs one entry of types {types:?}, found {rows:?}").into()),
    }
}

fn literal(value: &str) -> String {
    use std::fmt::Write;

    let mut literal = String::with_capacity(value.len() * 4 + 2);
    literal.push('"');
    for byte in value.bytes() {
        write!(&mut literal, "\\{byte:03o}").expect("writing to a String is infallible");
    }
    literal.push('"');
    literal
}

/// Recover the four original XA extents in the verified US disc image.
///
/// # Errors
///
/// Rejects unrecognized executable, invalid sectors and missing extents.
pub fn recover_xa(track: Vec<u8>) -> AudioResult<Delivery<Value>> {
    let disc = crate::archive::disc::DiscImage::from_bytes(track)?;
    let executable = Executable::from_bytes(disc.read_file("SLUS_004.22")?)?;
    Profile::identify(&executable)?;
    let mut files = Vec::with_capacity(4);
    let mut streams = Vec::with_capacity(4);
    for name in [
        "BIN/BMAG_XA/MAGIC00.STR",
        "BIN/SCE_XA/S_XA00.STR",
        "BIN/SCE_XA/VOICE.STR",
        "LOGO/CAPCOM30.STR",
    ] {
        let entry = disc
            .files()
            .get(name)
            .ok_or("expected US stream is absent")?;
        let image = disc.read_xa(name)?;
        streams.push(serde_json::json!({
            "path": name,
            "lba": entry.lba,
            "iso_logical_bytes": entry.logical_bytes,
            "sectors": image.sectors().len(),
            "bytes": image.bytes().len(),
            "sha256": sha256_hex(image.bytes()),
        }));
        files.push(Member {
            name: name.into(),
            bytes: image.into_bytes(),
        });
    }
    Ok(Delivery {
        files,
        report: serde_json::json!({"schema":"bof3.audio-disc-stream-recovery/v1","streams":streams}),
    })
}

/// Create a frozen pitch context from original executable and captured RAM.
///
/// # Errors
///
/// The executable profile, RAM size and pitch tables must agree.
pub fn pitch_context(executable: Vec<u8>, ram: &[u8]) -> AudioResult<Vec<u8>> {
    let exe = Executable::from_bytes(executable)?;
    let context = crate::machine::reference::tuning::frozen_context(&exe, ram)?;
    context.to_bytes().map_err(AudioError::from)
}
