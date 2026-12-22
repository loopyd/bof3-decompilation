use crate::machine::{
    bus::Ram,
    clock::Collection,
    cpu::Cpu,
    execution::{ConsumerClock, Execution, NativeProducerProgress},
    interconnect::Interconnect,
    kernel::{
        Kernel,
        exception::calls::{Environment, MissingHook},
    },
    native_queue::{BATCH_FRAMES, CpuAction, Queue, SUBMISSION_FRAMES},
    spu::{
        mixer::NativeSettings,
        noise, reverb, sample,
        transfer::RamControlModel,
        voice::{envelope, ports::DisableModel},
    },
};

#[test]
fn native_callback_and_null_clock_keep_distinct_master_ownership() {
    let mut bus = Interconnect::from_ram(Ram::default());
    bus.configure_gpu_status().unwrap();
    bus.configure_spu_voices(
        sample::Model::EmulatorReference,
        envelope::Model::EmulatorReference,
    )
    .unwrap();
    bus.configure_spu_key_on_delay(6).unwrap();
    bus.configure_spu_native_output(NativeSettings {
        volume: 3,
        mono: false,
        muted: false,
    })
    .unwrap();
    bus.configure_spu_disable(DisableModel::EmulatorReference)
        .unwrap();
    bus.configure_spu_reverb(reverb::Model::EmulatorReference)
        .unwrap();
    bus.configure_spu_noise(noise::State::EmulatorReference { value: 1, count: 0 })
        .unwrap();
    bus.configure_spu_ram_control(RamControlModel::EmulatorReference)
        .unwrap();
    let mut execution = Execution::with_kernel(
        Cpu::pcsx_redux_reset(),
        bus,
        Kernel::default(),
        Environment {
            stack_top: 0x8001_0000,
            global_pointer: 0,
            missing_hook: MissingHook::ReturnFromException,
        },
    )
    .unwrap();
    execution
        .enable_native_audio(ConsumerClock::Null, Collection::Retain)
        .unwrap();
    let batch = (0..10_000)
        .find_map(|_| match execution.step_native_producer().unwrap() {
            NativeProducerProgress::Batch {
                source_frame,
                key_on_mask,
                pre_sample_steps,
                ..
            } => Some((source_frame, key_on_mask, pre_sample_steps)),
            NativeProducerProgress::Advanced => None,
            NativeProducerProgress::Waiting => panic!("first batch cannot block"),
        })
        .unwrap();
    assert_eq!(batch.0, 0);
    assert_eq!(batch.1, 0);
    assert!(batch.2.iter().all(|step| *step == batch.2[0]));
    assert_eq!(
        execution.native_audio_queue().unwrap().staged_frames(),
        BATCH_FRAMES as u32
    );
    execution.native_audio_callback(12, 2).unwrap();
    assert_eq!(execution.native_delivered_frames().unwrap(), 12);
    assert_eq!(execution.native_audio_queue().unwrap().master_frames(), 0);
    assert_eq!(
        execution
            .advance_native_null_clock(12, 2)
            .unwrap()
            .new_frames,
        24
    );
}

#[test]
fn native_queue_tracks_underflow_and_cpu_goal_without_inventing_source_frames() {
    let mut queue = Queue::fresh();
    for _ in 0..SUBMISSION_FRAMES / BATCH_FRAMES {
        queue.submit45([[10, -10]; BATCH_FRAMES]).unwrap();
    }
    assert!(!queue.producer_waiting());
    assert_eq!(queue.source_enqueued(), SUBMISSION_FRAMES as u64);
    assert_eq!(queue.queued_frames(), SUBMISSION_FRAMES as u32);
    let block = queue.dequeue(SUBMISSION_FRAMES + 1).unwrap();
    assert_eq!(block.source_frame, 0);
    assert_eq!(block.available, SUBMISSION_FRAMES as u32);
    assert_eq!(block.frames[SUBMISSION_FRAMES - 1], [10, -10]);
    assert_eq!(block.frames[SUBMISSION_FRAMES], [0, 0]);
    assert_eq!(queue.source_dequeued(), SUBMISSION_FRAMES as u64);
    assert_eq!(queue.cpu_decision(768).unwrap().action, CpuAction::Wait);
    queue.publish_cpu_goal().unwrap();
    assert_eq!(queue.goal(), 1);
    assert_eq!(queue.previous_cycles(), 768);
    assert!(!queue.advance_master(1, 1).unwrap().triggered);
    assert!(queue.advance_master(1, 1).unwrap().triggered);
    assert!(queue.poll_release().unwrap());
    assert_eq!(queue.cpu_frames(), 1);
}
