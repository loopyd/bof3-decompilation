use bof3_textures::{ranges::NontextRange, targets::Source};

use crate::{Error, Result};

const SECTOR: usize = 2336;
const CHUNK: usize = 2016;

fn verify_coded_tail(coded: &[u8]) -> Result<()> {
    let mut tail = 0u64;
    for (i, &word) in coded.as_chunks::<2>().0.iter().rev().take(3).enumerate() {
        tail |= u64::from(u16::from_le_bytes(word)) << (i * 16);
    }
    let padding = tail.trailing_zeros();
    if !(1..=32).contains(&padding) || (tail >> padding) & 0x3ff != 0x1ff {
        return Err(Error::invalid(
            "LOGO frame lacks a version 2 VLC end code and word padding".into(),
        ));
    }
    Ok(())
}

fn video_packet(
    sector: &[u8; SECTOR],
    start: usize,
    frame: &mut Vec<u8>,
    ranges: &mut Vec<NontextRange>,
) -> Result<()> {
    let index = usize::from(u16::from_le_bytes([sector[12], sector[13]]));
    let count = usize::from(u16::from_le_bytes([sector[14], sector[15]]));
    let declared = u32::from_le_bytes([sector[20], sector[21], sector[22], sector[23]]) as usize;
    if index == 0 {
        frame.clear();
    }
    let used = declared.saturating_sub(index * CHUNK).min(CHUNK);
    frame.extend_from_slice(&sector[40..40 + used]);
    if index + 1 == count {
        if frame.len() != declared {
            return Err(Error::invalid(
                "LOGO frame length differs from its packets".into(),
            ));
        }
        verify_coded_tail(frame)?;
    }
    ranges.push(NontextRange {
        offset: start + 8, length: 32,
        evidence: "LOGO 0x801D29B4 and 0x801D2E04 packet type and order, repeated frame ID, coded length, dimensions, VLC header copy and first-sector index",
    });
    if used > 0 {
        ranges.push(NontextRange {
            offset: start + 40, length: used,
            evidence: "LOGO 0x801D7578 version 2 VLC input through the 10-bit end code and zero word alignment, all 231 frames",
        });
    }
    if used < CHUNK {
        ranges.push(NontextRange {
            offset: start + 40 + used, length: CHUNK - used,
            evidence: if index < 4 {
                "CAPCOM FF fill after declared frame bytes through packet four, includes possible decoder lookahead"
            } else {
                "CAPCOM zero-filled optional fifth packet"
            }
        });
    }
    Ok(())
}

fn audio_body(sector: &[u8; SECTOR], start: usize, ranges: &mut Vec<NontextRange>) -> Result<()> {
    if !sector[8..2312].as_chunks::<128>().0.iter().all(|group| {
        group[..4] == group[4..8]
            && group[8..12] == group[12..16]
            && group[4..12].iter().all(|&p| p & 15 <= 12 && p >> 4 < 4)
    }) {
        return Err(Error::invalid(format!(
            "invalid XA group at sector {}",
            start / SECTOR
        )));
    }
    ranges.extend([
        NontextRange {
            offset: start + 8, length: 2304,
            evidence: "XA Form 2 four-bit sound groups, verified parameter copies and predictor fields",
        },
        NontextRange {
            offset: start + 2312, length: 20,
            evidence: "XA zero fill between sound groups and EDC",
        },
        NontextRange {
            offset: start + 2332, length: 4,
            evidence: "XA stored zero EDC field, checksum absent",
        }
    ]);
    Ok(())
}

pub(crate) fn nontext_ranges(
    path: &str,
    bytes: &[u8],
    executable: &[u8],
) -> Result<Vec<NontextRange>> {
    bof3_textures::verification::verify_stream(Source { name: path, bytes }, executable)
        .map_err(|error| Error::invalid(format!("{path} stream layout: {error}")))?;
    let mut ranges = Vec::with_capacity(4 * (bytes.len() / SECTOR));
    let mut frame = Vec::new();
    for (index, sector) in bytes.as_chunks::<SECTOR>().0.iter().enumerate() {
        let start = index * SECTOR;
        ranges.push(NontextRange {
            offset: start,
            length: 8,
            evidence: "Mode 2 duplicated sector subheader",
        });
        if sector[2] & 0x7f == 0x64 {
            audio_body(sector, start, &mut ranges)?;
            continue;
        }
        if sector[2] & 0x7f == 0x42 {
            video_packet(sector, start, &mut frame, &mut ranges)?;
        } else {
            ranges.push(NontextRange {
                offset: start + 8, length: 2048,
                evidence: if sector[8..2056].iter().all(|&byte| byte == 0) {
                    "Empty Form 1 interleave slot after channel EOF or outside the five VOICE channels"
                } else {
                    "Form 1 unused interleave slot after this channel's final E4 sector, no data, audio or video flag, outside SLUS 0x80163744 cue intervals"
                },
            });
        }
        ranges.push(NontextRange {
            offset: start + 2056,
            length: 280,
            evidence: "Mode 2 Form 1 EDC and ECC P/Q fields",
        });
    }
    Ok(ranges)
}
