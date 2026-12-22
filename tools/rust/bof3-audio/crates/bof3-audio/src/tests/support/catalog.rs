pub(super) fn bank() -> Vec<u8> {
    let mut bytes = vec![0; 0x820 + 2 * 512 + 512];
    bytes[..4].copy_from_slice(b"pBAV");
    bytes[4..8].copy_from_slice(&7u32.to_le_bytes());
    for (at, value) in [(0x12, 2u16), (0x14, 3), (0x16, 2)] {
        bytes[at..at + 2].copy_from_slice(&value.to_le_bytes());
    }
    bytes[0x20 + 3 * 16] = 2;
    bytes[0x20 + 88 * 16] = 1;
    for (block, program, count) in [(0, 3u16, 2), (1, 88, 1)] {
        for index in 0..count {
            let at = 0x820 + block * 512 + index * 32;
            bytes[at + 2] = 100;
            bytes[at + 4] = 60;
            bytes[at + 5] = 200;
            bytes[at + 7] = 127;
            bytes[at + 20..at + 22].copy_from_slice(&program.to_le_bytes());
            bytes[at + 22..at + 24].copy_from_slice(&(index as u16 + 1).to_le_bytes());
        }
    }
    let table = 0x820 + 2 * 512;
    // Index zero is the transferred prefix before the first sample, in 8-byte units.
    bytes[table..table + 2].copy_from_slice(&321u16.to_le_bytes());
    bytes[table + 2..table + 4].copy_from_slice(&2u16.to_le_bytes());
    bytes[table + 4..table + 6].copy_from_slice(&4u16.to_le_bytes());
    bytes
}

pub(super) fn sequences() -> Vec<u8> {
    let mut bytes = b"pQES\0\0".to_vec();
    for id in [12u16, 12, 19, 20] {
        bytes.extend(id.to_be_bytes());
        bytes.extend(48u16.to_be_bytes());
        bytes.extend([0x07, 0xa1, 0x20, 4, 2]);
        bytes.extend(3u32.to_be_bytes());
        bytes.extend([0, 0xff, 0x2f]);
    }
    bytes.extend([0; 8]);
    bytes
}

pub(super) fn archive() -> Vec<u8> {
    let entries = [
        (6u16, bank()),
        (0, vec![0x91; 17]),
        (10, sequences()),
        (7, vec![0; 321 * 8 + 48]),
    ];
    let mut bytes = vec![0; 2048];
    bytes[..4].copy_from_slice(&(entries.len() as u32).to_le_bytes());
    bytes[8..16].copy_from_slice(b"MATH_TBL");
    for (index, (kind, payload)) in entries.iter().enumerate() {
        let at = 16 + index * 16;
        bytes[at..at + 4].copy_from_slice(&(payload.len() as u32).to_le_bytes());
        bytes[at + 12..at + 14].copy_from_slice(&kind.to_le_bytes());
        bytes.extend(payload);
        bytes.resize(bytes.len().div_ceil(2048) * 2048, 0xa5);
    }
    bytes
}
