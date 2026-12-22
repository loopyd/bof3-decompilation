use std::{alloc::Layout, mem::MaybeUninit, ops::Range, slice};

use bof3_text::catalog::Source;

const MAX_FILES: usize = 65_536;
const MAX_SOURCE_NAME_BYTES: usize = 1024;
const MAX_REQUEST_BYTES: usize = 1_048_576;

/// A caller-owned input measured in bytes.
#[derive(Clone, Copy)]
#[repr(C)]
pub struct Bytes {
    data: *const u8,
    size: usize,
}

/// A logical source name and its complete original contents.
#[repr(C)]
pub struct SourceDescriptor {
    name: Bytes,
    bytes: Bytes,
}

/// An array of named inputs. Count measures descriptors.
#[repr(C)]
pub struct Sources {
    items: *const SourceDescriptor,
    count: usize,
}

/// Borrowed inputs to one text operation.
#[repr(C)]
pub struct Input {
    sources: Sources,
    request_json: Bytes,
    document_json: Bytes,
    rebuilt: Bytes,
}

/// A caller-owned destination with a required byte count.
#[repr(C)]
pub struct Buffer {
    data: *mut u8,
    capacity: usize,
    size: MaybeUninit<usize>,
}

pub(super) struct Output<'a> {
    size: &'a mut MaybeUninit<usize>,
    storage: &'a mut [MaybeUninit<u8>],
    query: bool,
}

pub(super) struct Call<'a> {
    pub sources: Vec<Source<'a>>,
    pub request: &'a [u8],
    pub document: &'a [u8],
    pub rebuilt: &'a [u8],
    pub output: Output<'a>,
    pub diagnostic: Option<Output<'a>>,
}

type Checked<T> = Result<T, &'static str>;

fn span<T>(ptr: *const T, count: usize, writes: &[Range<usize>]) -> Checked<Range<usize>> {
    if count == 0 {
        return Ok(0..0);
    }
    if ptr.is_null() || !ptr.is_aligned() {
        return Err("null or misaligned pointer");
    }
    let size = Layout::array::<T>(count)
        .map_err(|_| "invalid span length")?
        .size();
    let start = ptr.addr();
    let end = start.checked_add(size).ok_or("address overflow")?;
    if writes
        .iter()
        .any(|range| range.start < end && start < range.end)
    {
        return Err("overlapping writable storage");
    }
    Ok(start..end)
}

/// # Safety
/// Each nonempty, well-formed input must be initialized and readable in one
/// allocation for the returned lifetime. Register all writes before reading.
unsafe fn read<'a, T>(ptr: *const T, count: usize, writes: &[Range<usize>]) -> Checked<&'a [T]> {
    if count == 0 {
        return Ok(&[]);
    }
    span(ptr, count, writes)?;
    // SAFETY: The caller provides live storage. The span is aligned, bounded
    // and disjoint from every destination for the duration of the call.
    Ok(unsafe { slice::from_raw_parts(ptr, count) })
}

impl<'a> Output<'a> {
    /// # Safety
    /// The descriptor and storage must be exclusively writable for 'a, with
    /// all alignment, extent and overlap checks complete.
    unsafe fn borrow(ptr: *mut Buffer) -> Self {
        // SAFETY: Input::borrow checked this live descriptor and every alias.
        let buffer = unsafe { &mut *ptr };
        let storage = if buffer.capacity == 0 {
            &mut []
        } else {
            // SAFETY: The registered allocation covers the full capacity and
            // belongs exclusively to this destination. It may be uninitialized.
            unsafe { slice::from_raw_parts_mut(buffer.data.cast(), buffer.capacity) }
        };
        Self {
            size: &mut buffer.size,
            storage,
            query: buffer.data.is_null(),
        }
    }

    pub fn publish(self, bytes: &[u8]) -> bool {
        self.size.write(bytes.len());
        if self.query {
            return true;
        }
        let Some(destination) = self.storage.get_mut(..bytes.len()) else {
            return false;
        };
        destination.write_copy_of_slice(bytes);
        true
    }
}

impl Input {
    /// # Safety
    /// The caller must keep the initialized descriptors and their allocations
    /// live, inputs immutable and writable storage exclusive for 'a.
    pub(super) unsafe fn borrow<'a>(
        &'a self,
        output: *mut Buffer,
        diagnostic: *mut Buffer,
    ) -> Checked<Call<'a>> {
        if self.sources.count > MAX_FILES || self.request_json.size > MAX_REQUEST_BYTES {
            return Err("too many sources or oversized request");
        }
        let diagnostic = (!diagnostic.is_null()).then_some(diagnostic);
        let mut writes = Vec::with_capacity(4);
        for ptr in [Some(output), diagnostic].into_iter().flatten() {
            writes.push(span(ptr, 1, &writes)?);
            // SAFETY: The caller initialized the live descriptor. Its alignment,
            // extent and separation from preceding writes have been checked.
            let buffer = unsafe { &*ptr };
            writes.push(span(buffer.data, buffer.capacity, &writes)?);
        }
        let bytes = |input: Bytes| {
            // SAFETY: All input spans stay readable for the call. The complete
            // set of writable descriptors and payloads is now registered.
            unsafe { read(input.data, input.size, &writes) }
        };
        // SAFETY: The caller supplies an initialized, stable descriptor array.
        let items = unsafe { read(self.sources.items, self.sources.count, &writes)? };
        let mut sources = Vec::with_capacity(items.len());
        for item in items {
            if item.name.size > MAX_SOURCE_NAME_BYTES {
                return Err("oversized source name");
            }
            let name = str::from_utf8(bytes(item.name)?).map_err(|_| "non-UTF-8 source name")?;
            sources.push(
                Source::new(name, bytes(item.bytes)?)
                    .map_err(|_| "empty source name or embedded NUL")?,
            );
        }
        let request = bytes(self.request_json)?;
        let document = bytes(self.document_json)?;
        let rebuilt = bytes(self.rebuilt)?;
        // SAFETY: Every span passed the checks above. The two destinations
        // are exclusive and disjoint from all inputs for this call.
        let (output, diagnostic) = unsafe {
            (
                Output::borrow(output),
                diagnostic.map(|ptr| Output::borrow(ptr)),
            )
        };
        Ok(Call {
            sources,
            request,
            document,
            rebuilt,
            output,
            diagnostic,
        })
    }
}
