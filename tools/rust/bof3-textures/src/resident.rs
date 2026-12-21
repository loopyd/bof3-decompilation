//! Resident programs at SLUS_004.22@0x8014D878 and cells at 0x8014C6F8.

use std::collections::{BTreeMap, BTreeSet};

use serde::{Deserialize, Serialize};

use crate::{
    Error, Result, animation,
    cell::{self, Cell},
};

pub const SCHEMA: &str = "bof3.resident-animation/v5";
const MAX_PROGRAMS: usize = 65_536;

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Info {
    #[serde(default, skip_serializing_if = "Vec::is_empty")]
    pub preserved: Vec<crate::area::Span>,
    pub groups: usize,
    pub program_indices: usize,
    pub unique_programs: usize,
    pub decoded_programs: usize,
    pub menu_symbols: usize,
    pub unresolved_programs: usize,
    pub cells: usize,
    pub parts: usize,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Sequence {
    pub offset: usize,
    pub end: usize,
    pub steps: Vec<animation::Step>,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(tag = "status", rename_all = "kebab-case", deny_unknown_fields)]
pub enum Program {
    Decoded(Sequence),
    MenuSymbol {
        offset: usize,
        end: usize,
        cell_offset: usize,
        initial: animation::Step,
        unused_pair: [u8; 2],
    },
    Unresolved {
        offset: usize,
        end: usize,
        reason: String,
    },
}

#[derive(Clone, Debug, PartialEq, Eq, Serialize)]
#[serde(tag = "consumer", rename_all = "kebab-case")]
pub enum Display {
    Menu { cell_offset: usize },
    Playback(animation::Trace),
}

impl Program {
    pub fn display(
        &self,
        source: &[u8],
        cursor: u16,
        mode: animation::PlaybackMode,
    ) -> Result<Display> {
        if cursor & 1 != 0 {
            return Err(invalid("initial cursor must start at a token pair"));
        }
        if let Self::MenuSymbol {
            offset,
            cell_offset,
            ..
        } = self
        {
            if cursor != 0
                || source.get(*offset..*cell_offset) != Some(&[1, 2, 1, 0, 1, 1, 2, 0][..])
            {
                return Err(invalid("invalid static menu selection"));
            }
            return Ok(Display::Menu {
                cell_offset: *cell_offset,
            });
        }
        let s = self.sequence()?;
        let program = animation::decode(source, s.offset, s.end)?;
        if program.steps() != s.steps {
            return Err(invalid("resident sequence disagrees with bytes"));
        }
        Ok(Display::Playback(
            program.trace(usize::from(cursor / 2), mode)?,
        ))
    }

    pub fn offset(&self) -> usize {
        match self {
            Self::Decoded(sequence) => sequence.offset,
            Self::MenuSymbol { offset, .. } | Self::Unresolved { offset, .. } => *offset,
        }
    }

    pub fn end(&self) -> usize {
        match self {
            Self::Decoded(sequence) => sequence.end,
            Self::MenuSymbol { end, .. } | Self::Unresolved { end, .. } => *end,
        }
    }

    pub fn sequence(&self) -> Result<&Sequence> {
        match self {
            Self::Decoded(sequence) => Ok(sequence),
            Self::MenuSymbol { .. } => Err(invalid(
                "the menu queues only the initial cell, without advancing the program",
            )),
            Self::Unresolved { offset, reason, .. } => Err(invalid(&format!(
                "program at byte {offset} is unresolved: {reason}"
            ))),
        }
    }
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Group {
    pub offset: usize,
    pub terminal_offset: Option<usize>,
    pub programs: Vec<Program>,
}

#[derive(Clone, Debug, Deserialize, Serialize, PartialEq, Eq)]
#[serde(deny_unknown_fields)]
pub struct Document {
    pub schema: String,
    pub groups: Vec<Group>,
    pub cells: Vec<Cell>,
}

#[derive(Clone, Debug, PartialEq, Eq, Serialize, Deserialize)]
#[serde(tag = "kind", rename_all = "kebab-case", deny_unknown_fields)]
pub enum Startup {
    RetainedGroup,
    Unchecked {
        lookup: usize,
        destination: usize,
        first_pair: Option<[u8; 2]>,
        reference: Option<usize>,
        cell: Option<usize>,
    },
}

impl Startup {
    pub(crate) fn read(bank: &[u8], lookup: usize, destination: usize) -> Result<Self> {
        let mut reference = None;
        let mut cell = None;
        let mut first_pair = None;
        if destination < bank.len() {
            let b = crate::area::bytes(bank, destination, 4)?;
            let table = destination + 2 + 2 * usize::from(b[1]);
            let position = table + 2 * usize::from(b[3]);
            reference = Some(position);
            first_pair = Some([b[2], b[3]]);
            if position < bank.len() {
                cell = Some(table + crate::area::half(bank, position)?);
            }
        }
        Ok(Self::Unchecked {
            lookup,
            destination,
            first_pair,
            reference,
            cell,
        })
    }

    pub(crate) fn description(&self) -> String {
        let Self::Unchecked {
            destination,
            reference,
            cell,
            ..
        } = self
        else {
            return "Retained group.".into();
        };
        match (reference, cell) {
            (Some(p), Some(c)) => format!(
                "The temporary header at {destination:#x} reads a halfword at {p:#x} and computes cell address {:#010x}.",
                0x800d3800usize + c
            ),
            _ => format!(
                "The computed read at {:#010x} is beyond this payload. Type 0 leaves those RAM bytes unchanged.",
                0x800d3800usize + reference.unwrap_or(*destination)
            ),
        }
    }
}

impl Info {
    pub(crate) fn retain(&mut self, read: &Startup) {
        if let Startup::Unchecked {
            lookup,
            destination,
            first_pair,
            reference,
            cell,
        } = read
        {
            let mut retain = |offset, size| self.preserved.push(crate::area::Span { offset, size });
            retain(*lookup, 2);
            if first_pair.is_some() {
                retain(*destination + 1, 3);
            }
            if let (Some(at), Some(_)) = (reference, cell) {
                retain(*at, 2);
            }
            self.preserved.sort();
            self.preserved.dedup();
        }
    }

    pub(crate) fn check_reads(&self, source: &[u8], edited: &[u8]) -> Result<()> {
        for span in &self.preserved {
            if crate::area::bytes(source, span.offset, span.size)?
                != crate::area::bytes(edited, span.offset, span.size)?
            {
                return Err(invalid(
                    "edit changes bytes shared with an unchecked initial selector",
                ));
            }
        }
        Ok(())
    }
}

impl Document {
    pub(crate) fn reverse_limits(&self, source: &[u8]) -> Result<usize> {
        let mut direct = BTreeSet::new();
        for p in self.groups.iter().flat_map(|g| &g.programs) {
            if let Program::Decoded(seq) = p {
                let cells = *source
                    .get(seq.offset)
                    .ok_or_else(|| invalid("missing program header"))?;
                if seq
                    .steps
                    .iter()
                    .any(|s| s.duration >= 128 && s.operand >= cells)
                {
                    direct.insert(seq.offset);
                }
            }
        }
        Ok(direct.len())
    }

    pub fn info(&self) -> Info {
        Info {
            preserved: Vec::new(),
            groups: self.groups.len(),
            program_indices: self.groups.iter().map(|group| group.programs.len()).sum(),
            unique_programs: self
                .groups
                .iter()
                .flat_map(|group| group.programs.iter().map(Program::offset))
                .collect::<BTreeSet<_>>()
                .len(),
            decoded_programs: self
                .groups
                .iter()
                .flat_map(|group| &group.programs)
                .filter_map(|program| match program {
                    Program::Decoded(sequence) => Some(sequence.offset),
                    _ => None,
                })
                .collect::<BTreeSet<_>>()
                .len(),
            menu_symbols: self
                .groups
                .iter()
                .flat_map(|group| &group.programs)
                .filter(|p| matches!(p, Program::MenuSymbol { .. }))
                .map(Program::offset)
                .collect::<BTreeSet<_>>()
                .len(),
            unresolved_programs: self
                .groups
                .iter()
                .flat_map(|group| &group.programs)
                .filter_map(|program| match program {
                    Program::Unresolved { offset, .. } => Some(*offset),
                    _ => None,
                })
                .collect::<BTreeSet<_>>()
                .len(),
            cells: self.cells.len(),
            parts: self.cells.iter().map(|cell| cell.parts.len()).sum(),
        }
    }
}

fn invalid(reason: &str) -> Error {
    Error::Codec(format!("resident animation: {reason}"))
}

fn extent(offset: usize, starts: &BTreeSet<usize>, end: usize) -> usize {
    starts.range((offset + 1)..).next().copied().unwrap_or(end)
}

fn decode_sequence(
    source: &[u8],
    offset: usize,
    end: usize,
) -> Result<(Sequence, BTreeMap<usize, Cell>)> {
    let program = animation::decode(source, offset, end)?;
    program.start(0)?;
    for token in program
        .steps()
        .iter()
        .filter(|token| token.duration >= 0x80)
    {
        program.start(usize::from(token.operand))?;
    }
    let mut cells = BTreeMap::new();
    cell::decode_cells(source, offset, end, &program, &mut cells)?;
    Ok((
        Sequence {
            offset,
            end,
            steps: program.steps().to_vec(),
        },
        cells,
    ))
}

/// Recognize the first-offset-delimited resident table variant, within 1 MiB.
/// Preserve table order, repeated program pointers, cell extents and opaque bits.
pub fn decode(source: &[u8]) -> Result<Document> {
    if source.len() > 1024 * 1024 {
        return Err(invalid("source exceeds 1 MiB"));
    }
    let first = source
        .get(..4)
        .ok_or_else(|| invalid("missing group table"))?;
    let first = u32::from_le_bytes(first.try_into().unwrap()) as usize;
    if first == 0 || !first.is_multiple_of(4) || first / 4 > MAX_PROGRAMS {
        return Err(invalid("invalid group table extent"));
    }
    let table = source
        .get(..first)
        .ok_or_else(|| invalid("truncated group table"))?;
    let offsets: Vec<_> = table
        .as_chunks::<4>()
        .0
        .iter()
        .map(|bytes| u32::from_le_bytes(*bytes) as usize)
        .collect();
    if offsets
        .iter()
        .any(|offset| *offset < first || *offset >= source.len())
    {
        return Err(invalid("group pointer exceeds its payload extent"));
    }
    let starts: BTreeSet<_> = offsets.iter().copied().collect();
    let mut groups = Vec::new();
    let mut cells = BTreeMap::new();
    let mut total = 0;
    for offset in offsets {
        let end = extent(offset, &starts, source.len());
        let bytes = source
            .get(offset..end)
            .ok_or_else(|| invalid("invalid group extent"))?;
        let header = bytes
            .get(..2)
            .ok_or_else(|| invalid("missing program table"))?;
        let first = usize::from(u16::from_le_bytes(header.try_into().unwrap()));
        if first == 0 || !first.is_multiple_of(2) || first / 2 > 256 {
            return Err(invalid("program table exceeds its byte selector"));
        }
        total += first / 2;
        if total > MAX_PROGRAMS {
            return Err(invalid("more than 65536 program indices"));
        }
        let table = bytes
            .get(..first)
            .ok_or_else(|| invalid("truncated program table"))?;
        let mut offsets: Vec<_> = table
            .as_chunks::<2>()
            .0
            .iter()
            .map(|bytes| offset + usize::from(u16::from_le_bytes(*bytes)))
            .collect();
        let terminal_offset = if offset == 4
            && end == source.len()
            && offsets.len() > 1
            && offsets.last() == Some(&end)
        {
            offsets.pop()
        } else {
            None
        };
        if offsets
            .iter()
            .any(|start| *start < offset + first || *start >= end)
        {
            return Err(invalid("program pointer exceeds its group extent"));
        }
        let starts: BTreeSet<_> = offsets.iter().copied().collect();
        let mut programs = Vec::new();
        for (slot, offset) in offsets.into_iter().enumerate() {
            let end = extent(offset, &starts, end);
            if groups.len() == 2
                && matches!(slot, 18 | 19)
                && matches!((offset, end), (3664, 3678) | (3678, 3692))
                && source.len() == 3692
                && source[..12] == [12, 0, 0, 0, 0, 7, 0, 0, 176, 10, 0, 0]
                && source[offset..offset + 9] == [1, 2, 1, 0, 1, 1, 2, 0, 1]
            {
                let cell_offset = offset + 8;
                cells.insert(cell_offset, cell::decode_cell(source, cell_offset, end)?);
                programs.push(Program::MenuSymbol {
                    offset,
                    end,
                    cell_offset,
                    initial: animation::Step {
                        duration: 1,
                        operand: 0,
                    },
                    unused_pair: [1, 1],
                });
                continue;
            }
            match decode_sequence(source, offset, end) {
                Ok((sequence, decoded_cells)) => {
                    for (address, cell) in decoded_cells {
                        if cells
                            .get(&address)
                            .is_some_and(|existing| existing != &cell)
                        {
                            return Err(invalid(
                                "aliased cells disagree on their allocation or contents",
                            ));
                        }
                        cells.insert(address, cell);
                    }
                    programs.push(Program::Decoded(sequence));
                }
                Err(error) => programs.push(Program::Unresolved {
                    offset,
                    end,
                    reason: error.to_string(),
                }),
            }
        }
        groups.push(Group {
            offset,
            terminal_offset,
            programs,
        });
    }
    let cells: Vec<_> = cells.into_values().collect();
    if groups
        .iter()
        .flat_map(|g| &g.programs)
        .any(|p| matches!(p, Program::MenuSymbol { .. }))
    {
        crate::battle_resident::validate_cells(&cells)?;
    }
    Ok(Document {
        schema: SCHEMA.into(),
        groups,
        cells,
    })
}

/// Resolve the resident branch at SLUS_004.22@0x8014D878 before initialization.
/// The caller must bind source to the base at 0x801459F0 and supply the same
/// entity's u16 group at +0x2C and byte program at +0x4B. No direction is inferred.
pub fn select(source: &[u8], group_index: u16, program_index: u8) -> Result<Program> {
    let document = decode(source)?;
    let group = document
        .groups
        .get(usize::from(group_index))
        .ok_or_else(|| invalid(&format!("selected group {group_index} exceeds its table")))?;
    let program = group
        .programs
        .get(usize::from(program_index))
        .ok_or_else(|| {
            invalid(&format!(
                "selected program {program_index} exceeds group {group_index}'s table"
            ))
        })?;
    if matches!(program, Program::Unresolved { .. }) {
        program.sequence()?;
    }
    Ok(program.clone())
}

/// Change existing forward step pairs and cell records. Unchanged program aliases
/// do not override edits; changed aliases must agree on the complete step list.
pub fn encode(source: &[u8], edited: &Document) -> Result<Vec<u8>> {
    let original = decode(source)?;
    if edited.schema != SCHEMA || edited.groups.len() != original.groups.len() {
        return Err(invalid("edit changes the schema or group allocation"));
    }
    let mut edits = crate::aliases::Aliases::new();
    let mut output = source.to_vec();
    let mut tables = BTreeMap::new();
    for (group_index, (group, raw)) in edited.groups.iter().zip(&original.groups).enumerate() {
        if group.offset != raw.offset
            || group.terminal_offset != raw.terminal_offset
            || group.programs.len() != raw.programs.len()
        {
            return Err(invalid("edit changes a group or program table"));
        }
        let mut available: BTreeMap<_, Vec<_>> = BTreeMap::new();
        for p in &raw.programs {
            available.entry(p.offset()).or_default().push(p);
        }
        for (program_index, (program, slot)) in group.programs.iter().zip(&raw.programs).enumerate()
        {
            let raw = available
                .get_mut(&program.offset())
                .and_then(Vec::pop)
                .ok_or_else(|| invalid("use a permutation of programs from the same group"))?;
            if program.offset() != slot.offset() {
                let compatible = match (slot, raw) {
                    (Program::Decoded(a), Program::Decoded(b)) => a.steps.len() == b.steps.len(),
                    (Program::MenuSymbol { .. }, Program::MenuSymbol { .. }) => true,
                    _ => false,
                };
                if program_index == 0 || !compatible {
                    return Err(invalid(
                        "keep slot zero fixed and swap only equal-length sequences or menu symbols",
                    ));
                }
            }
            let relative = u16::try_from(raw.offset() - group.offset)
                .map_err(|_| invalid("program exceeds relative offset range"))?
                .to_le_bytes();
            let at = group.offset + 2 * program_index;
            if tables
                .insert(at, relative)
                .is_some_and(|other| other != relative)
            {
                return Err(Error::Conflict(format!(
                    "resident selector aliases disagree at byte {at}"
                )));
            }
            if program.end() != raw.end() {
                return Err(invalid("edit changes a program allocation"));
            }
            let (Program::Decoded(program), Program::Decoded(raw)) = (program, raw) else {
                if program != raw {
                    return Err(invalid(
                        "menu symbols and unresolved program metadata are immutable",
                    ));
                }
                continue;
            };
            if program.steps == raw.steps {
                continue;
            }
            edits.add(
                program.offset,
                program,
                format!("group-{group_index}/program-{program_index}"),
            );
        }
    }
    let edits = edits.finish("resident program")?;
    for (at, value) in tables {
        output[at..at + 2].copy_from_slice(&value);
    }
    cell::encode_cells(&mut output, &original.cells, &edited.cells)?;
    for program in edits.values() {
        let encoded = animation::encode_steps(source, program.offset, program.end, &program.steps)?;
        let start = program.offset + 2;
        let end = start + program.steps.len() * 2;
        output[start..end].copy_from_slice(&encoded[start..end]);
    }
    for program in original.groups.iter().flat_map(|group| &group.programs) {
        match program {
            Program::Decoded(sequence) => animation::decode(source, sequence.offset, sequence.end)?
                .validate_preserved(source, &output)?,
            Program::MenuSymbol {
                offset,
                cell_offset,
                ..
            } => {
                if source[*offset..*cell_offset] != output[*offset..*cell_offset] {
                    return Err(invalid("edit changes a fixed menu selector"));
                }
            }
            Program::Unresolved { offset, end, .. } => {
                if source[*offset..*end] != output[*offset..*end] {
                    return Err(invalid(
                        "edit overlaps an unresolved program's immutable source extent",
                    ));
                }
            }
        }
    }
    decode(&output)?;
    Ok(output)
}
