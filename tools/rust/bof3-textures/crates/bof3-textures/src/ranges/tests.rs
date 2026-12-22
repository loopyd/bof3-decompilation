use super::*;

fn single_sprite() -> Vec<u8> {
    let mut bytes = Vec::new();
    for word in [16_u32, 32, 100, 112, 4, 0x0001_0001, 1, 0, 4] {
        bytes.extend_from_slice(&word.to_le_bytes());
    }
    bytes.resize(100, 0);
    bytes.extend_from_slice(&[2, 0, 1, 2, 1, 0, 1, 0, 2, 0, 0, 0]);
    bytes.resize(124, 0);
    bytes
}

#[test]
fn replacement_storage_checks_indices_and_alignment_fill() {
    let mut bytes = single_sprite();
    let entry = Entry {
        index: 3,
        offset: 0x8000,
        size: 124,
        ram_ptr: 0x8003_b80c,
        transfer_mode: 0,
        check_word: 16,
    };
    assert_eq!(
        payload_ranges(entry, &bytes)
            .iter()
            .map(|r| r.length)
            .sum::<usize>(),
        124
    );
    for position in [111, 112, 113] {
        bytes[position] = 1;
        assert!(payload_ranges(entry, &bytes).is_empty());
        bytes[position] = 0;
    }
}

#[test]
fn image_allocation_checks_mode_specific_spare_words_and_lzss_length() {
    let mut bytes = single_sprite();
    bytes.splice(32..32, [0x21, 0x04, 0, 0]);
    for offset in [4, 8, 12] {
        bytes[offset] += 4;
    }
    bytes[20] = 3;
    assert!(banks::sprite_storage(&bytes, 1).is_some());
    bytes[32] = 0x22;
    assert!(banks::sprite_storage(&bytes, 1).is_none());

    bytes[20] = 1;
    bytes[24] = 2;
    bytes[28..36].copy_from_slice(&[2, 0, 0, 0, 3, 4, 5, 255]);
    assert!(banks::sprite_storage(&bytes, 1).is_some());
    bytes[28] = 3;
    assert!(banks::sprite_storage(&bytes, 1).is_none());
    bytes[28] = 2;
    bytes[35] = 0;
    assert!(banks::sprite_storage(&bytes, 1).is_none());
}

#[test]
fn bank_references_count_each_stored_literal_once() {
    let mut bank = vec![12, 0, 0, 0, 136, 0, 0, 0, 4, 1, 0, 0];
    bank.extend(single_sprite());
    let mut bytes = vec![128, 1, 0, 0, 255, 255, 16, 120];
    bytes.extend_from_slice(&bank);
    bytes.extend_from_slice(&[0xef, 132, 230, 255]);
    let entry = Entry {
        index: 3,
        offset: 0x8000,
        size: 148,
        ram_ptr: 0x8003_b800,
        transfer_mode: 1,
        check_word: 384,
    };
    let mut cursor = 0;
    for range in payload_ranges(entry, &bytes) {
        assert_eq!(range.offset, cursor);
        cursor += range.length;
    }
    assert_eq!(cursor, 148);
    bytes[4] = 0;
    assert!(
        payload_ranges(entry, &bytes)
            .iter()
            .all(|range| range.offset != 4 && range.offset != 8)
    );
    bytes[4] = 255;
    bytes[145] = 0;
    assert!(payload_ranges(entry, &bytes).is_empty());
}

#[test]
fn effect_terminal_pointer_matches_the_physical_end() {
    let mut bytes = [4, 0, 0, 0, 4, 0, 12, 0, 1, 1, 1, 0, 2, 0, 0, 0];
    let entry = Entry {
        index: 4,
        offset: 0x1800,
        size: 16,
        ram_ptr: 0x800c_3800,
        transfer_mode: 0,
        check_word: 4,
    };
    assert_eq!(
        payload_ranges(entry, &bytes)
            .iter()
            .map(|r| r.length)
            .sum::<usize>(),
        16
    );
    bytes[6] = 13;
    assert!(payload_ranges(entry, &bytes).is_empty());
}

#[test]
fn first_bootstrap_has_one_submitted_row_and_seven_zero_rows() {
    let entry = Entry {
        index: 6,
        offset: 0x2a000,
        size: 0x8000,
        ram_ptr: 0x080f_0201,
        transfer_mode: 3,
        check_word: 0x2222_4400,
    };
    let mut bytes = vec![0; 0x8000];
    bytes[..4].copy_from_slice(&entry.check_word.to_le_bytes());
    let ranges = payload_ranges(entry, &bytes);
    assert_eq!(vram_tile_prefix_bytes(entry, &bytes), Some(0x1000));
    assert_eq!(ranges.len(), 2);
    assert_eq!((ranges[0].offset, ranges[0].length), (0, 0x1000));
    assert_eq!((ranges[1].offset, ranges[1].length), (0x1000, 0x7000));
    assert_ne!(ranges[0].evidence, ranges[1].evidence);

    bytes[0x1000] = 1;
    assert_eq!(payload_ranges(entry, &bytes), &ranges[..1]);
    assert!(payload_ranges(entry, &bytes[..0x7fff]).is_empty());
}

#[test]
fn battle_prefix_requires_a_complete_zero_transfer() {
    let entry = Entry {
        index: 3,
        offset: 0xa000,
        size: 0x4000,
        ram_ptr: 0x8003_b800,
        transfer_mode: 0,
        check_word: 0,
    };
    let mut bytes = vec![0; 0x4000];
    let mut bank = Entry {
        index: 7,
        offset: 0x18000,
        size: 178_944,
        ram_ptr: 0x8003_b800,
        transfer_mode: 1,
        check_word: 0x5100c,
    };
    let range = banks::battle_clear(entry, &bytes, bank).unwrap();
    assert_eq!((range.offset, range.length), (0, 0x4000));
    assert!(banks::battle_clear(entry, &bytes[..0x3800], bank).is_none());
    bank.ram_ptr += 4;
    assert!(banks::battle_clear(entry, &bytes, bank).is_none());
    bank.ram_ptr = entry.ram_ptr;
    bytes[0x3fff] = 1;
    assert!(banks::battle_clear(entry, &bytes, bank).is_none());
}

#[test]
fn party_controller_rejects_missing_dispatchers_and_unknown_hints() {
    for check_word in [32_u32, 33, 51, 52, u32::MAX] {
        let mut bytes = vec![0; 6_616];
        bytes[..4].copy_from_slice(&check_word.to_le_bytes());
        let entry = Entry {
            index: 0,
            offset: 0x800,
            size: 6_616,
            ram_ptr: 0x801c_e400,
            transfer_mode: 0,
            check_word,
        };
        assert!(payload_ranges(entry, &bytes).is_empty());
    }
}
