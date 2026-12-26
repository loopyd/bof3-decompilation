# Breath of Fire III Reconstruction Project

> Reconstruction is still ongoing. This project was started in October of 2025. Thanks for your patience while we continue to clean it up.

This project reconstructs the PlayStation version of *Breath of Fire III* as readable C89 code. The goal is to rebuild the game to match the original, and to document how the game works for other Breath of Fire III fans and modders.

The work targets the US Release v1.1, though in the future it may target more. It covers the main executable and the modules the game loads at runtime, including battles, menus, minigames, world areas, audio, scenario script interpretors and other subsystems.

## How it works

The original game binaries are the reference material. Its what you'd get on a disc. We have no public access to anything special, just what came there on the original media, and open source tools.

- `splat` carves out a detected function or data area for us.
- `PsyQo`'s objdump dumps the function and referenced data as an object, and that's fed to `spindisasm` through the `splat` config to dissassemble to accurate MIPS I.
- `m2c` / `m2ctx` converts the MIPS 1 `.s` to intermediary C89 code
- An agent loop with `GCC 2.7.2-PSX` + `maspsx` permutes till the assembly matches, recording lessons in a skill to hillclimb.
- The result is plopped back into `src` and `include`, then the human reviews it and cleans it up.

There are other things in here:

Sometimes, to get a better match, behavioral analysis with the custom `psx-emulator` skill and context of the original code and its call tree establishes better what each function does and justifies names and types through a few additional framework steps in the harness.

The game loads separate modules into memory and sometimes reuses the same addresses, so each function belongs to a specific game image as well as an address. We have an entire relationships (`familiars`) framework in this harness that helps to establish this relationship context.

This approach produces better context and usually results in much better hillclimbing efficiency over time then something that's just pure "go and match this function"

## What you'll find here!

- Recovered game source in [src/bof3/](src/bof3/), with headers in
  [include/bof3/](include/bof3/) and image layouts and symbols in
  [config/targets/](config/targets/).
- Notes on the game's file formats, data and behavior in [docs/specs/](docs/specs/).
- Tools for code analysis, decompilation, compilation and byte comparison, plus
  utilities for inspecting, indexing and querying game assets.
  - [text](tools/rust/bof3-text/README.md),
  - [audio](tools/rust/bof3-audio/README.md),
  - [meshes](tools/rust/bof3-objects/README.md),
  - [textures](tools/rust/bof3-textures/README.md).
  - [emulator](third_party/pcsx-redux-agentic/README.md)


## Prerequisites

Use Linux on x86_64, as required by the managed historical compiler binaries.
You also need your own licensed US game disc image as a complete CUE/BIN set,
and a PlayStation BIOS for emulator missions; the
[emulator integration guide](docs/agents/pcsx-redux-agentic.md) covers its
inputs and setup. The first setup needs internet access to download toolchains
and dependencies.

<details>
<summary>Build tools and native dependencies</summary>

- Install `git`, `just`, `uv`, Python `3.12` or newer, and Rust `1.98.0` with Cargo.
- `mise` is also recommended to manage your environment.
- Install a host C compiler and a C++23 compiler, Make, CMake `3.20` or newer,
  Meson `0.58.0`or newer, and Ninja `1.8.2` or newer.
- The PSYQo toolchain build needs `wget`, `bzip2`, `xz`, `bison` and `flex`.
- Install `7z` for the PsyQ archives and compressed game inputs.
- Install the native development packages listed in the
  [emulator build guide](third_party/pcsx-redux-agentic/README.md#build-locally).
</details>

## Getting started

Place your CUE/BIN files under `inputs/external/`. Setup also accepts
`BreathOfFireIIIv1.1.7z` there if you have not extracted the disc image. See
[local game inputs](inputs/README.md) for details.

From the repository root, run:

```sh
just setup
just doctor
```

Setup initializes submodules, installs the managed toolchains, builds local tools and prepares the game images

Doctor checks the existing installation.

- [toolchain guide](toolchains/README.md) describes the compilers and SDKs.
- [tool usage guide](docs/agents/tool-usage.md#ordered-workflow) covers the workflow and setup of individual components.

To explore the available commands and inspect matching status, run:

```sh
bin/harness --help
bin/harness lift status
```

## Help us out

Humans sleep, agents don't.

Please read [CONTRIBUTING.md](CONTRIBUTING.md) before submitting any changes here.

Its recommended to [read the docs](docs/INDEX.md). Though some of that might still be ugly, its also appreciated to help us clean up the technical documentation and free it from "AI speak".

You can also help by buying saber a [Ko-Fi](https://ko-fi.com/saber7ooth), to help him to offset  the cost of the workstation built to maintain this repo.
