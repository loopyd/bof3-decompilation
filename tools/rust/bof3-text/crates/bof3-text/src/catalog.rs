//! Select supported layouts from caller-owned sources.

use std::collections::BTreeMap;
use std::path::Path;

use serde::{Deserialize, Serialize};

pub use crate::models::TextClass;
use crate::models::{Entry, invalid};
pub use crate::query::IndexedEntry;
use crate::{
    Error, ErrorKind, Result, digest::sha256_hex, executable, extract, inline, lexagraph, monsters,
    query, records,
};

/// One logical source and its complete original contents. The name is never opened.
#[derive(Clone, Copy, Debug)]
pub struct Source<'a> {
    pub(crate) name: &'a str,
    pub(crate) bytes: &'a [u8],
}

impl<'a> Source<'a> {
    /// Borrow one input. Keep this name unchanged across export and repack.
    ///
    /// # Errors
    /// An empty name or an embedded NUL is invalid.
    pub fn new(name: &'a str, bytes: &'a [u8]) -> Result<Self> {
        if name.is_empty() || name.contains('\0') {
            return invalid("source name must be nonempty and contain no NUL");
        }
        Ok(Self { name, bytes })
    }

    /// The logical identifier used in source-bound documents.
    #[must_use]
    pub fn name(self) -> &'a str {
        self.name
    }

    /// The complete immutable source.
    #[must_use]
    pub fn bytes(self) -> &'a [u8] {
        self.bytes
    }

    /// SHA-256 of the complete original source.
    #[must_use]
    pub fn sha256(self) -> String {
        sha256_hex(self.bytes)
    }

    /// Whether the bytes begin with a PS-X executable header.
    #[must_use]
    pub fn is_executable(self) -> bool {
        executable::is_executable(self.bytes)
    }
}

pub(crate) fn by_name<'a>(sources: &[Source<'a>]) -> Result<BTreeMap<&'a str, &'a [u8]>> {
    let mut unique = BTreeMap::new();
    for source in sources {
        if unique.insert(source.name, source.bytes).is_some() {
            return Err(Error::new(
                ErrorKind::Ambiguous,
                format!("duplicate source {}", source.name),
            )
            .at_source(source.name, None));
        }
    }
    Ok(unique)
}

/// Supported layout discriminators. A heuristic observation has no verified selection.
#[derive(Debug, Clone, Copy, Eq, PartialEq, Serialize, Deserialize)]
#[serde(rename_all = "kebab-case")]
pub enum Layout {
    /// Area text in a pointer bank.
    Dialogue,
    /// Battle and system text in pointer banks.
    Battle,
    /// Source-qualified overlay strings.
    Inline,
    /// Equipment and ability names.
    RecordNames,
    /// Encounter template names.
    MonsterNames,
    /// US executable messages.
    ExecutableAscii,
    /// Unverified scanner lead.
    Heuristic,
}

impl Layout {
    /// Stable class reported by the command-line index.
    #[must_use]
    pub fn class(self) -> &'static str {
        match self {
            Self::Dialogue => "dialogue",
            Self::Battle => "battle",
            Self::Inline => "inline_text",
            Self::RecordNames => "record_names",
            Self::MonsterNames => "monster_names",
            Self::ExecutableAscii => "executable_ascii",
            Self::Heuristic => "heuristic",
        }
    }

    /// A bank class for banked text, otherwise absent.
    #[must_use]
    pub fn bank_class(self) -> Option<TextClass> {
        match self {
            Self::Dialogue => Some(TextClass::Dialogue),
            Self::Battle => Some(TextClass::Battle),
            Self::Inline
            | Self::RecordNames
            | Self::MonsterNames
            | Self::ExecutableAscii
            | Self::Heuristic => None,
        }
    }
}

impl From<TextClass> for Layout {
    fn from(class: TextClass) -> Self {
        match class {
            TextClass::Dialogue => Self::Dialogue,
            TextClass::Battle => Self::Battle,
            TextClass::Heuristic => Self::Heuristic,
        }
    }
}

/// Optional discriminators. Omit a field only when the remaining selection is unique.
#[derive(Default, Clone, Debug, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct Selector {
    /// Exact logical name.
    pub source: Option<String>,
    /// Zero-based EMI entry.
    pub entry: Option<usize>,
    /// One supported layout.
    pub layout: Option<Layout>,
    /// Zero-based bank for a banked row.
    pub bank: Option<usize>,
    /// One-based bank slot or zero-based literal allocation in document order.
    pub row: Option<usize>,
}

/// A checked selection. Export always keeps the complete document for its layout.
#[derive(Clone, Copy, Debug)]
pub struct Selection<'a> {
    pub(crate) source: Source<'a>,
    pub(crate) entry: Option<Entry>,
    pub(crate) payload: &'a [u8],
    pub(crate) layout: Layout,
    pub(crate) bank: Option<usize>,
    pub(crate) row: Option<usize>,
}

impl<'a> Selection<'a> {
    /// The complete original source.
    #[must_use]
    pub fn source(&self) -> Source<'a> {
        self.source
    }
    /// The selected layout.
    #[must_use]
    pub fn layout(&self) -> Layout {
        self.layout
    }
    /// The EMI entry, absent for an executable.
    #[must_use]
    pub fn entry(&self) -> Option<usize> {
        self.entry.map(|entry| entry.index)
    }
    /// The bank discriminator.
    #[must_use]
    pub fn bank(&self) -> Option<usize> {
        self.bank
    }
    /// The row discriminator.
    #[must_use]
    pub fn row(&self) -> Option<usize> {
        self.row
    }

    pub(crate) fn emi(&self) -> Result<Entry> {
        self.entry
            .ok_or_else(|| Error::invalid("this layout requires an EMI entry".into()))
    }

    pub(crate) fn bank_source(&self) -> Result<crate::models::Source> {
        let entry = self.emi()?;
        let class = self
            .layout
            .bank_class()
            .ok_or_else(|| Error::invalid("expected a pointer bank".into()))?;
        Ok(crate::models::Source::new(
            self.source.name,
            Some(entry.index),
            entry.ram_ptr,
            class,
        ))
    }

    fn checked(mut self, selector: &Selector) -> Result<Self> {
        self.bank = selector.bank;
        self.row = selector.row;
        if self.layout.bank_class().is_some() {
            let section = extract::parse_section(self.payload)?;
            if self.row.is_some() && self.bank.is_none() {
                if section.banks.len() != 1 {
                    return Err(Error::new(
                        ErrorKind::Ambiguous,
                        "select a bank before selecting a row",
                    ));
                }
                self.bank = Some(0);
            }
            if let Some(bank) = self.bank {
                let selected = section
                    .banks
                    .get(bank)
                    .ok_or_else(|| Error::invalid(format!("no bank {bank}")))?;
                if let Some(row) = self.row
                    && (row == 0 || row > selected.rows.len())
                {
                    return Err(
                        Error::invalid(format!("no row {row} in bank {bank}")).at_rows(
                            Some(bank),
                            vec![row],
                            None,
                        ),
                    );
                }
            }
        } else {
            if self.bank.is_some() {
                return invalid("literal layouts do not have banks");
            }
            let count = self.literal_count()?;
            if let Some(row) = self.row
                && row >= count
            {
                return Err(
                    Error::invalid(format!("no literal allocation {row}")).at_rows(
                        None,
                        vec![row],
                        None,
                    ),
                );
            }
        }
        Ok(self)
    }

    fn literal_count(self) -> Result<usize> {
        let path = Path::new(self.source.name);
        let data = self.source.bytes;
        Ok(match self.layout {
            Layout::Inline => inline::extract(path, data, self.emi()?, self.payload)?
                .strings
                .len(),
            Layout::MonsterNames => monsters::extract(path, data, self.emi()?, self.payload)?
                .names
                .len(),
            Layout::RecordNames => records::extract(path, data)?.names.len(),
            Layout::ExecutableAscii => executable::extract(path, data)?.strings.len(),
            Layout::Dialogue | Layout::Battle | Layout::Heuristic => {
                return invalid("expected literal layout");
            }
        })
    }
}

/// Enumerate all verified layout candidates. Bank parsing errors are reported when queried or exported.
///
/// # Errors
/// Rejects malformed containers and unsupported executable layouts.
pub fn layouts(source: Source<'_>) -> Result<Vec<Selection<'_>>> {
    let data = source.bytes;
    let mut selections = Vec::new();
    let mut push = |layout, entry, payload| {
        selections.push(Selection {
            source,
            layout,
            entry,
            payload,
            bank: None,
            row: None,
        })
    };
    if source.is_executable() {
        if !executable::supports(data) {
            return Err(Error::new(
                ErrorKind::Unsupported,
                "unsupported executable ASCII layout",
            )
            .at_source(source.name, None));
        }
        push(Layout::ExecutableAscii, None, data);
        return Ok(selections);
    }
    let has_records = records::supports(data);
    for (entry, payload) in
        lexagraph::entries(data).map_err(|error| error.at_source(source.name, None))?
    {
        if entry.index == 0 && has_records {
            push(Layout::RecordNames, Some(entry), payload);
        }
        if monsters::supports(entry, payload) {
            push(Layout::MonsterNames, Some(entry), payload);
        } else if inline::supports(data, entry, payload) {
            push(Layout::Inline, Some(entry), payload);
        } else if let Some(class) = TextClass::from_load_argument(entry.ram_ptr) {
            push(class.into(), Some(entry), payload);
        }
    }
    Ok(selections)
}

/// List supported layouts and any bank parse failures. An empty list is a valid EMI result.
///
/// # Errors
/// Rejects malformed containers and unrecognized executable layouts.
pub fn index(source: Source<'_>) -> Result<Vec<IndexedEntry>> {
    let mut records = Vec::new();
    for selection in layouts(source)? {
        let entry = selection.entry;
        if let Some(class) = selection.layout.bank_class() {
            records.extend(query::index_banks([(
                selection.emi()?,
                class,
                selection.payload,
            )]));
        } else {
            records.push(IndexedEntry {
                layout: selection.layout,
                entry: selection.entry(),
                offset: entry.map_or(0, |e| e.offset),
                ram_ptr: entry.map(|e| format!("{:#010x}", e.ram_ptr)),
                size: selection.payload.len(),
                class: selection.layout.class().into(),
                banks: None,
                rows: selection.literal_count()?,
                used: None,
                options: None,
                status: "ok".into(),
            });
        }
    }
    Ok(records)
}

/// Resolve one source and layout, checking the selected row and bank.
///
/// # Errors
/// Reports missing, ambiguous, unverified, malformed or out-of-range selections.
pub fn select<'a>(sources: &[Source<'a>], selector: &Selector) -> Result<Selection<'a>> {
    let selected = one_source(sources, selector.source.as_deref())?;
    let result = (|| {
        if selector.layout == Some(Layout::Heuristic) {
            return Err(Error::new(
                ErrorKind::Unverified,
                "a heuristic lead has no verified layout",
            ));
        }
        if selected.is_executable() && selector.entry.is_some() {
            return invalid("executable ASCII does not accept an EMI entry");
        }
        let mut candidates = layouts(selected)?.into_iter().filter(|selection| {
            selector
                .entry
                .is_none_or(|entry| selection.entry() == Some(entry))
                && selector
                    .layout
                    .is_none_or(|layout| layout == selection.layout)
        });
        let selection = candidates.next().ok_or_else(|| {
            Error::new(
                ErrorKind::Unverified,
                "no supported verified text layout matches this selector",
            )
        })?;
        if let Some(other) = candidates.next() {
            return Err(Error::new(
                ErrorKind::Ambiguous,
                format!(
                    "multiple layouts match ({} {:?}, {} {:?}); specify entry and layout",
                    selection.layout.class(),
                    selection.entry(),
                    other.layout.class(),
                    other.entry()
                ),
            ));
        }
        selection.checked(selector)
    })();
    result.map_err(|error| error.at_source(selected.name, selector.entry))
}

pub(crate) fn one_source<'a>(sources: &[Source<'a>], name: Option<&str>) -> Result<Source<'a>> {
    let mut candidates = sources
        .iter()
        .copied()
        .filter(|source| name.is_none_or(|name| name == source.name));
    let source = candidates.next().ok_or_else(|| {
        Error::new(
            ErrorKind::MissingSource,
            format!("missing original source {}", name.unwrap_or("")),
        )
    })?;
    if let Some(other) = candidates.next() {
        return Err(Error::new(
            ErrorKind::Ambiguous,
            format!(
                "multiple sources match ({} and {}); select one logical source",
                source.name, other.name
            ),
        ));
    }
    Ok(source)
}

/// Select a set of layouts for a query or batch export.
///
/// Empty `entries` includes every entry. With `banks_only` only pointer banks
/// qualify. Every explicit index must appear in the result.
///
/// # Errors
/// Rejects missing entries, repeated indexes and empty results.
pub fn matching<'a>(
    source: Source<'a>,
    entries: &[usize],
    class: Option<TextClass>,
    banks_only: bool,
) -> Result<Vec<Selection<'a>>> {
    let mut choices = layouts(source)?;
    choices.retain(|selection| {
        let bank = selection.layout.bank_class();
        (!banks_only || bank.is_some())
            && class.is_none_or(|wanted| bank == Some(wanted))
            && (entries.is_empty()
                || selection
                    .entry()
                    .is_some_and(|entry| entries.contains(&entry)))
    });
    for (i, &entry) in entries.iter().enumerate() {
        if entries[..i].contains(&entry) {
            return Err(
                Error::new(ErrorKind::Ambiguous, format!("duplicate entry {entry}"))
                    .at_source(source.name, Some(entry)),
            );
        }
        if !choices.iter().any(|choice| choice.entry() == Some(entry)) {
            return Err(Error::new(
                ErrorKind::Unverified,
                format!("entry {entry} has no supported verified text layout"),
            )
            .at_source(source.name, Some(entry)));
        }
    }
    if choices.is_empty() {
        let message = class.map_or_else(
            || "archive has no supported verified text layout".into(),
            |class| format!("archive has no {class} text subfile"),
        );
        return Err(Error::new(ErrorKind::Unverified, message).at_source(source.name, None));
    }
    Ok(choices)
}
