#![doc = concat!("```c\n", include_str!("../include/bof3objects.h"), "\n```")]
pub const ABI_VERSION: u32 = 1;

#[unsafe(no_mangle)]
pub extern "C" fn bof3objects_abi_version() -> u32 {
    ABI_VERSION
}

mod operation;
use operation::{Inputs, Operation};
use std::{alloc::Layout, mem::size_of, ops::Range};

const INVALID: u32 = 2;
const CAPACITY: u32 = 6;
type Failure = (u32, String);
type Result<T> = std::result::Result<T, Failure>;

fn invalid(reason: &str) -> Failure {
    (INVALID, reason.into())
}

#[derive(Clone, Copy)]
#[repr(C)]
pub struct Bytes {
    data: *const u8,
    length: usize,
}
#[repr(C)]
pub struct Input {
    kind: u32,
    name: Bytes,
    bytes: Bytes,
}
#[repr(C)]
pub struct Output {
    data: *mut u8,
    capacity: usize,
    required: usize,
    name: [u8; 256],
}
#[repr(C)]
pub struct Request {
    abi: u32,
    phase: u32,
    input_size: usize,
    output_size: usize,
    inputs: *const Input,
    count: usize,
    outputs: *mut Output,
    capacity: usize,
    query: Bytes,
}
#[repr(C)]
pub struct Outcome {
    status: u32,
    count: usize,
    message: [u8; 512],
}
impl Outcome {
    fn new(status: u32, count: usize, detail: &str) -> Self {
        let mut message = [0; 512];
        let len = detail.floor_char_boundary(511);
        message[..len].copy_from_slice(&detail.as_bytes()[..len]);
        Self {
            status,
            count,
            message,
        }
    }
}

fn span<T>(ptr: *const T, n: usize) -> Result<Range<usize>> {
    if n == 0 {
        return Ok(0..0);
    }
    if ptr.is_null() || !ptr.is_aligned() {
        return Err(invalid("null or misaligned buffer"));
    }
    let size = Layout::array::<T>(n)
        .map_err(|_| invalid("length overflow"))?
        .size();
    let base = ptr.addr();
    Ok(base..base
        .checked_add(size)
        .ok_or_else(|| invalid("address overflow"))?)
}

fn exclusive(spans: &mut Vec<Range<usize>>, range: Range<usize>) -> Result<()> {
    if range.is_empty() {
        return Ok(());
    }
    if spans
        .iter()
        .any(|s| range.start < s.end && s.start < range.end)
    {
        return Err(invalid("overlapping buffers"));
    }
    spans.push(range);
    Ok(())
}

unsafe fn read<'a, T>(ptr: *const T, n: usize, spans: &mut Vec<Range<usize>>) -> Result<&'a [T]> {
    if n == 0 {
        return Ok(&[]);
    }
    spans.push(span(ptr, n)?);
    // SAFETY: The caller guarantees live initialized input storage. Address, length and alignment were checked above.
    Ok(unsafe { std::slice::from_raw_parts(ptr, n) })
}

unsafe fn call(op: Operation, r: Request) -> Result<Outcome> {
    if r.abi != ABI_VERSION {
        return Err((1, "unsupported ABI".into()));
    }
    if r.phase > 2
        || r.input_size != size_of::<Input>()
        || r.output_size != size_of::<Output>()
        || r.count > 4096
        || r.capacity > 4096
        || r.query.length > 4096
    {
        return Err(invalid("request layout or count"));
    }
    let mut spans = Vec::new();
    // SAFETY: Input descriptors and query storage remain immutable for this call.
    let (items, query) = unsafe {
        (
            read(r.inputs, r.count, &mut spans)?,
            read(r.query.data, r.query.length, &mut spans)?,
        )
    };
    let mut buffers = Inputs::default();
    let mut remaining = 1usize << 30;
    for item in items {
        if item.name.length > 255 {
            return Err(invalid("name length"));
        }
        remaining = remaining
            .checked_sub(item.bytes.length)
            .ok_or_else(|| invalid("input budget"))?;
        // SAFETY: The caller provides readable names and input buffers through return.
        let (name, data) = unsafe {
            (
                read(item.name.data, item.name.length, &mut spans)?,
                read(item.bytes.data, item.bytes.length, &mut spans)?,
            )
        };
        let name = std::str::from_utf8(name).map_err(|_| invalid("UTF-8 name"))?;
        if name.is_empty() || name.contains('\0') {
            return Err(invalid("name"));
        }
        buffers.add(item.kind, name, data)?;
    }
    exclusive(&mut spans, span(r.outputs, r.capacity)?)?;
    let outputs = if r.capacity == 0 {
        &mut [][..]
    } else {
        // SAFETY: The caller provides initialized, exclusive descriptors. The span is bounded and disjoint from all inputs.
        unsafe { std::slice::from_raw_parts_mut(r.outputs, r.capacity) }
    };
    for slot in outputs.iter() {
        exclusive(&mut spans, span(slot.data, slot.capacity)?)?;
    }
    let (files, accepted) = buffers.run(op, query)?;
    let count = files.len();
    if r.phase == 0 {
        return Ok(Outcome::new(0, count, ""));
    }
    if outputs.len() < count {
        return Ok(Outcome::new(CAPACITY, count, "descriptor capacity"));
    }
    if files.keys().any(|k| k.len() >= 256) {
        return Err(invalid("output name"));
    }
    let mut short = false;
    for (slot, (name, data)) in outputs.iter_mut().zip(&files) {
        slot.required = data.len();
        slot.name.fill(0);
        slot.name[..name.len()].copy_from_slice(name.as_bytes());
        short |= slot.capacity < data.len();
    }
    if r.phase == 1 {
        return Ok(Outcome::new(0, count, ""));
    }
    if short {
        return Ok(Outcome::new(CAPACITY, count, "payload capacity"));
    }
    for (slot, data) in outputs.iter_mut().zip(files.values()) {
        if !data.is_empty() {
            // SAFETY: All spans were checked before publication. Caller-owned destinations are disjoint and large enough.
            unsafe { std::ptr::copy_nonoverlapping(data.as_ptr(), slot.data, data.len()) }
        }
    }
    Ok(if accepted {
        Outcome::new(0, count, "")
    } else {
        Outcome::new(7, count, "verification report contains a negative verdict")
    })
}

macro_rules! entry{
    ($symbol:ident,$operation:ident)=>{
        #[doc = "# Safety\nThe caller must uphold the allocation, initialization and lifetime rules in bof3objects.h."]
        #[unsafe(no_mangle)]
        pub unsafe extern "C" fn $symbol(request:Request)->Outcome{
            match std::panic::catch_unwind(||{
                // SAFETY: This entry point forwards the documented caller contract.
                unsafe{call(Operation::$operation,request)}
            }){
                Ok(Ok(outcome))=>outcome,
                Ok(Err((status,message)))=>Outcome::new(status,0,&message),
                Err(_)=>Outcome::new(8,0,"internal error"),
            }
        }
    }
}
entry!(bof3objects_index, Index);
entry!(bof3objects_query, Query);
entry!(bof3objects_export, Export);
entry!(bof3objects_import, Import);
entry!(bof3objects_verify, Verify);
