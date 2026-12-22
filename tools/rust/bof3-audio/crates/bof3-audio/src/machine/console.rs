use super::{
    bus::{Bus, Width},
    cpu::Cpu,
    image::executable::ram_offset,
};
use crate::Result;

const FORMAT_BYTES: u32 = 4096;
const MAX_FORMATTED_BYTES: usize = 1024 * 1024;

enum Conversion {
    Decimal,
    Hex(usize),
    String,
}

pub(super) fn validate_puts(cpu: &Cpu, bus: &mut impl Bus) -> Result<()> {
    let address = cpu.register(4);
    if address == 0 {
        return Err("diagnostic puts requires a nonnull RAM string".into());
    }
    if read_text(bus, address, "diagnostic puts string")?
        .iter()
        .any(|byte| !matches!(byte, b'\n' | b'\r' | 0x20..=0x7e))
    {
        return Err("diagnostic puts supports printable ASCII, CR and LF only".into());
    }
    Ok(())
}

pub(super) fn validate_printf(cpu: &Cpu, bus: &mut impl Bus) -> Result<()> {
    let format = read_format(bus, cpu.register(4))?;
    let mut argument = 0;
    let mut remaining = MAX_FORMATTED_BYTES;
    let mut input = format.as_slice();
    while let Some((&byte, rest)) = input.split_first() {
        input = rest;
        let width = if byte != b'%' {
            1
        } else if let Some(rest) = input.strip_prefix(b"%") {
            input = rest;
            1
        } else {
            let (conversion, rest) =
                match input {
                    [b'd', rest @ ..] => (Conversion::Decimal, rest),
                    [b'0', width @ (b'2' | b'4' | b'8'), b'x', rest @ ..] => {
                        (Conversion::Hex(usize::from(*width - b'0')), rest)
                    }
                    [b's', rest @ ..] => (Conversion::String, rest),
                    _ => return Err(
                        "unsupported diagnostic format; expected %d, %02x, %04x, %08x, %s or %%"
                            .into(),
                    ),
                };
            input = rest;
            let value = read_argument(cpu, bus, argument)?;
            argument += 1;
            match conversion {
                Conversion::Decimal => {
                    let signed = value as i32;
                    signed.unsigned_abs().max(1).ilog10() as usize + 1 + usize::from(signed < 0)
                }
                Conversion::Hex(padding) => padding.max(value.max(1).ilog(16) as usize + 1),
                Conversion::String if value == 0 => b"(null)".len(),
                Conversion::String => read_text(bus, value, "diagnostic string")?.len(),
            }
        };
        remaining = remaining
            .checked_sub(width)
            .ok_or("diagnostic output capacity exceeded")?;
    }
    Ok(())
}

fn read_format(bus: &mut impl Bus, address: u32) -> Result<Vec<u8>> {
    if address == 0 {
        return Ok(Vec::new());
    }
    read_text(bus, address, "diagnostic format")
}

fn read_text(bus: &mut impl Bus, address: u32, name: &str) -> Result<Vec<u8>> {
    let mut bytes = Vec::new();
    for offset in 0..FORMAT_BYTES {
        let current = address
            .checked_add(offset)
            .ok_or_else(|| format!("{name} address overflows"))?;
        ram_offset(current, 1)?;
        let byte = bus.read(current, Width::Byte)? as u8;
        if byte == 0 {
            return Ok(bytes);
        }
        bytes.push(byte);
    }
    Err(format!("{name} exceeds 4096 bytes including NUL").into())
}

fn read_argument(cpu: &Cpu, bus: &mut impl Bus, index: u32) -> Result<u32> {
    if index < 3 {
        return Ok(cpu.register(index as usize + 5));
    }
    let offset = (index - 3)
        .checked_mul(4)
        .and_then(|offset| offset.checked_add(16))
        .ok_or("diagnostic argument offset overflows")?;
    let address = cpu
        .register(29)
        .checked_add(offset)
        .ok_or("diagnostic argument address overflows")?;
    if address & 3 != 0 {
        return Err("diagnostic stack argument is unaligned".into());
    }
    ram_offset(address, 4)?;
    Ok(bus.read(address, Width::Word)?)
}
