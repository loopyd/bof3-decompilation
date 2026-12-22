pub(super) fn archive(invalid: bool) -> Vec<u8> {
    let mut header = vec![0; 0xc20];
    header[..4].copy_from_slice(b"pBAV");
    header[4..8].copy_from_slice(&7u32.to_le_bytes());
    header[0x12..0x18].copy_from_slice(&[1, 0, 2, 0, 1, 0]);
    header[0x18] = 127;
    header[0x19] = 64;
    header[0x50..0x55].copy_from_slice(&[2, 126, 5, 1, 63]); // sparse program 3, layered tones
    for tone in 0..2 {
        let at = 0x820 + tone * 32;
        header[at..at + 14].copy_from_slice(&[4, 1, 125, 65, 60, 7, 12, 105, 1, 2, 3, 4, 2, 2]);
        header[at + 16..at + 24].copy_from_slice(&[0x80, 0x90, 0xa0, 0xb0, 3, 0, 1, 0]);
    }
    header[0xa22..0xa24].copy_from_slice(&4u16.to_le_bytes());
    let mut body = vec![0x11; 32];
    body[0] = if invalid { 0xf0 } else { 0x0c };
    body[1] = 7; // local start, repeat and end; following bytes remain opaque
    let entries = [(6u16, header), (7u16, body), (0x55u16, vec![1, 2, 3, 4, 5])];
    let mut emi = vec![0; 2048];
    emi[..4].copy_from_slice(&3u32.to_le_bytes());
    emi[8..16].copy_from_slice(b"MATH_TBL");
    for (index, (kind, data)) in entries.into_iter().enumerate() {
        let toc = 16 + index * 16;
        emi[toc..toc + 4].copy_from_slice(&(data.len() as u32).to_le_bytes());
        emi[toc + 4..toc + 8].copy_from_slice(&2u32.to_le_bytes());
        emi[toc + 12..toc + 14].copy_from_slice(&kind.to_le_bytes());
        emi.extend(data);
        emi.resize(emi.len().div_ceil(2048) * 2048, 0xa5);
    }
    emi.extend_from_slice(b"opaque archive trailer");
    emi
}
