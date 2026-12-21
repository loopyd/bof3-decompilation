//! Program tables and forward/reverse consumers at SLUS_004.22@0x8014D910..0x8014DAEC.

use serde::{Deserialize, Serialize};

use crate::{Error, Result};

#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Step {
    pub duration: u8,
    pub operand: u8,
}

#[derive(Clone, Debug, Serialize, PartialEq, Eq)]
pub struct Program {
    offset: usize,
    cell_table: usize,
    steps: Vec<Step>,
    cell_offsets: Vec<u16>,
    metadata_cells: Vec<MetadataCell>,
}

#[derive(Clone, Debug, Serialize, PartialEq, Eq)]
pub struct MetadataCell {
    pub operand: u8,
    pub lookup_offset: usize,
    pub relative_offset: u16,
    pub cell_offset: usize,
    pub part_count: u8,
}

impl Program {
    pub fn steps(&self) -> &[Step] {
        &self.steps
    }

    pub fn cell_offsets(&self) -> &[u16] {
        &self.cell_offsets
    }

    pub fn metadata_cells(&self) -> &[MetadataCell] {
        &self.metadata_cells
    }

    pub(crate) fn validate_preserved(&self, source: &[u8], output: &[u8]) -> Result<()> {
        if self.metadata_cells.is_empty() {
            return Ok(());
        }
        let metadata_end = self.cell_table + self.cell_offsets.len() * 2;
        if source.get(self.offset..metadata_end) != output.get(self.offset..metadata_end) {
            return Err(Error::Codec(
                "animation metadata alias requires unchanged header, steps and declared offsets"
                    .into(),
            ));
        }
        for alias in &self.metadata_cells {
            if output.get(alias.lookup_offset..alias.lookup_offset + 2)
                != Some(alias.relative_offset.to_le_bytes().as_slice())
                || output.get(alias.cell_offset) != Some(&alias.part_count)
            {
                return Err(Error::Codec(
                    "animation edit changes an original metadata-alias lookup or zero-part cell"
                        .into(),
                ));
            }
        }
        Ok(())
    }

    fn fetch(&self, step: usize) -> Result<(u8, usize)> {
        let token = self
            .steps
            .get(step)
            .ok_or_else(|| Error::Codec(format!("animation step {step} exceeds its program")))?;
        let offset = self
            .cell_offsets
            .get(usize::from(token.operand))
            .map(|offset| self.cell_table + usize::from(*offset))
            .or_else(|| {
                if token.duration >= 0x80 {
                    return None;
                }
                self.metadata_cells
                    .iter()
                    .find(|alias| alias.operand == token.operand)
                    .map(|alias| alias.cell_offset)
            })
            .ok_or_else(|| {
                Error::Codec(format!(
                    "animation step {step} selects missing cell {} during direct fetch",
                    token.operand
                ))
            })?;
        Ok((token.duration, offset))
    }

    /// Initialization fetches a token directly, without testing its control bit.
    pub fn start(&self, step: usize) -> Result<Playback<'_>> {
        let (remaining, cell) = self.fetch(step)?;
        Ok(Playback {
            program: self,
            step,
            cursor: step + 1,
            remaining,
            cell,
            stopped: false,
        })
    }
}

/// Parse this bounded table variant in decoded-bank byte coordinates.
/// The caller supplies the qualified program offset and containing extent.
/// Declared cells follow the offset table. Normal tokens may additionally resolve
/// a zero-part cell inside that immutable table through an out-of-table lookup.
pub fn decode(source: &[u8], offset: usize, end: usize) -> Result<Program> {
    if source.len() > 1024 * 1024 || end > source.len() {
        return Err(Error::Codec(
            "animation source exceeds its decoded-bank bound".into(),
        ));
    }
    let bytes = source
        .get(offset..end)
        .ok_or_else(|| Error::Codec("animation program exceeds its source extent".into()))?;
    let header = bytes
        .get(..2)
        .ok_or_else(|| Error::Codec("animation program lacks its two-byte header".into()))?;
    let cells = usize::from(header[0]);
    let count = usize::from(header[1]);
    if cells == 0 || count == 0 {
        return Err(Error::Codec(
            "animation step and cell tables must be nonempty".into(),
        ));
    }
    let cell_table = 2 + count * 2;
    let metadata_end = cell_table + cells * 2;
    let metadata = bytes
        .get(..metadata_end)
        .ok_or_else(|| Error::Codec("animation step or cell-offset table is truncated".into()))?;
    let steps: Vec<_> = metadata[2..cell_table]
        .as_chunks::<2>()
        .0
        .iter()
        .map(|pair| Step {
            duration: pair[0],
            operand: pair[1],
        })
        .collect();
    let cell_offsets: Vec<_> = metadata[cell_table..]
        .as_chunks::<2>()
        .0
        .iter()
        .map(|pair| u16::from_le_bytes([pair[0], pair[1]]))
        .collect();
    if usize::from(cell_offsets[0]) != cells * 2 {
        return Err(Error::Codec(
            "animation first cell offset disagrees with its table size".into(),
        ));
    }
    for relative in &cell_offsets {
        let address = cell_table + usize::from(*relative);
        if address < metadata_end || address >= bytes.len() {
            return Err(Error::Codec(
                "animation cell offset exceeds its payload extent".into(),
            ));
        }
    }
    let mut metadata_cells: Vec<MetadataCell> = Vec::new();
    for (index, token) in steps.iter().enumerate() {
        let limit = if token.duration < 0x80 { cells } else { count };
        if usize::from(token.operand) >= limit {
            if token.duration < 0x80 {
                let lookup = cell_table + usize::from(token.operand) * 2;
                let word = bytes.get(lookup..lookup + 2).ok_or_else(|| {
                    Error::Codec("animation metadata lookup exceeds its program".into())
                })?;
                let relative_offset = u16::from_le_bytes(word.try_into().unwrap());
                let target = cell_table + usize::from(relative_offset);
                let effect_alias = offset == 132
                    && end == 688
                    && source.len() == end
                    && offset + lookup == 190
                    && offset + target == 422
                    && crate::digest::sha256_hex(metadata)
                        == "0dfab589e655b02482c437ff70f495cd1f0e9c550e8b267fb57d30c90c86205d";
                if (!effect_alias && !(cell_table..metadata_end).contains(&target))
                    || bytes.get(target) != Some(&0)
                {
                    return Err(Error::Codec(
                        "animation lookup outside the offset table does not select a qualified zero-part cell".into(),
                    ));
                }
                if !metadata_cells
                    .iter()
                    .any(|alias| alias.operand == token.operand)
                {
                    metadata_cells.push(MetadataCell {
                        operand: token.operand,
                        lookup_offset: offset + lookup,
                        relative_offset,
                        cell_offset: offset + target,
                        part_count: bytes[target],
                    });
                }
                continue;
            }
            return Err(Error::Codec(format!(
                "animation step {index} operand {} exceeds its {} table",
                token.operand,
                if token.duration < 0x80 {
                    "cell"
                } else {
                    "control-target"
                }
            )));
        }
    }
    Ok(Program {
        offset,
        cell_table: offset + cell_table,
        steps,
        cell_offsets,
        metadata_cells,
    })
}

/// Change only existing step pairs, preserving header, cell offsets and payloads.
/// Keep each token's forward frame/control role and the original allocation.
pub fn encode_steps(source: &[u8], offset: usize, end: usize, steps: &[Step]) -> Result<Vec<u8>> {
    let original = decode(source, offset, end)?;
    if steps.len() != original.steps.len() {
        return Err(Error::Codec(
            "animation edit changes its step allocation".into(),
        ));
    }
    if !original.metadata_cells.is_empty() && steps != original.steps {
        return Err(Error::Codec(
            "animation metadata-alias program steps are read-only".into(),
        ));
    }
    if steps
        .iter()
        .zip(&original.steps)
        .any(|(edited, raw)| (edited.duration < 0x80) != (raw.duration < 0x80))
    {
        return Err(Error::Codec(
            "animation edit changes a token's forward control role".into(),
        ));
    }
    let declared = original.cell_offsets.len();
    for (raw, replacement) in original.steps.iter().zip(steps) {
        if replacement.duration >= 0x80
            && replacement.operand != raw.operand
            && usize::from(replacement.operand) >= declared
        {
            return Err(Error::Codec(
                "jump edit introduces an undeclared direct cell read".into(),
            ));
        }
    }
    let mut output = source.to_vec();
    for (index, step) in steps.iter().enumerate() {
        let position = original.offset + 2 + index * 2;
        output[position..position + 2].copy_from_slice(&[step.duration, step.operand]);
    }
    original.validate_preserved(source, &output)?;
    let edited = decode(&output, offset, end)?;
    // A forward control branches once, then fetches its destination as a frame.
    // Repeated high tokens must retain this direct-fetch behavior, not recurse.
    for token in &edited.steps {
        if token.duration >= 0x80 {
            edited.fetch(usize::from(token.operand))?;
        }
    }
    edited.fetch(0)?;
    Ok(output)
}

#[derive(Clone, Copy, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(rename_all = "kebab-case")]
pub enum PlaybackMode {
    ForwardLoop,
    ForwardStop,
    ReverseLoop,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Advance {
    pub refreshed: bool,
    pub boundary: bool,
    pub stopped: bool,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct Frame {
    pub step: usize,
    pub cell_offset: usize,
    pub ticks: u16,
    pub cursor: usize,
    pub boundary: bool,
}

#[derive(Clone, Debug, PartialEq, Eq, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct Trace {
    pub frames: Vec<Frame>,
    pub repeat_from: Option<usize>,
}

impl Program {
    pub(crate) fn retime(&self, trace: &Trace, ticks: &[u16], source: &str) -> Result<Vec<Step>> {
        if ticks.len() != trace.frames.len() {
            return Err(Error::Invalid("animation frame count changed".into()));
        }
        let mut uses = vec![Vec::new(); self.steps.len()];
        for (index, frame) in trace.frames.iter().enumerate() {
            uses[frame.step].push(index);
        }
        let mut steps = self.steps.clone();
        let mut conflicts = Vec::new();
        for (step, frames) in uses.iter().enumerate() {
            let Some(&first) = frames.first() else {
                continue;
            };
            let updates = ticks[first];
            let byte = self.offset + 2 + step * 2;
            if frames.iter().any(|&index| ticks[index] != updates) {
                conflicts.push(format!(
                    "{source} decoded program byte {byte}, frames {frames:?}"
                ));
                continue;
            }
            if updates == trace.frames[first].ticks {
                continue;
            }
            if steps[step].duration >= 128 || !self.metadata_cells.is_empty() {
                return Err(Error::Invalid(format!(
                    "{source} decoded program byte {byte}, frames {frames:?} change a fixed control or metadata token"
                )));
            }
            steps[step].duration = match updates {
                1..=127 => updates as u8,
                256 => 0,
                _ => {
                    return Err(Error::Invalid(format!(
                        "{source} decoded program byte {byte}, frames {frames:?} cannot store {updates} updates"
                    )));
                }
            };
        }
        if !conflicts.is_empty() {
            return Err(Error::Conflict(format!(
                "conflicting APNG delays at {}",
                conflicts.join(", ")
            )));
        }
        Ok(steps)
    }

    pub fn trace(&self, start: usize, mode: PlaybackMode) -> Result<Trace> {
        let mut state = self.start(start)?;
        let mut seen = std::collections::BTreeMap::new();
        let mut frames = Vec::new();
        loop {
            if let Some(first) = seen.insert((state.cursor, state.step), frames.len()) {
                return Ok(Trace {
                    frames,
                    repeat_from: Some(first),
                });
            }
            let ticks = u16::from(state.remaining.wrapping_sub(1)) + 1;
            let (step, cell_offset, cursor) = (state.step, state.cell, state.cursor());
            state.remaining = 1;
            let event = state.advance(mode)?;
            frames.push(Frame {
                step,
                cell_offset,
                ticks,
                cursor,
                boundary: event.boundary,
            });
            if event.stopped {
                return Ok(Trace {
                    frames,
                    repeat_from: None,
                });
            }
        }
    }
}

#[derive(Debug)]
pub struct Playback<'a> {
    program: &'a Program,
    step: usize,
    cursor: usize,
    remaining: u8,
    cell: usize,
    stopped: bool,
}

impl Playback<'_> {
    /// Program-relative byte cursor measured from the first step pair.
    /// Direction changes retain this cursor, as the original consumers do.
    pub fn cursor(&self) -> usize {
        self.cursor * 2
    }

    /// One consumer update, whose frequency depends on the game caller.
    /// The unsigned counter wraps: a fetched zero duration lasts 256 updates.
    pub fn advance(&mut self, mode: PlaybackMode) -> Result<Advance> {
        if self.stopped && mode == PlaybackMode::ForwardStop {
            return Ok(Advance {
                refreshed: false,
                boundary: true,
                stopped: true,
            });
        }
        self.stopped = false;
        self.remaining = self.remaining.wrapping_sub(1);
        if self.remaining != 0 {
            return Ok(Advance {
                refreshed: false,
                boundary: false,
                stopped: false,
            });
        }
        let mut target = self.cursor;
        let mut boundary = false;
        let next_cursor;
        if mode == PlaybackMode::ReverseLoop {
            if target == 0 {
                target = self.program.steps.len();
                boundary = true;
            }
            target -= 1;
            next_cursor = target;
        } else if target == self.program.steps.len() {
            if mode == PlaybackMode::ForwardStop {
                self.remaining = 1;
                self.stopped = true;
                return Ok(Advance {
                    refreshed: false,
                    boundary: true,
                    stopped: true,
                });
            }
            target = 0;
            boundary = true;
            next_cursor = 1;
        } else {
            let token = self.program.steps[target];
            if token.duration >= 0x80 {
                target = usize::from(token.operand);
                boundary = true;
            }
            next_cursor = target + 1;
        }
        let (remaining, cell) = self.program.fetch(target)?;
        self.remaining = remaining;
        self.cell = cell;
        self.step = target;
        self.cursor = next_cursor;
        Ok(Advance {
            refreshed: true,
            boundary,
            stopped: false,
        })
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn retime_preserves_zero_encoding_and_control_targets() {
        let source = [1, 3, 1, 0, 0, 0, 128, 1, 2, 0, 0];
        let program = decode(&source, 0, source.len()).unwrap();
        let trace = program.trace(0, PlaybackMode::ForwardLoop).unwrap();
        assert_eq!(trace.repeat_from, Some(1));
        assert_eq!(trace.frames[1].ticks, 256);
        let steps = program.retime(&trace, &[256, 1], "example.emi").unwrap();
        let edited = encode_steps(&source, 0, source.len(), &steps).unwrap();
        assert_eq!(edited, [1, 3, 0, 0, 1, 0, 128, 1, 2, 0, 0]);
        for ticks in [0, 128, 255, 257] {
            assert!(program.retime(&trace, &[ticks, 1], "example.emi").is_err());
        }
    }

    #[test]
    fn directly_fetched_control_durations_are_immutable() {
        let source = [1, 1, 128, 0, 2, 0, 0];
        let program = decode(&source, 0, source.len()).unwrap();
        let trace = program.trace(0, PlaybackMode::ForwardStop).unwrap();
        assert_eq!(trace.frames[0].ticks, 128);
        assert!(program.retime(&trace, &[129], "example.emi").is_err());
        assert_eq!(
            program.retime(&trace, &[128], "example.emi").unwrap(),
            program.steps()
        );
    }

    #[test]
    fn repeated_duration_edits_must_include_unchanged_slots() {
        let source = [1, 1, 4, 0, 2, 0, 0];
        let program = decode(&source, 0, source.len()).unwrap();
        let trace = program.trace(0, PlaybackMode::ReverseLoop).unwrap();
        assert_eq!(trace.frames.len(), 2);
        let conflict = program.retime(&trace, &[4, 5], "example.emi").unwrap_err();
        assert!(matches!(conflict, Error::Conflict(_)));
        assert!(conflict.to_string().contains("frames [0, 1]"));
        assert!(conflict.to_string().contains("example.emi"));
        assert!(conflict.to_string().contains("byte 2"));
        assert_eq!(
            program.retime(&trace, &[5, 5], "example.emi").unwrap()[0].duration,
            5
        );
    }
}
