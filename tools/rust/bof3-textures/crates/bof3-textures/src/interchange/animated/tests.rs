use super::*;
use crate::interchange::preview::SpriteFrameContext;

const IMAGE: usize = 28;
const PROGRAM: usize = 162;

fn resource() -> Resource {
    serde_json::from_value(serde_json::json!({
        "id": "example.emi#entry-001",
        "source": "example.emi",
        "entry": 1,
        "offset": 2048,
        "size": 512,
        "sha256": "",
        "kind": "sprite-bank",
        "categories": [],
        "storage": "raw",
        "decode": "supported",
        "pack": "supported",
        "evidence_status": "test",
        "evidence": [],
        "dependencies": [],
        "uses": [],
        "findings": []
    }))
    .unwrap()
}

fn sprite(steps: &[[u8; 2]], mode: PlaybackMode) -> (Vec<u8>, AnimationContext) {
    let mut bank = vec![0; PROGRAM];
    for (index, value) in [16u32, 92, 160, 0, 4].into_iter().enumerate() {
        bank[index * 4..index * 4 + 4].copy_from_slice(&value.to_le_bytes());
    }
    bank[20..24].copy_from_slice(&[4, 0, 8, 0]);
    for row in bank[IMAGE..92].as_chunks_mut::<8>().0 {
        row[..4].fill(0x11);
        row[4..].fill(0x22);
    }
    bank[92] = 4;
    for (index, color) in [0u16, 31, 0x8000, 0x03e0, 0x7c00, 0x7c00]
        .into_iter()
        .enumerate()
    {
        bank[96 + index * 2..98 + index * 2].copy_from_slice(&color.to_le_bytes());
    }
    bank[160] = 2;
    bank.extend([4, steps.len() as u8]);
    bank.extend(steps.as_flattened());
    let table = bank.len();
    bank.extend([8, 0, 19, 0, 25, 0, 26, 0]);
    bank.extend([2, 0, 0, 0, 0, 0, 0, 0, 0, 8, 0]);
    bank.extend([1, 0, 254, 1, 0, 0]);
    bank.push(0);
    bank.extend([1, 128, 3, 0, 8, 0]);
    let end = bank.len();
    bank[12..16].copy_from_slice(&(end as u32).to_le_bytes());
    bank.extend([0; 3]);
    let mut cells = Vec::new();
    let indexes = steps
        .iter()
        .filter(|[duration, _]| *duration < 128)
        .map(|[_, cell]| *cell)
        .collect::<BTreeSet<_>>();
    for index in indexes {
        let offset = table + usize::from(bank[table + usize::from(index) * 2]);
        cells.push(FrameContext::SpriteBank(SpriteFrameContext {
            root: 0,
            image: 0,
            palette: 0,
            palette_stage: None,
            cell_offset: offset,
            entity: vec![0; 96],
            graph_type: 0,
            texture_origin: [0, 0],
            palette_origin: [0, 480],
            draw_mode: 0xe100_0000,
            texture_window: 0xe200_0000,
            part_order: (0..usize::from(bank[offset])).collect(),
        }));
    }
    (
        bank,
        AnimationContext {
            program_offset: PROGRAM,
            start_step: 0,
            mode,
            updates_per_second: 60,
            cells,
        },
    )
}

#[test]
fn staged_transformation_preserves_palette_and_checks_the_actor() {
    let (mut bank, mut context) = sprite(&[[2, 1]], PlaybackMode::ForwardStop);
    bank[IMAGE..92].fill(1);
    bank[IMAGE] = 0;
    let mut resource = resource();
    resource.load_argument = Some(0x8003_b80c);
    resource.battle_request = Some(
        serde_json::from_value(serde_json::json!({
            "slot": 521, "lba": 56083, "roots": [{"start": 0x8003_b80cu32, "end": 0x8005_680cu32}],
            "route": {"kind": "transformation", "forms": [25], "sides": [0], "hints": [0]}
        }))
        .unwrap(),
    );
    let FrameContext::SpriteBank(cell) = &mut context.cells[0] else {
        unreachable!()
    };
    cell.palette_stage = Some(preview::PaletteStage::BattleStp);
    cell.texture_origin = [320, 0];
    cell.palette_origin = [0, 495];
    cell.draw_mode = 0xe100_0085;
    cell.entity.resize(0x82, 0);
    cell.entity[0] = 1;
    cell.entity[0x24..=0x28].copy_from_slice(&[1, 5, 0, 120, 2]);
    cell.entity[0x4c..0x50].copy_from_slice(&0x8003_b80cu32.to_le_bytes());
    let inputs = Inputs::Sprite {
        resource: &resource,
        bank: &bank,
    };
    let sequence = Sequence::bind(inputs, &context).unwrap();
    let image = sequence.encode_apng(60).unwrap();
    let frame = &png::decode_apng(&image).unwrap().images[0];
    assert_eq!(frame.words[0], 0);
    assert!(frame.words[1..].iter().all(|&word| word == 0x801f));
    let metadata = sequence.metadata(&context);
    assert_eq!(
        sequence
            .repack(inputs, &context, &metadata, &image)
            .unwrap()
            .bank,
        bank
    );
    for (field, value) in [(0, 0x41), (5, 2), (0x4c, 0), (0x80, 0x80)] {
        let mut invalid = context.clone();
        let FrameContext::SpriteBank(cell) = &mut invalid.cells[0] else {
            unreachable!()
        };
        cell.entity[field] = value;
        assert!(Sequence::bind(inputs, &invalid).is_err());
    }
}

#[test]
fn common_canvas_preserves_occlusion_empty_cells_and_flip() {
    let (bank, context) = sprite(&[[2, 0], [0, 1], [4, 2], [1, 3]], PlaybackMode::ForwardStop);
    let resource = resource();
    let inputs = Inputs::Sprite {
        resource: &resource,
        bank: &bank,
    };
    let sequence = Sequence::bind(inputs, &context).unwrap();
    let metadata = sequence.metadata(&context);
    assert_eq!(metadata.origin, [-2, 0]);
    assert_eq!((metadata.width, metadata.height), (13, 9));
    assert_eq!(metadata.trace.frames[1].ticks, 256);
    let frames = sequence.render();
    assert_eq!(frames[0].words[2], 0x8000);
    assert_eq!(frames[1].words[13], 31);
    assert!(frames[2].words.iter().all(|&w| w == 0));
    for (binding, frame) in context.cells.iter().zip(&frames) {
        let FrameContext::SpriteBank(c) = binding else {
            unreachable!()
        };
        if c.part_order.is_empty() {
            continue;
        }
        let direct = preview::sprite_frame(&resource, &bank, c).unwrap();
        for (pixel, &word) in direct.image.words.iter().enumerate() {
            let x = (direct.origin_x + 2) as usize + pixel % direct.image.width;
            let y = direct.origin_y as usize + pixel / direct.image.width;
            assert_eq!(frame.words[y * frame.width + x], word);
        }
    }
}

#[test]
fn repeated_visible_and_hidden_edits_are_reconciled() {
    let (bank, context) = sprite(&[[2, 0], [1, 1], [2, 0]], PlaybackMode::ForwardStop);
    let resource = resource();
    let inputs = Inputs::Sprite {
        resource: &resource,
        bank: &bank,
    };
    let sequence = Sequence::bind(inputs, &context).unwrap();
    let mut frames = sequence.render();
    frames[0].words[2] = 0x03e0;
    let conflict = sequence
        .apply(inputs, &context, &frames, &[2, 1, 2], 1)
        .err()
        .unwrap();
    assert!(matches!(conflict, Error::Conflict(_)));
    assert!(conflict.to_string().contains("frames [0, 2]"));
    assert!(conflict.to_string().contains("example.emi"));
    assert!(conflict.to_string().contains("image 20"));
    assert!(conflict.to_string().contains("byte 4"));
    frames[2].words[2] = 31;
    assert!(matches!(
        sequence.apply(inputs, &context, &frames, &[2, 1, 2], 1),
        Err(Error::Conflict(_))
    ));
    frames[2].words[2] = 0x03e0;
    frames[1].words[10] = 0x03e0;
    let hidden = sequence
        .apply(inputs, &context, &frames, &[2, 1, 2], 1)
        .err()
        .unwrap();
    assert!(hidden.to_string().contains("frames [0, 1, 2]"));
    frames[1].words[10] = 31;
    let output = sequence
        .apply(inputs, &context, &frames, &[3, 1, 2], 1)
        .unwrap();
    let mut expected = bank.clone();
    expected[IMAGE + 4] = 0x23;
    expected[PROGRAM + 2] = 3;
    assert_eq!(output.bank, expected);
    assert!(output.affected.iter().any(|s| s.contains("frames [0, 2]")));
}

#[test]
fn exact_apng_round_trips_stop_intro_loop_and_repeated_reverse_step() {
    type Case<'a> = (&'a [[u8; 2]], PlaybackMode, Option<usize>, u32, &'a [u16]);
    let cases: &[Case<'_>] = &[
        (
            &[[2, 0], [0, 1], [3, 0], [4, 2]],
            PlaybackMode::ForwardStop,
            None,
            1,
            &[2, 256, 3, 4],
        ),
        (
            &[[2, 0], [0, 1], [128, 1]],
            PlaybackMode::ForwardLoop,
            Some(1),
            1,
            &[2, 256],
        ),
        (
            &[[2, 0], [1, 1]],
            PlaybackMode::ForwardLoop,
            Some(0),
            0,
            &[2, 1],
        ),
        (&[[3, 3]], PlaybackMode::ReverseLoop, Some(1), 1, &[3, 3]),
    ];
    for &(steps, mode, repeat, plays, expected) in cases {
        let (bank, context) = sprite(steps, mode);
        let resource = resource();
        let inputs = Inputs::Sprite {
            resource: &resource,
            bank: &bank,
        };
        let sequence = Sequence::bind(inputs, &context).unwrap();
        let image = sequence.encode_apng(context.updates_per_second).unwrap();
        let metadata = sequence.metadata(&context);
        assert_eq!(metadata.trace.repeat_from, repeat);
        let decoded = png::decode_apng(&image).unwrap();
        assert_eq!(decoded.plays, plays);
        assert_eq!(
            decoded.delays,
            expected
                .iter()
                .map(|&ticks| [ticks, 60])
                .collect::<Vec<_>>()
        );
        let equivalent = decoded
            .delays
            .iter()
            .map(|&[num, den]| [2 * num, 2 * den])
            .collect::<Vec<_>>();
        let saved = png::encode_apng(&decoded.images, &equivalent, plays).unwrap();
        assert_eq!(
            sequence
                .repack(inputs, &context, &metadata, &saved)
                .unwrap()
                .bank,
            bank
        );
        assert_eq!(
            sequence
                .repack(inputs, &context, &metadata, &image)
                .unwrap()
                .bank,
            bank
        );
        assert!(
            metadata
                .trace
                .frames
                .iter()
                .all(|slot| slot.cell_offset > PROGRAM)
        );
    }
}

#[test]
fn apng_partial_resave_and_one_tick_edit_use_original_slots() {
    let (bank, context) = sprite(&[[2, 3], [3, 3]], PlaybackMode::ForwardStop);
    let resource = resource();
    let inputs = Inputs::Sprite {
        resource: &resource,
        bank: &bank,
    };
    let sequence = Sequence::bind(inputs, &context).unwrap();
    let image = sequence.encode_apng(context.updates_per_second).unwrap();
    let metadata = sequence.metadata(&context);
    let mut partial = Vec::new();
    let mut encoder = ::png::Encoder::new(&mut partial, 8, 8);
    encoder.set_color(::png::ColorType::Rgba);
    encoder.set_animated(2, 1).unwrap();
    let mut writer = encoder.write_header().unwrap();
    writer.set_frame_delay(1, 30).unwrap();
    writer.write_image_data(&[0, 0, 0, 128].repeat(64)).unwrap();
    writer.set_frame_dimension(1, 1).unwrap();
    writer.set_frame_position(6, 6).unwrap();
    writer.set_frame_delay(5, 0).unwrap();
    writer.set_blend_op(::png::BlendOp::Over).unwrap();
    writer.write_image_data(&[0, 0, 0, 0]).unwrap();
    writer.finish().unwrap();
    assert_eq!(
        sequence
            .repack(inputs, &context, &metadata, &partial)
            .unwrap()
            .bank,
        bank
    );
    let mut decoded = png::decode_apng(&image).unwrap();
    for frame in &mut decoded.images {
        frame.words[0] = 0x03e0;
    }
    decoded.delays[0] = [3, 60];
    let edited = png::encode_apng(&decoded.images, &decoded.delays, 1).unwrap();
    let result = sequence
        .repack(inputs, &context, &metadata, &edited)
        .unwrap();
    let mut expected = bank.clone();
    expected[IMAGE + 7] = 0x32;
    expected[PROGRAM + 2] = 3;
    assert_eq!(result.bank, expected);
    let reopened = Sequence::bind(
        Inputs::Sprite {
            resource: &resource,
            bank: &expected,
        },
        &context,
    )
    .unwrap();
    let saved = reopened.encode_apng(context.updates_per_second).unwrap();
    assert_eq!(png::decode_apng(&saved).unwrap(), decoded);
}

#[test]
fn apng_rejects_fractional_delays_structural_changes_and_unbound_pixels() {
    let (bank, context) = sprite(&[[2, 0], [3, 1], [4, 2]], PlaybackMode::ForwardStop);
    let resource = resource();
    let inputs = Inputs::Sprite {
        resource: &resource,
        bank: &bank,
    };
    let sequence = Sequence::bind(inputs, &context).unwrap();
    let image = sequence.encode_apng(context.updates_per_second).unwrap();
    let metadata = sequence.metadata(&context);
    let decoded = png::decode_apng(&image).unwrap();
    let refuse = |frames: &[WordImage], delays: &[[u16; 2]], plays, reason: &str| {
        let edited = png::encode_apng(frames, delays, plays).unwrap();
        let error = sequence
            .repack(inputs, &context, &metadata, &edited)
            .err()
            .unwrap();
        assert!(error.to_string().contains(reason), "{error}");
    };
    refuse(&decoded.images, &decoded.delays, 0, "loop");
    refuse(&decoded.images[..2], &decoded.delays[..2], 1, "frame count");
    let mut delays = decoded.delays.clone();
    delays[1] = [1, 59];
    refuse(&decoded.images, &delays, 1, "whole number");
    delays[1] = [128, 60];
    refuse(&decoded.images, &delays, 1, "cannot store");
    let mut frames = decoded.images.clone();
    frames[0].words[0] = 31;
    refuse(&frames, &decoded.delays, 1, "no mapped source");
    frames[0] = decoded.images[0].clone();
    frames[0].words[2] = 0x7c00;
    refuse(&frames, &decoded.delays, 1, "more than one");
    frames[0] = decoded.images[0].clone();
    frames.swap(0, 1);
    frames[2].words[0] = 31;
    refuse(&frames, &decoded.delays, 1, "permutation");
    let mut forged = metadata.clone();
    forged.cells[0].origin[0] += 1;
    assert!(sequence.repack(inputs, &context, &forged, &image).is_err());
    let mut missing = context.clone();
    missing.updates_per_second = 0;
    assert!(Sequence::bind(inputs, &missing).is_err());
    missing = context.clone();
    missing.cells.pop();
    assert!(Sequence::bind(inputs, &missing).is_err());
}
