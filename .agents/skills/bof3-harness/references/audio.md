# audio

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## build

Cargo build; optionally run a Rust audio operation.

Owner: `harness.commands.audio` entry `build_main` kind `label`.

Fields:
- `arguments` (list[str])

Request:

```json
[{"audio build":{}}]
```

## package

package Rust sources, local crates, lockfiles and licenses.

Owner: `harness.commands.audio` entry `package_main` kind `label`.

Fields:
- `output` (Path)

Request:

```json
[{"audio package":{"output":"out/audio-source.zip"}}]
```

## index

run Rust audio index.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"audio index":{"arguments":["--mode","music","--disc-root","out/extracted","--json"]}}]
```

## query

run Rust audio query.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"audio query":{"arguments":["--mode","music","--disc-root","out/extracted","--cue","0","--driver","out/audio/driver","--json"]}}]
```

## map

run Rust audio map.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"audio map":{"arguments":["--mode","music","--disc-root","out/extracted","--driver","out/audio/driver","--json"]}}]
```

## extract

run Rust audio extract.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"audio extract":{"arguments":["--mode","audio","--kind","bank","--disc-root","out/extracted","--driver","out/audio/driver","--output","out/audio-banks","--json"]}}]
```

## render

run Rust audio render.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"audio render":{"arguments":["--mode","music","--engine","psx","--archive","out/extracted/BIN/BGM/BGM000.EMI","--driver","out/audio/driver","--sequence","0","--loops","2","--tail","2","--output","out/music-render","--json"]}}]
```

## pack

run Rust audio pack.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"audio pack":{"arguments":["--mode","audio","--input","out/audio-banks","--output","out/audio-packed","--json"]}}]
```

## compile

run Rust audio compile.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"audio compile":{"arguments":["--mode","music","--disc-root","out/extracted","--output","out/music-player","--json"]}}]
```

## verify

run Rust audio verify.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"audio verify":{"arguments":["--mode","audio","--disc-root","out/extracted","--json"]}}]
```
