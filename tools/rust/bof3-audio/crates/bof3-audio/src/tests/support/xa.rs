pub(super) fn sector(file: u8, channel: u8, coding: u8, value: u8) -> Vec<u8> {
    let mut bytes = vec![0xa5; 2336];
    bytes[..8].copy_from_slice(&[file, channel, 0xe4, coding, file, channel, 0xe4, coding]);
    for group in 0..18 {
        let at = 8 + group * 128;
        bytes[at..at + 16].fill(12);
        bytes[at + 16..at + 128].fill(value);
    }
    bytes
}
