use std::{
    alloc::Layout, collections::BTreeMap, marker::PhantomData, mem::MaybeUninit, ops::Range, slice,
};

use bof3_textures::targets::Source;

use super::{Failure, Result};

const MAX_FILES: usize = 65_536;
const MAX_SOURCE_NAME_BYTES: usize = 1024;

#[derive(Clone, Copy)]
#[repr(C)]
pub struct Bytes {
    data: *const u8,
    size: usize,
}

#[repr(C)]
pub struct SourceDescriptor {
    name: Bytes,
    bytes: Bytes,
}

#[repr(C)]
pub struct Sources {
    items: *const SourceDescriptor,
    count: usize,
}

#[repr(C)]
pub struct Buffer {
    data: *mut u8,
    capacity: usize,
    size: MaybeUninit<usize>,
}

pub(super) type Name = [u8; 64];

#[repr(C)]
pub struct Archive {
    bytes: Buffer,
    name: MaybeUninit<Name>,
}

#[derive(Default)]
pub(super) struct Memory<'a> {
    inputs: Vec<Range<usize>>,
    outputs: BTreeMap<usize, usize>,
    borrow: PhantomData<&'a mut ()>,
}

pub(super) struct Output<'a> {
    size: &'a mut MaybeUninit<usize>,
    storage: &'a mut [MaybeUninit<u8>],
    query: bool,
}

pub(super) struct Archives<'a> {
    pub count: &'a mut MaybeUninit<usize>,
    pub query_count: bool,
    pub slots: Vec<(&'a mut MaybeUninit<Name>, Output<'a>)>,
}

fn span<T>(ptr: *const T, count: usize) -> Result<Range<usize>> {
    if ptr.is_null() || !ptr.is_aligned() {
        return Err(Failure::invalid("null or misaligned pointer"));
    }
    let layout =
        Layout::array::<T>(count).map_err(|_| Failure::invalid("array length overflow"))?;
    let start = ptr.addr();
    let end = start
        .checked_add(layout.size())
        .ok_or_else(|| Failure::invalid("pointer range overflow"))?;
    Ok(start..end)
}

impl<'a> Memory<'a> {
    fn reject_overlap(&self, range: &Range<usize>) -> Result<()> {
        if self
            .outputs
            .range(..range.end)
            .next_back()
            .is_some_and(|(_, end)| *end > range.start)
        {
            return Err(Failure::invalid("overlapping output"));
        }
        Ok(())
    }

    /// # Safety
    /// A nonempty, well-formed span must contain initialized values in one
    /// readable allocation that remains stable for the returned borrow.
    unsafe fn read<T>(&mut self, ptr: *const T, len: usize) -> Result<&'a [T]> {
        if len == 0 {
            return Ok(&[]);
        }
        let range = span(ptr, len)?;
        self.reject_overlap(&range)?;
        self.inputs.push(range);
        // SAFETY: The caller provides the live allocation. We checked the
        // length, address range, alignment and exclusion of writable spans.
        Ok(unsafe { slice::from_raw_parts(ptr, len) })
    }

    /// # Safety
    /// A well-formed span must point into one live writable allocation of T
    /// with no outside accesses during the borrow. Use MaybeUninit for payloads.
    unsafe fn write<T>(&mut self, ptr: *mut T, len: usize) -> Result<&'a mut [T]> {
        if len == 0 {
            return Ok(&mut []);
        }
        let range = span(ptr, len)?;
        self.reject_overlap(&range)?;
        if self
            .inputs
            .iter()
            .any(|input| input.start < range.end && input.end > range.start)
        {
            return Err(Failure::invalid("output overlaps input"));
        }
        self.outputs.insert(range.start, range.end);
        // SAFETY: The caller supplies writable storage. The checked range is
        // aligned, bounded and disjoint from every borrow registered for this call.
        Ok(unsafe { slice::from_raw_parts_mut(ptr, len) })
    }

    /// # Safety
    /// Nonempty input buffers must remain readable until the call returns.
    pub unsafe fn bytes(&mut self, bytes: Bytes) -> Result<&'a [u8]> {
        // SAFETY: The input is borrowed only within the synchronous call.
        unsafe { self.read(bytes.data, bytes.size) }
    }

    /// # Safety
    /// The descriptor array and its nested spans must be initialized and live
    /// for the entire call. Use one Memory for every argument.
    pub unsafe fn sources(&mut self, sources: Sources) -> Result<Vec<Source<'a>>> {
        if sources.count > MAX_FILES {
            return Err(Failure::invalid("too many source descriptors"));
        }
        // SAFETY: The caller supplies live, initialized source descriptors.
        let items = unsafe { self.read(sources.items, sources.count)? };
        items
            .iter()
            .map(|item| {
                if item.name.size > MAX_SOURCE_NAME_BYTES {
                    return Err(Failure::invalid("source name exceeds 1024 bytes"));
                }
                // SAFETY: Source names and contents share the array's lifetime.
                let (name, bytes) = unsafe { (self.bytes(item.name)?, self.bytes(item.bytes)?) };
                let name =
                    str::from_utf8(name).map_err(|_| Failure::invalid("non-UTF-8 source name"))?;
                Ok(Source { name, bytes })
            })
            .collect()
    }

    /// # Safety
    /// The descriptor's payload must be writable for the call.
    unsafe fn storage(&mut self, buffer: &'a mut Buffer) -> Result<Output<'a>> {
        // SAFETY: Callers own the writable payload, which can be uninitialized.
        let storage = unsafe { self.write(buffer.data.cast(), buffer.capacity)? };
        Ok(Output {
            size: &mut buffer.size,
            storage,
            query: buffer.data.is_null(),
        })
    }

    /// # Safety
    /// The caller supplies an initialized, writable descriptor and payload
    /// storage, both live for the returned borrow.
    pub unsafe fn output(&mut self, ptr: *mut Buffer) -> Result<Output<'a>> {
        // SAFETY: The descriptor and its storage are borrowed only for this call.
        unsafe {
            let buffer = &mut self.write(ptr, 1)?[0];
            self.storage(buffer)
        }
    }

    /// # Safety
    /// Count, the initialized descriptor array and its payload spans must be
    /// writable and live for the returned borrow.
    pub unsafe fn archives(
        &mut self,
        ptr: *mut Archive,
        capacity: usize,
        count: *mut usize,
    ) -> Result<Archives<'a>> {
        if capacity > MAX_FILES {
            return Err(Failure::invalid("too many archive descriptors"));
        }
        // SAFETY: The caller owns both writable spans. Count can be uninitialized.
        let (count, items) = unsafe {
            (
                &mut self.write(count.cast(), 1)?[0],
                self.write(ptr, capacity)?,
            )
        };
        let mut slots = Vec::with_capacity(items.len());
        for item in items {
            // SAFETY: Each caller-owned payload is live for the descriptor borrow.
            slots.push((&mut item.name, unsafe { self.storage(&mut item.bytes)? }));
        }
        Ok(Archives {
            count,
            query_count: ptr.is_null(),
            slots,
        })
    }
}

pub(super) fn publish(outputs: &mut [(Output<'_>, &[u8])], required: usize) -> Result<()> {
    for (output, bytes) in outputs.iter_mut() {
        output.size.write(bytes.len());
    }
    if outputs.len() < required {
        return Err(Failure::capacity());
    }
    if outputs.iter().all(|(output, _)| output.query) {
        return Ok(());
    }
    if outputs
        .iter()
        .any(|(output, bytes)| output.storage.len() < bytes.len())
    {
        return Err(Failure::capacity());
    }
    for (output, bytes) in outputs {
        output.storage[..bytes.len()].write_copy_of_slice(bytes);
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn final_short_buffer_preserves_all_payloads_until_exact_retry() {
        let mut first = [0xa5; 3];
        let mut last = [0xa5; 2];
        let mut image = Buffer {
            data: first.as_mut_ptr(),
            capacity: first.len(),
            size: MaybeUninit::uninit(),
        };
        let mut companion = Buffer {
            data: last.as_mut_ptr(),
            capacity: last.len() - 1,
            size: MaybeUninit::uninit(),
        };
        let write = |image: &mut Buffer, companion: &mut Buffer| {
            let mut memory = Memory::default();
            // SAFETY: The descriptors and the arrays backing them are disjoint
            // and live across each write. Both capacities fit their allocations.
            let (image, companion) = unsafe { (memory.output(image)?, memory.output(companion)?) };
            publish(&mut [(image, b"abc"), (companion, b"de")], 2)
        };
        assert!(matches!(
            write(&mut image, &mut companion),
            Err(Failure(crate::Status::InsufficientCapacity, _))
        ));
        assert_eq!((first, last), ([0xa5; 3], [0xa5; 2]));
        // SAFETY: An insufficient-capacity result initializes all size fields.
        let sizes = unsafe { (image.size.assume_init(), companion.size.assume_init()) };
        assert_eq!(sizes, (3, 2));
        companion.capacity = sizes.1;
        write(&mut image, &mut companion).unwrap();
        assert_eq!((first, last), (*b"abc", *b"de"));
    }

    #[test]
    fn malformed_ranges_fail_before_borrowing() {
        let value = 0usize;
        let ptr = std::ptr::from_ref(&value);
        assert!(span(ptr.wrapping_byte_add(1), 1).is_err());
        assert!(span(ptr, usize::MAX).is_err());
        assert!(span(std::ptr::without_provenance::<u8>(usize::MAX), 1).is_err());
    }
}
