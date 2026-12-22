//! Byte-based analysis of verified text and its allocations.

use crate::catalog::{Layout, Selection, Source};
use serde::{Deserialize, Serialize};
use std::path::Path;

use serde_json::{Value, json};

use crate::models::{Error, Result, TextClass, command_for};

enum Encoding {
    Ascii,
    GameLiteral,
    Inline,
}

fn literal_report(
    document: impl serde::Serialize,
    field: &str,
    data: &[u8],
    encoding: Encoding,
    terminator_bytes: usize,
) -> Result<Value> {
    let mut report =
        serde_json::to_value(document).map_err(|error| Error::invalid(error.to_string()))?;
    let source_schema = report["schema"].take();
    report["schema"] = json!("bof3.text-analysis/v1");
    report["source_schema"] = source_schema;
    report["encoding"] = json!(match encoding {
        Encoding::Ascii => "ascii",
        Encoding::GameLiteral => "game-literal",
        Encoding::Inline => "per-string",
    });
    let rows = report[field]
        .as_array_mut()
        .ok_or_else(|| Error::invalid("literal analysis has no allocations".into()))?;
    for row in rows {
        let number = |name: &str| -> Result<usize> {
            row[name]
                .as_u64()
                .and_then(|value| usize::try_from(value).ok())
                .ok_or_else(|| Error::invalid(format!("invalid analysis {name}")))
        };
        let offset = number("file_offset")?;
        let capacity = number("capacity")?;
        let inline_codec: Option<crate::inline::Codec> = if matches!(encoding, Encoding::Inline) {
            Some(
                serde_json::from_value(row["codec"].clone())
                    .map_err(|error| Error::invalid(error.to_string()))?,
            )
        } else {
            None
        };
        let length_bytes = inline_codec.map_or(0, crate::inline::Codec::length_bytes);
        let terminator_bytes =
            inline_codec.map_or(terminator_bytes, crate::inline::Codec::terminator_bytes);
        let maximum = capacity
            .checked_sub(terminator_bytes + length_bytes)
            .ok_or_else(|| Error::invalid("analysis allocation cannot hold its metadata".into()))?;
        let text = row["text"]
            .as_str()
            .ok_or_else(|| Error::invalid("literal analysis has no text".into()))?;
        let mut max_formatted_size = None;
        let encoded_size = match encoding {
            Encoding::Ascii => {
                let codec: crate::executable::Codec = serde_json::from_value(row["codec"].clone())
                    .map_err(|error| Error::invalid(error.to_string()))?;
                max_formatted_size = codec.max_formatted_size(text)?;
                codec.encode(text, maximum)?.len()
            }
            Encoding::GameLiteral => crate::records::encode_name(text, maximum)?.len(),
            Encoding::Inline => {
                let codec =
                    inline_codec.ok_or_else(|| Error::invalid("missing inline codec".into()))?;
                max_formatted_size = codec.max_formatted_size(text)?;
                codec.encode(text, maximum)?.len()
            }
        };
        let remaining = maximum
            .checked_sub(encoded_size)
            .ok_or_else(|| Error::invalid("analysis text exceeds its allocation".into()))?;
        let commands = if let Some(codec) = inline_codec {
            serde_json::to_value(codec.commands(text, maximum)?)
                .map_err(|error| Error::invalid(error.to_string()))?
        } else {
            json!([])
        };
        let bytes = offset
            .checked_add(capacity)
            .and_then(|end| data.get(offset..end))
            .ok_or_else(|| Error::invalid("analysis allocation escapes source bytes".into()))?;
        row["encoded_size"] = json!(encoded_size);
        row["max_encoded_size"] = json!(maximum);
        row["required_terminator_bytes"] = json!(terminator_bytes);
        row["required_length_bytes"] = json!(length_bytes);
        row["remaining_capacity"] = json!(remaining);
        row["original_bytes"] = json!(
            bytes
                .iter()
                .map(|byte| format!("{byte:02x}"))
                .collect::<String>()
        );
        row["commands"] = commands;
        if let Some(limit) = inline_codec.and_then(|codec| codec.max_nonblank_glyphs(maximum)) {
            row["max_nonblank_glyphs"] = json!(limit);
        }
        if let Some(size) = max_formatted_size {
            row["max_formatted_size"] = json!(size);
        }
    }
    Ok(report)
}

/// Summarize all layouts with the command's versioned analysis fields.
///
/// # Errors
/// Returns an error if a container, allocation or command is invalid.
pub fn report(source: Source<'_>) -> Result<Value> {
    let data = source.bytes();
    let path = Path::new(source.name());
    if crate::executable::is_executable(data) {
        return literal_report(
            crate::executable::extract(path, data)?,
            "strings",
            data,
            Encoding::Ascii,
            1,
        );
    }
    let record_entries = if crate::records::supports(data) {
        vec![literal_report(
            crate::records::extract(path, data)?,
            "names",
            data,
            Encoding::GameLiteral,
            0,
        )?]
    } else {
        Vec::new()
    };
    let mut entries = Vec::new();
    let mut inline_entries = Vec::new();
    let mut monster_entries = Vec::new();
    for (entry, payload) in crate::lexagraph::entries(data)? {
        if crate::monsters::supports(entry, payload) {
            monster_entries.push(literal_report(
                crate::monsters::extract(path, data, entry, payload)?,
                "names",
                data,
                Encoding::GameLiteral,
                0,
            )?);
            continue;
        }
        if crate::inline::supports(data, entry, payload) {
            inline_entries.push(literal_report(
                crate::inline::extract(path, data, entry, payload)?,
                "strings",
                data,
                Encoding::Inline,
                1,
            )?);
            continue;
        }
        let Some(class) = TextClass::from_load_argument(entry.ram_ptr) else {
            continue;
        };
        let section = crate::extract::parse_section(payload)?;
        let mut rows = Vec::new();
        for bank in &section.banks {
            for row in &bank.rows {
                let mut commands = Vec::new();
                let mut ends = Vec::new();
                let mut at = 0;
                while at < row.encoded.len() {
                    let byte = row.encoded[at];
                    if let Some(command) = command_for(byte) {
                        let width = command.width(row.encoded.get(at + 1).copied());
                        if at + 1 + width <= row.encoded.len() {
                            commands.push(json!({"offset": at, "code": byte, "name": command.name, "operands": &row.encoded[at+1..at+1+width]}));
                            if byte == 0 {
                                ends.push(at);
                            }
                            at += width + 1;
                            continue;
                        }
                    }
                    at += 1;
                }
                let shared: Vec<_> = bank
                    .rows
                    .iter()
                    .filter(|other| row.span.is_some() && other.span == row.span)
                    .map(|other| other.number)
                    .collect();
                let segments: Vec<_> = ends.windows(2).filter_map(|pair| {
                    let start = pair[0] + 1;
                    let end = pair[1];
                    (end > start).then(|| json!({"offset": start, "length": end-start, "text": crate::command::deserialize(&row.encoded[start..end])}))
                }).collect();
                let text = crate::command::deserialize(&row.encoded);
                let encoded_size = crate::syntax::check_row(&text)?.len();
                rows.push(json!({
                    "bank": bank.index, "row": row.number,
                    "archive_offset": row.span.map(|(start, _)| entry.offset + bank.start + start),
                    "payload_offset": row.span.map(|(start, _)| bank.start + start),
                    "capacity": row.span.map_or(0, |(start, end)| end-start),
                    "encoded_size": encoded_size, "text": text,
                    "commands": commands, "terminator_offsets": ends,
                    "trailing_string_segments": segments,
                    "trailing_segments_note": "structural strings after a terminator; consumer evidence determines option semantics",
                    "shared_rows": shared,
                }));
            }
        }
        entries.push(json!({"entry": entry.index, "class": class, "offset": entry.offset, "size": entry.size, "rows": rows}));
    }
    Ok(
        json!({"schema": "bof3.text-analysis/v1", "archive": path.to_string_lossy(), "archive_sha256": crate::digest::sha256_hex(data), "scope": "verified EMI banks, inline allocations and record-name fields", "entries": entries, "record_entries": record_entries, "inline_entries": inline_entries, "monster_entries": monster_entries}),
    )
}

/// A source-verified executable reference.
#[derive(Debug, Deserialize, Eq, PartialEq, Serialize)]
#[serde(tag = "kind", rename_all = "kebab-case", deny_unknown_fields)]
pub enum Reference {
    PointerWord {
        address: u32,
    },
    AddressPair {
        upper: u32,
        lower: u32,
        calls: Vec<u32>,
    },
}

/// An instruction or pointer that addresses a literal allocation.
#[derive(Debug, Serialize, Deserialize)]
#[serde(untagged)]
pub enum ReferenceSite {
    /// An inline pointer address.
    Inline(u32),
    /// A pointer word or instruction pair in an executable.
    Executable(Reference),
}

/// A complete command and its row-relative byte position.
#[derive(Debug, Serialize, Deserialize)]
pub struct Command {
    /// Offset of the command byte.
    pub offset: usize,
    /// Opcode or glyph byte.
    pub code: u8,
    /// The documented token name.
    pub name: String,
    /// Original operand bytes, including embedded NUL bytes.
    #[serde(default)]
    pub operands: Vec<u8>,
    /// Atlas index when the glyph uses a lookup table.
    pub glyph_index: Option<u8>,
    /// Texture coordinates for a known atlas index.
    pub uv: Option<[u8; 2]>,
}

/// A structural string after a terminator. Its consumer determines choice semantics.
#[derive(Debug, Serialize, Deserialize)]
pub struct Segment {
    /// Byte offset within the parent row.
    pub offset: usize,
    /// Encoded length before its terminator.
    pub length: usize,
    /// Editable spelling of the trailing string.
    pub text: String,
}

/// One row or literal allocation.
#[derive(Debug, Serialize, Deserialize)]
pub struct Row {
    /// Zero-based bank index or none for a literal.
    pub bank: Option<usize>,
    /// One-based bank row or zero-based allocation number.
    pub row: usize,
    /// Absolute start of the allocated bytes. Empty bank slots have no offset.
    #[serde(alias = "archive_offset")]
    pub file_offset: Option<usize>,
    /// Full allocation size in bytes.
    pub capacity: usize,
    /// Current encoded size in bytes.
    pub encoded_size: usize,
    /// Editable spelling.
    pub text: String,
    /// Commands with their operands and row-relative offsets.
    pub commands: Vec<Command>,
    /// Positions of complete terminators in a bank row.
    #[serde(default)]
    pub terminator_offsets: Vec<usize>,
    /// Structural trailing strings, including choice labels.
    #[serde(default)]
    pub trailing_string_segments: Vec<Segment>,
    /// Every bank slot using the same allocation.
    #[serde(default)]
    pub shared_rows: Vec<usize>,
    /// Original references for literal fields.
    #[serde(default)]
    pub references: Vec<ReferenceSite>,
    /// Literal encoding when the document identifies one.
    pub codec: Option<String>,
    /// Mandatory trailing bytes for a literal.
    pub required_terminator_bytes: Option<usize>,
    /// Mandatory length bytes for a literal.
    pub required_length_bytes: Option<usize>,
}

/// A source-bound view of one checked selection.
#[derive(Debug, Serialize)]
pub struct Analysis {
    /// Versioned report identifier.
    pub schema: &'static str,
    /// Logical source name.
    pub source: String,
    /// SHA-256 over the complete file.
    pub source_sha256: String,
    /// Selected layout.
    pub layout: Layout,
    /// EMI entry if present.
    pub entry: Option<usize>,
    /// Allocations in document order.
    pub rows: Vec<Row>,
}

/// Analyze the selected bank, row or literal layout.
///
/// # Errors
/// Fails if the source cannot reproduce the checked allocation.
pub fn analyze(selection: &Selection<'_>) -> Result<Analysis> {
    let source = selection.source();
    let mut value = report(source)?;
    let (key, field) = match selection.layout() {
        Layout::Dialogue | Layout::Battle => ("entries", "rows"),
        Layout::RecordNames => ("record_entries", "names"),
        Layout::MonsterNames => ("monster_entries", "names"),
        Layout::Inline => ("inline_entries", "strings"),
        Layout::ExecutableAscii => ("", "strings"),
        Layout::Heuristic => {
            return Err(Error::new(
                crate::ErrorKind::Unverified,
                "heuristic text has no verified row",
            ));
        }
    };
    let document = if let Some(entry) = selection.entry() {
        value[key]
            .as_array_mut()
            .and_then(|entries| entries.iter_mut().find(|item| item["entry"] == entry))
            .ok_or_else(|| Error::invalid("selected entry missing from analysis".into()))?
    } else {
        &mut value
    };
    let allocations = document[field]
        .as_array_mut()
        .ok_or_else(|| Error::invalid("analysis has no rows".into()))?;
    let mut rows = Vec::new();
    for (index, value) in allocations.iter_mut().enumerate() {
        if field != "rows" {
            value["row"] = json!(index);
        }
        if selection.bank().is_some_and(|bank| value["bank"] != bank)
            || selection.row().is_some_and(|row| value["row"] != row)
        {
            continue;
        }
        rows.push(serde_json::from_value(value.take())?);
    }
    Ok(Analysis {
        schema: "bof3.text-selection/v1",
        source: source.name().to_owned(),
        source_sha256: source.sha256(),
        entry: selection.entry(),
        layout: selection.layout(),
        rows,
    })
}
