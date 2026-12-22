use std::{alloc::Layout, collections::BTreeMap, mem::MaybeUninit, ops::Range, slice};

use bof3_audio::catalog::SourceInput;

use crate::{Checked, Outcome, Status, workflow::Delivery};

const MAX_FILES: usize = 65_536;
const MAX_NAME: usize = 1024;
const MAX_REQUEST: usize = 1_048_576;

/// A borrowed byte span.
#[derive(Clone, Copy)]
#[repr(C)]
pub struct Bytes {
    data: *const u8,
    size: usize,
}

/// A logical name and its complete input bytes.
#[repr(C)]
pub struct Source {
    name: Bytes,
    bytes: Bytes,
}

/// A contiguous array of input descriptors.
#[repr(C)]
pub struct Sources {
    items: *const Source,
    count: usize,
}

/// All caller-owned inputs to a one-shot operation or decoder open.
#[repr(C)]
pub struct Input {
    sources: Sources,
    request_json: Bytes,
    pitch_context: Bytes,
}

/// A caller-owned destination and its required byte count.
#[repr(C)]
pub struct Buffer {
    data: *mut u8,
    capacity: usize,
    size: MaybeUninit<usize>,
}

/// Separate UTF-8 name and binary payload destinations.
#[repr(C)]
pub struct File {
    name: Buffer,
    bytes: Buffer,
}

/// Output file descriptors and the structured operation report.
#[repr(C)]
pub struct Output {
    files: *mut File,
    capacity: usize,
    count: MaybeUninit<usize>,
    report_json: Buffer,
}

pub(super) struct Request<'a> {
    pub sources: Vec<SourceInput<'a>>,
    pub options: &'a [u8],
    pub pitch_context: Option<&'a [u8]>,
}

pub(super) struct Destination<'a> {
    size: &'a mut MaybeUninit<usize>,
    storage: &'a mut [MaybeUninit<u8>],
    query: bool,
}

pub(super) struct Results<'a> {
    count: &'a mut MaybeUninit<usize>,
    files: Vec<(Destination<'a>, Destination<'a>)>,
    report: Destination<'a>,
    count_query: bool,
}

#[derive(Default)]
pub(super) struct Writes(BTreeMap<usize, usize>);

impl Writes {
    fn check<T>(&self, ptr: *const T, count: usize) -> Checked<Range<usize>> {
        if !ptr.is_aligned() || (count != 0 && ptr.is_null()) {
            return Err("null or misaligned pointer");
        }
        let size = Layout::array::<T>(count)
            .map_err(|_| "invalid span length")?
            .size();
        let start = ptr.addr();
        let end = start.checked_add(size).ok_or("address overflow")?;
        if size != 0
            && self
                .0
                .range(..end)
                .next_back()
                .is_some_and(|(_, &limit)| limit > start)
        {
            return Err("overlapping writable storage");
        }
        Ok(start..end)
    }

    pub fn add<T>(&mut self, ptr: *mut T, count: usize) -> Checked<()> {
        let span = self.check(ptr, count)?;
        if !span.is_empty() {
            self.0.insert(span.start, span.end);
        }
        Ok(())
    }

    /// # Safety
    /// The caller supplies initialized descriptors in live storage for the call.
    pub unsafe fn add_buffer(&mut self, ptr: *mut Buffer) -> Checked<()> {
        self.add(ptr, 1)?;
        // SAFETY: The initialized descriptor passed alignment and extent checks.
        let descriptor = unsafe { &*ptr };
        self.add(descriptor.data, descriptor.capacity)
    }

    /// # Safety
    /// The host supplies initialized, readable storage in one allocation
    /// for 'a. Register every writable span first.
    unsafe fn read<'a, T>(&self, ptr: *const T, count: usize) -> Checked<&'a [T]> {
        self.check(ptr, count)?;
        if count == 0 {
            return Ok(&[]);
        }
        // SAFETY: This nonempty range is aligned, fits isize, does not wrap
        // or alias any write, and the host keeps its initialized storage live.
        Ok(unsafe { slice::from_raw_parts(ptr, count) })
    }
}

impl Input {
    /// # Safety
    /// The initialized source array and all input bytes must remain readable
    /// and stable for 'a. Every writable destination must already be registered.
    pub(super) unsafe fn borrow<'a>(&'a self, writes: &Writes) -> Checked<Request<'a>> {
        if self.sources.count > MAX_FILES || self.request_json.size > MAX_REQUEST {
            return Err("too many files or oversized JSON request");
        }
        // SAFETY: The host supplies a live descriptor array for the call.
        let items = unsafe { writes.read(self.sources.items, self.sources.count)? };
        let bytes = |input: Bytes| {
            // SAFETY: Each input is readable through the call and all
            // writable ranges are registered before the input checks.
            unsafe { writes.read(input.data, input.size) }
        };
        let mut sources = Vec::with_capacity(items.len());
        for item in items {
            if !(1..=MAX_NAME).contains(&item.name.size) {
                return Err("empty or oversized source name");
            }
            let name = str::from_utf8(bytes(item.name)?).map_err(|_| "non-UTF-8 source name")?;
            if name.contains('\0') {
                return Err("source name contains NUL");
            }
            sources.push(SourceInput {
                name,
                bytes: bytes(item.bytes)?,
            });
        }
        Ok(Request {
            sources,
            options: bytes(self.request_json)?,
            pitch_context: (!self.pitch_context.data.is_null() || self.pitch_context.size != 0)
                .then(|| bytes(self.pitch_context))
                .transpose()?,
        })
    }
}

impl<'a> Destination<'a> {
    /// # Safety
    /// The checked descriptor and its full capacity must be disjoint from
    /// every other span, live and exclusively writable for 'a.
    pub unsafe fn borrow(ptr: *mut Buffer) -> Self {
        // SAFETY: The caller guarantees the checked descriptor is exclusive.
        let buffer = unsafe { &mut *ptr };
        let storage = if buffer.capacity == 0 {
            &mut []
        } else {
            // SAFETY: The entire writable span passed validation and cannot
            // alias another span. Its bytes need not be initialized.
            unsafe { slice::from_raw_parts_mut(buffer.data.cast(), buffer.capacity) }
        };
        Self {
            size: &mut buffer.size,
            storage,
            query: buffer.data.is_null(),
        }
    }

    fn measure(&mut self, bytes: &[u8]) -> bool {
        self.size.write(bytes.len());
        self.storage.len() >= bytes.len()
    }

    fn fill(self, bytes: &[u8]) {
        self.storage[..bytes.len()].write_copy_of_slice(bytes);
    }

    pub fn publish(mut self, bytes: &[u8]) -> bool {
        let fits = self.measure(bytes);
        if fits {
            self.fill(bytes);
            true
        } else {
            self.query
        }
    }
}

impl Output {
    /// # Safety
    /// Supply initialized, live descriptors and contiguous writable buffers
    /// for the call. Complete every alias check before borrowing destinations.
    pub(super) unsafe fn register(ptr: *mut Self, writes: &mut Writes) -> Checked<()> {
        writes.add(ptr, 1)?;
        // SAFETY: The live output descriptor is initialized and aligned.
        let output = unsafe { &*ptr };
        if output.capacity > MAX_FILES {
            return Err("too many output file descriptors");
        }
        writes.add(output.report_json.data, output.report_json.capacity)?;
        writes.add(output.files, output.capacity)?;
        if output.capacity != 0 {
            // SAFETY: The host initialized the live array. Its nonzero
            // extent, alignment and overlap were checked before this read.
            let files = unsafe { slice::from_raw_parts(output.files, output.capacity) };
            for file in files {
                writes.add(file.name.data, file.name.capacity)?;
                writes.add(file.bytes.data, file.bytes.capacity)?;
            }
        }
        Ok(())
    }

    /// # Safety
    /// All caller storage must remain live through 'a. Register the output
    /// and check every input and other write against it before borrowing.
    pub(super) unsafe fn borrow<'a>(ptr: *mut Self) -> Results<'a> {
        // SAFETY: The caller checked every span and grants exclusive access.
        let output = unsafe { &mut *ptr };
        let mut files = Vec::with_capacity(output.capacity);
        if output.capacity != 0 {
            // SAFETY: The checked descriptor array is nonempty, live and
            // separate from all inputs and destinations through 'a.
            let slots = unsafe { slice::from_raw_parts_mut(output.files, output.capacity) };
            for file in slots {
                // SAFETY: Both descriptors and payloads are disjoint from all
                // other storage, with valid extents checked in register.
                files.push(unsafe {
                    (
                        Destination::borrow(&mut file.name),
                        Destination::borrow(&mut file.bytes),
                    )
                });
            }
        }
        Results {
            count: &mut output.count,
            files,
            // SAFETY: The checked report has exclusive descriptor and storage.
            report: unsafe { Destination::borrow(&mut output.report_json) },
            count_query: output.files.is_null(),
        }
    }
}

impl Results<'_> {
    pub fn publish(mut self, delivery: Delivery) -> Outcome {
        if delivery.files.len() > MAX_FILES {
            return Outcome::new(
                Status::EditCapacity,
                "output exceeds the ABI file count limit",
            );
        }
        self.count.write(delivery.files.len());
        let mut fits = self.report.measure(&delivery.report);
        let mut query = self.report.query;
        for ((name, payload), file) in self.files.iter_mut().zip(&delivery.files) {
            fits &= name.measure(file.name.as_bytes());
            fits &= payload.measure(&file.bytes);
            query &= name.query && payload.query;
        }
        let complete = self.files.len() >= delivery.files.len();
        if query && (complete || self.count_query) {
            return Outcome::ok();
        }
        if !complete || !fits {
            return Outcome::short();
        }
        self.report.fill(&delivery.report);
        for ((name, payload), file) in self.files.into_iter().zip(delivery.files) {
            name.fill(file.name.as_bytes());
            payload.fill(&file.bytes);
        }
        Outcome::ok()
    }
}
