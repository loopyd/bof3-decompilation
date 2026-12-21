use serde::Serialize;

#[derive(Default, Serialize)]
pub struct ByteCounts {
    pub extra_bytes: usize,
    pub matched_bytes: usize,
    pub mismatched_bytes: usize,
    pub total_bytes: usize,
    pub unchecked_bytes: usize,
}

impl ByteCounts {
    pub(super) fn add(&mut self, file: &ByteComparison) {
        self.total_bytes += file.total_bytes;
        self.matched_bytes += file.matched_bytes;
        self.mismatched_bytes += file.mismatched_bytes;
        self.unchecked_bytes += file.unchecked_bytes;
        self.extra_bytes += file.extra_bytes;
    }

    pub fn matches(&self) -> bool {
        self.matched_bytes == self.total_bytes && self.extra_bytes == 0
    }
}

#[derive(Serialize)]
pub struct ByteRange {
    pub length: usize,
    pub offset: usize,
}

#[derive(Serialize)]
pub struct ByteComparison {
    pub extra_bytes: usize,
    pub extra_range: Option<ByteRange>,
    pub matched_bytes: usize,
    #[serde(skip_serializing_if = "Option::is_none")]
    pub mismatch_bitmap_hex: Option<String>,
    pub mismatched_bytes: usize,
    pub mismatched_ranges: Option<Vec<ByteRange>>,
    pub total_bytes: usize,
    pub unchecked_bytes: usize,
    pub unchecked_range: Option<ByteRange>,
}

impl ByteComparison {
    pub fn matches(&self) -> bool {
        self.matched_bytes == self.total_bytes && self.extra_bytes == 0
    }
}

const MAX_MISMATCH_RANGES: usize = 128;

pub(super) fn compare_bytes(expected: &[u8], output: &[u8]) -> ByteComparison {
    let checked = expected.len().min(output.len());
    let unchecked = expected.len() - checked;
    let extra = output.len() - checked;
    let mut ranges: Vec<ByteRange> = Vec::new();
    let mut mismatched = 0;
    if expected[..checked] != output[..checked] {
        for (offset, (a, b)) in expected.iter().zip(output).enumerate() {
            if a == b {
                continue;
            }
            mismatched += 1;
            if let Some(last) = ranges.last_mut().filter(|r| r.offset + r.length == offset) {
                last.length += 1;
            } else if ranges.len() <= MAX_MISMATCH_RANGES {
                ranges.push(ByteRange { offset, length: 1 });
            }
        }
    }
    let bitmap = (ranges.len() > MAX_MISMATCH_RANGES).then(|| {
        expected[..checked]
            .chunks(4)
            .zip(output.chunks(4))
            .map(|(a, b)| {
                let bits = a
                    .iter()
                    .zip(b)
                    .enumerate()
                    .fold(0, |mask, (i, (a, b))| mask | (usize::from(a != b) << i));
                b"0123456789abcdef"[bits] as char
            })
            .collect()
    });
    ByteComparison {
        total_bytes: expected.len(),
        matched_bytes: checked - mismatched,
        mismatched_bytes: mismatched,
        unchecked_bytes: unchecked,
        extra_bytes: extra,
        mismatched_ranges: bitmap.is_none().then_some(ranges),
        mismatch_bitmap_hex: bitmap,
        unchecked_range: (unchecked > 0).then_some(ByteRange {
            offset: checked,
            length: unchecked,
        }),
        extra_range: (extra > 0).then_some(ByteRange {
            offset: checked,
            length: extra,
        }),
    }
}
