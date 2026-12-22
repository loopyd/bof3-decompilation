use bof3_audio::{
    catalog::SourceInput,
    interchange::{
        Arithmetic, BankOptions, InitialHistory, Member, MusicOptions, RepackOptions, XaKind,
        XaOptions, export_banks, export_music, export_xa, repack,
    },
    verification::{Status, verify},
};
use std::{
    env,
    error::Error,
    io::{self, Read},
};

fn main() -> Result<(), Box<dyn Error>> {
    let family = env::args().nth(1).ok_or("expected bank, music or xa")?;
    let mut bytes = Vec::new();
    io::stdin().read_to_end(&mut bytes)?;
    let source = SourceInput {
        name: if family == "xa" {
            "stream.STR"
        } else {
            "archive.EMI"
        },
        bytes: &bytes,
    };
    let files = match family.as_str() {
        "bank" => {
            export_banks(
                &[source],
                &BankOptions {
                    id: None,
                    role: None,
                    reference_rate: 44_100,
                },
            )?
            .files
        }
        "music" => {
            export_music(
                &[source],
                &MusicOptions {
                    id: None,
                    loops: 2,
                    allow_approximations: true,
                    pitch_context: None,
                },
            )?
            .files
        }
        "xa" => {
            export_xa(
                &[source],
                &XaOptions {
                    id: None,
                    kind: XaKind::Stream,
                    arithmetic: Arithmetic::SplitFloor,
                    history: InitialHistory::Continuous,
                },
            )?
            .files
        }
        _ => return Err("expected bank, music or xa".into()),
    };
    let members: Vec<_> = files.iter().map(Member::input).collect();
    let packed = repack(
        &members,
        &RepackOptions {
            music: family == "music",
            ..Default::default()
        },
    )?;
    let media = packed
        .files
        .iter()
        .find(|file| file.name != "pack.json")
        .ok_or("missing output")?;
    let report = verify(media.input(), Some(source.bytes))?;
    if report.checks.whole_file.status != Status::Pass {
        return Err("reconstruction changed the original".into());
    }
    println!(
        "{} members, {} original bytes",
        members.len(),
        media.bytes.len()
    );
    Ok(())
}
