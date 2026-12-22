use std::fmt;

#[derive(Clone, Copy, Debug, Eq, PartialEq, Hash)]
pub struct SourceId(pub u32);
#[derive(Clone, Copy, Debug, Eq, PartialEq, Hash)]
pub struct EntryId {
    pub source: SourceId,
    pub index: u32,
}
#[derive(Clone, Copy, Debug, Eq, PartialEq, Hash)]
pub struct ObjectId {
    pub entry: EntryId,
    pub index: u32,
}
#[derive(Clone, Copy, Debug, Eq, PartialEq, Hash)]
pub struct RecordId {
    pub object: ObjectId,
    pub ordinal: u32,
}

#[derive(Debug, PartialEq, Eq)]
pub enum Error {
    Overflow,
    Truncated {
        entry: EntryId,
        offset: usize,
        length: usize,
        available: usize,
    },
    Expansion {
        requested: usize,
        remaining: usize,
    },
}

impl fmt::Display for Error {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Overflow => f.write_str("byte range overflow"),
            Self::Truncated {
                entry,
                offset,
                length,
                available,
            } => write!(
                f,
                "entry {entry:?} requires {length} bytes at {offset}, {available} available"
            ),
            Self::Expansion {
                requested,
                remaining,
            } => write!(
                f,
                "expansion needs {requested} bytes, {remaining} remaining"
            ),
        }
    }
}
impl std::error::Error for Error {}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Span<'a> {
    entry: EntryId,
    offset: usize,
    bytes: &'a [u8],
}
impl<'a> Span<'a> {
    pub fn from_archive(
        entry: EntryId,
        source: &'a [u8],
        start: usize,
        length: usize,
    ) -> Result<Self, Error> {
        Self {
            entry,
            offset: 0,
            bytes: source,
        }
        .slice(start, length)
    }
    pub fn slice(self, start: usize, length: usize) -> Result<Self, Error> {
        let end = start.checked_add(length).ok_or(Error::Overflow)?;
        let offset = self.offset.checked_add(start).ok_or(Error::Overflow)?;
        let bytes = self.bytes.get(start..end).ok_or(Error::Truncated {
            entry: self.entry,
            offset,
            length,
            available: self.bytes.len().saturating_sub(start),
        })?;
        Ok(Self {
            entry: self.entry,
            offset,
            bytes,
        })
    }
    pub fn offset(self) -> usize {
        self.offset
    }
    pub fn bytes(self) -> &'a [u8] {
        self.bytes
    }
}

pub struct ExpansionBudget {
    remaining: usize,
}
impl ExpansionBudget {
    pub fn new(limit: usize) -> Self {
        Self { remaining: limit }
    }
    pub fn reserve(&mut self, count: usize, stride: usize) -> Result<usize, Error> {
        let requested = count.checked_mul(stride).ok_or(Error::Overflow)?;
        self.remaining = self
            .remaining
            .checked_sub(requested)
            .ok_or(Error::Expansion {
                requested,
                remaining: self.remaining,
            })?;
        Ok(requested)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    const ID: EntryId = EntryId {
        source: SourceId(4),
        index: 7,
    };

    #[test]
    fn cannot_borrow_from_next_entry() {
        let span = Span::from_archive(ID, b"prefixABCnext", 6, 3).unwrap();
        assert_eq!(span.slice(1, 2).unwrap().bytes(), b"BC");
        assert_eq!(span.slice(3, 0).unwrap().offset(), 9);
        assert_eq!(
            span.slice(1, 3),
            Err(Error::Truncated {
                entry: ID,
                offset: 7,
                length: 3,
                available: 2
            })
        );
        assert_eq!(span.slice(usize::MAX, 1), Err(Error::Overflow));
        assert_eq!(
            Span::from_archive(ID, b"abc", 0, 4),
            Err(Error::Truncated {
                entry: ID,
                offset: 0,
                length: 4,
                available: 3
            })
        );
    }
    #[test]
    fn failed_reservations_leave_budget_intact() {
        let mut budget = ExpansionBudget::new(10);
        assert_eq!(budget.reserve(2, 4), Ok(8));
        assert_eq!(budget.reserve(usize::MAX, 2), Err(Error::Overflow));
        assert_eq!(
            budget.reserve(3, 1),
            Err(Error::Expansion {
                requested: 3,
                remaining: 2
            })
        );
        assert_eq!(budget.reserve(1, 2), Ok(2));
    }
}
