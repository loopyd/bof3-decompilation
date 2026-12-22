# Owned audio guest driver

Cargo builds the authored little-endian MIPS I assembly and linker layout
with GNU Make, `sha256sum` and the approved `mipsel-none-elf` GNU binutils.
The repository defaults to `toolchains/psyqo/bin/`. For a source package,
set `CROSS_COMPILE` to an absolute prefix or to `mipsel-none-elf-` if the
tools are on `PATH`. These commands build the CLI and inspect its embedded
guest from the repository or source package root.

```sh
export CROSS_COMPILE=/path/to/bin/mipsel-none-elf-
rustup run 1.98.1 cargo build --release --locked --offline \
  --manifest-path tools/rust/bof3-audio/Cargo.toml \
  --target-dir build/tools/rust/bof3-audio -p bof3-audio-cli
build/tools/rust/bof3-audio/release/bof3-audio doctor --json
```

The library [build script](../crates/bof3-audio/build.rs) invokes
`bof3-audio-driver` in the package's private Cargo output directory.
It tracks the assembly, linker layout, Makefile and selected tool binaries.
You can set `AS`, `LD`, `OBJCOPY` and `NM` independently.
A missing tool or invalid artifact fails the build. Building uses no game
executable, BIOS, disc image or extraction cache. The CLI, Rust library and
C library embed the guest and require no driver files or build tools at runtime.

For development, export the same artifacts independently with GNU Make.

```sh
make -C tools/rust/bof3-audio/driver bof3-audio-driver \
  CROSS_COMPILE="$CROSS_COMPILE" OUT="$PWD/out/audio/driver"
sha256sum out/audio/driver/kernel.bin out/audio/driver/kernel.sym \
  out/audio/driver/kernel.json
```

`OUT` defaults to `out/audio/driver/` under the repository or package root.
The target also writes `kernel.elf` and `kernel.map`. The
`bof3.audio-driver/v1` manifest declares `mips1-le-o32` and hashes the binary
and symbol bytes. Compare the three digests above with `driver.image_sha256`,
`driver.symbols_sha256` and `driver.manifest_sha256` in the doctor report.

The low image, mutable state and stacks occupy the reserved
`0x80020000..0x80050000` arena. The initializer copies the packed 628-byte
scheduler to `0x8016C548..0x8016C7BC`; reserve that execution range separately.
The linker checks both allocations. Source comments retain original US function
ranges, data identities and provenance hashes.

The [artifact parser](../crates/bof3-audio/src/machine/driver/artifact.rs)
validates the schema, ABI, hashes, required symbols, entry point and allocation
bounds at build time and when loading the embedded image. The private
[guest runtime](../crates/bof3-audio/src/machine/driver.rs) starts the CPU at reset
with zeroed RAM and explicit event, exception, timer, DMA and SPU service bindings.
`Image::reset_rom` constructs the immutable 512 KiB owned ROM used by this path.
Its position-independent reset block begins at `0xBFC00000`; the linked image
follows at ROM offset `0x1000`. Guest instructions configure BIU and SPU memory
control, copy that image into RAM, and enter `audio_calls_start`. The startup
call report begins at reset and includes these loading instructions. The same
ROM can be supplied to a native reference without an executable handoff.
Service startup uses the
1,024-byte initialization stack and separate 4,096-byte exception stack.
Startup owns RAM `0x80..0x90` for the CPU exception vector,
`0xA0..0xD0` for the A0/B0/C0 entry vectors and
`0x100..0x128` for kernel descriptors. A0/13,3F,72, B0/07..0D,17..19,20,3F,5B and
C0/03,0A execute those vectors and relocated service tables before their owned
guest bodies. The loader requires the current vector symbols, checks their eighteen table bindings
and verifies the installed bytes. Direct body guards remain active.
CPU exceptions enter the installed vector before the linked scanner. Functional
callback return traps claim their ROM addresses only while their calls are active.
The ELF entry `audio_calls_start` needs no incoming stack or GP. It calls
`audio_driver_start`, which disables
interrupts, selects the initialization stack, calls the kernel initializer and
disables automatic PAD acknowledgement through B0/5B. Guest instructions then
select GP zero, foreground SP `0x801FFF00` and status `0x401`. It returns V0 zero
to the dispatcher. Startup stops at `audio_call_return`. The startup call report
and read-only observer include this whole sequence, and its instructions advance
the selected audio clock.
Sound initialization, layout selection and host-fed bank/SEP transfer follow
as separate guest calls. No original ROM or game installation is required.

At `audio_call_return`, the host supplies an entry and eight argument words through
the read-only `audio_call_arguments` port at `0x1F700000..0x1F700024`. The guest branch enters
`audio_call_enter`, reserves a 32-byte o32 outgoing frame, copies four stack
arguments, loads A0 through A3 and executes JALR. The dispatcher restores SP
before reaching `audio_call_return` again. Four-argument calls supply zeros for
the stack arguments. The callee must preserve the o32 stack and return through
RA. The host verifies SP restoration and does not reset PC or call registers.
The port accepts aligned word reads. Another command requires all nine words to
have been read and execution to have returned to the dispatcher.
Calls cannot target the dispatcher itself. Invalid stack state, failed observers
and unfinished calls terminate owned execution, retaining its advanced state.

The host supplies media bytes through the read-only port at
`0x1F710000..0x1F720000`. Header, sequence, auxiliary cue, XA disc-location
and cancellation-input copies execute `audio_staging_copy`, a
forward byte copy with A0 destination, A1 source, A2 length and V0 destination.
Each copy appears in its initialization or control call report, and its instructions reach the
read-only observer and audio scheduler. Media admission requires the dispatcher
return boundary. The host rejects lengths above 64 KiB; guest reads must be
aligned and within the supplied bytes, and stores to either input port fail.
VB chunks retain their original guest DMA transfers and preserved padding.
Each chunk first executes `audio_staging_copy` into the cleared,
64-byte-aligned `audio_staging_transfer` buffer. This buffer holds 2,048 bytes
inside the owned arena. The copy includes DMA padding, appears in preparation
reports and advances the selected instruction and audio clocks before DMA.
These ports are an owned host input ABI. Publishing inputs adds no guest cycles;
their reads, argument loads and RAM copies execute through the CPU and selected
clocks. No host RAM or register edits admit production commands or media. Native
comparisons can supply the same immutable inputs through the existing unknown
memory read hook. This does not model physical expansion hardware or establish
complete music, SFX and XA history acceptance. Explicit original EXE development
execution retains its separate host-entry and direct-copy context, including
the RAM transfer window at `0x80010000`.

Owned diagnostic `puts` and `printf` execute guest instructions and emit byte
writes at the PCSX-Redux debug-character port `0x1F802080`. Startup configures a
64 KiB capture, available through `Interconnect::diagnostic_output`. Entry guards
validate RAM strings, formats and the 96-byte aligned printf frame. Strings must
terminate within 4,096 bytes. `puts` accepts printable ASCII, CR and LF and preserves
V0. `printf` accepts `%d`, `%02x`, `%04x`, `%08x`, `%s` and `%%`. A null format is
empty and a null `%s` prints `(null)`. Its V0 counts expanded fields and `%%` bytes.
Literal format bytes are excluded from that count. Unsupported formats, invalid
buffers and capture overflow fail execution. This ABI captures diagnostics through
the emulator port and has its own guest instruction timing.

The production bank loader selects the cooperative audio context before service
startup. It primes synthesis before the first instruction and retains producer,
consumer and CPU retirement state across initialization, upload and playback.
The [audio README](../README.md#development-native-audio-scheduling) defines its
fixed quantum, consumer chunk and ownership rules.

B0/0A `WaitEvent` validates the handle against the live event allocation before
entering its guest body. READY becomes BUSY and returns 1. Initial BUSY waits on
the selected record until READY; other initial states return 0. The loop keeps
that record pointer across IRQ save and return, including after descriptor
relocation, disable or close. Delivery still requires an enabled matching event.

OpenEvent, CloseEvent, TestEvent, EnableEvent, DisableEvent and UnDeliverEvent
execute guest instructions against the live event allocation. OpenEvent scans
for the lowest free slot through its guest helper and preserves the original
record write order and 48-byte frame. Its caller supplies four writable argument
words above SP. Entry guards reject malformed descriptors, out-of-range handles,
unsupported open modes and invalid frames or return addresses before the first
body instruction. The instruction that consumes an argument determines which
side of an incoming delayed load the guard validates.

The guest `setjmp` body preserves the original twelve stores. Its first store
uses A0 and RA before an incoming delayed load; later stores use the retired
values. Hook registration writes the live hook-pointer cell without changing V0.
PAD and counter acknowledgement controls exchange their owned RAM flags. Startup
initializes PAD acknowledgement to 1 and executes its guest control to select 0
before enabling interrupts. SysDeqIntRP follows the live finite exception chain,
compares exact pointer values and leaves the detached node's next link intact.
Entry guards retain buffer, frame, priority, counter-index and chain limits.

`Image::start_scheduled` accepts device configuration before the first reset
instruction and a resolver for audio waits. The resolver orders producer and
consumer work without restarting the guest call. `Execution::call_scheduled`
uses the same resolver for later bounded calls. Each wait poll counts toward
the call's transition limit. These APIs require the caller to supply a schedule;
they do not establish native startup timing.

`Image::start_cd` also attaches a reset CD host and the caller's paused `Drive`.
Its optional `Media` input attaches raw backing, then the caller's configuration
callback selects device models and audio scheduling before the first startup instruction.
The automatic controller starts at the owned execution clock's current tick.
The method executes `audio_cd_initialize(1)` with a 3,000,000-transition limit,
running guest callback registration, Nop, Init, Demute, IRQ draining and SPU CD setup.
It returns `CdStarted` with the service startup and CD initialization call records.
An active drive, failed guest call or unsuccessful initializer returns an error.
The supplied drive declares an authenticated, closed, spinning disc context;
startup does not establish authentication. XA decoder history and media LBAs
require separate explicit bindings. The image supplies the US selector tables
and their pointers. Production XA rendering primes the cooperative producer
before startup and discards callbacks until capture begins. Its clock continues
through service, CD and sound initialization. The API requires explicit audio
configuration and retains the selected context across later guest calls.

The `audio_xa_select_cue` leaf takes a packed cue ID in A0. The signed upper
value `A0 >> 12` must be 0, 1 or 2; the low 12 bits select the cue. The three live
`audio_xa_table_pointers` start bound to complete US halfword tables supplied by
`audio/tables.s`. Before calling, populate `audio_xa_file_lbas` at each selected
file slot. A low-level caller that replaces a table pointer owns its full walk.
The adjacent `audio_xa_file_slots` words default to 681, 434 and 682. Slots
may change within the allocated 0..682 index range when their LBA is supplied.
Every halfword reached by the original high-bit table walk, including the
selected pair, must exist. Tables may alias live state; the guest reads them
in original instruction order. Zeroed pointers or LBA storage do not configure
a source, and the leaf does not validate these caller preconditions.

The 56-byte `audio_xa_state` preserves original field offsets. The selector
writes the start LBA at +0, stop threshold at +4, current LBA at +8, filter
file at +0x28 and channel at +0x29. Other bytes remain live and untouched.
The stop threshold is a scheduler input, not an accepted audible endpoint.
The `audio_xa_start` entry takes the same packed ID in A0 and requires the
same table/LBA bindings. It selects the cue, initializes the original control fields, writes the
start position at state +0x2C and installs `audio_xa_completion_callback` in the
shared `audio_cd_sync_callback` word. V0 returns the previous callback pointer.
START preserves the completion byte at +0x22 and poll halfword at +0x12; callers
must retain their live values across repeated calls. It also clears the separate
`audio_xa_start_clear_byte`, which state 7 sets to 3; other uses remain unresolved.

`audio_cd_int_to_position` takes a signed LBA in A0 and a writable three-byte
output in A1, returning that output pointer in V0. It preserves the original
unchecked 32-bit arithmetic and stores bytes at +2, +1, then +0. The host's
validated BCD domain is -150..449849; this guest entry does not enforce it.
`audio_cd_set_sync_callback` replaces the shared callback word with A0 and
returns its previous value without invoking either callback.

The completion callback takes the completion code in A0 and response pointer
in A1. Code 2 sets state +0x22 to 1 before copying eight live response bytes,
indices 7 through 0, into state +0x18..+0x1F. Other codes set +0x22 to 255
without reading A1. Overlapping response and state buffers follow that exact
order.

The standalone state entries `audio_xa_state_0`, `audio_xa_state_2` and
`audio_xa_state_7` take no arguments and use the same live state. State 0 clears
the timer and completion fields. States 2 and 7 treat completion as a signed byte and
on negative completion compare the old signed halfword retry count with six
while incrementing its stored halfword. State 2 advances positive completion to
state 3. On positive completion, state 7 clears state, timer and completion,
writes 2 at +0x23 and 3 to the separate byte, and exchanges the callback
with NULL; V0 then returns the previous callback pointer.
Zero completion leaves those state fields unchanged. These entries preserve
original register results on their other paths.

`audio_xa_response_has_bit4` returns Boolean bit4 of response byte +0x18.
`audio_xa_is_idle` returns true only when state +0x21 is zero.
`audio_cd_position_to_int` takes three readable bytes in A0 and returns the
signed LBA in V0, subtracting the 150-frame lead-in. It reads offsets +0, +1
and +2 in order, clobbers A0 and converts unchecked nibbles, including invalid
BCD. It performs no writes and preserves HI/LO.

`audio_xa_tick` dispatches all nine states through the live signed state byte.
The caller must keep that byte within 0..8. The guest preserves the original
unchecked table access, state transitions, completion polling and watchdog order.
`audio_xa_set_gain` writes the current gain and calls the CD mixer. The live
`audio_xa_gain_flag` selects the original gain matrix and starts at zero; its
producer and meaning remain unresolved. `audio_xa_ramp_gain` rereads gain after
each mixer call and performs the final mixer call even when already at its target.

The CD SDK entries own command retries, blocking and polling responses, IRQ
FIFO draining, callback dispatch, recovery, initialization and banked gain writes.
Their mutable tables share the callback word used by XA. Response copies read
live bytes in ascending order; the XA completion callback uses descending order.
Callers must provide valid command indices, parameter buffers and response storage
for the selected SDK entry. The build does not include the unrelated CD DMA helpers.

`audio_vsync` retains both positive waits and negative counter queries, including
GPU status and timer reads before the mode branch. It shares the callback manager's
VBlank counter and uses its PAD and root-counter service wrappers on timeout.
The source requires functional register and clock inputs. Linking these entries
does not establish native GPU timing, scheduled CD playback, XA rendering or vocal
roles.

Owned startup and original BIOS reference boot attach the NTSC software-GPU
status model in reset state. Raw RAM callers use `Interconnect::configure_gpu_status`
before starting their frame clock. GP1 reset, FIFO clear, IRQ acknowledgement,
display enable, DMA direction and NTSC display mode update its status. Reset
and IRQ acknowledgement clear the GPU interrupt latch. The output clock and
original reference clock supply VBlank transitions for field parity. GPU
status/control accesses require words. PAL mode, other GP1 commands, GP0, VRAM
and GPU DMA remain unsupported.

Original BIOS reference boot uses absolute CPU cycles for the NTSC root-counter
scheduler. Counter reads, target and mode writes, blanking gates and IRQs follow
the emulator's update order. Scheduling wraps rate products at 32 bits and
uses 64-bit absolute CPU cycles. This profile uses the default disabled
`RCntFix` setting and retains the mode-triggered timer-2 jitter rule.

Owned execution counts instruction fetch, data access and multiply/divide costs
with the selected native interpreter model. Production starts its CPU, synthesis
producer and output consumer before the first reset instruction. Guest loading,
service initialization, bank transfers and CD startup advance these actors.
The cooperative context rejects functional host-service execution. Its explicit
CPU quantum, producer batches and consumer turns determine output phase.

Production PSX music, cold-bank SFX and cold XA cue renderers use this driver.
The XA host calls the owned original `audio_vsync` with argument 2 before each
XA tick. The guest waits on its live callback counter and retains previous-wait
state. It executes interrupt continuations during the wait. Duration stopping
pulses the caller-owned state byte at +0x20 for one tick; the guest owns recovery,
gain ramp, Pause and callback teardown. Bounded native comparisons cover cold
music, SFX and XA preparation and combined playback with the same command/media
ports and cooperative actor context. Arbitrary original-game frame workloads,
unknown caller state and hardware fidelity remain unverified. All seven host
operations use owned driver data. Only development probes and tests execute
reference EXE and BIOS images. See the [audio guide](../README.md) for the
reference feature and player compilation commands.
The authored sources use the project [MIT license](../LICENSE); dependency
notices remain in [`THIRD_PARTY_LICENSES.txt`](../THIRD_PARTY_LICENSES.txt).
