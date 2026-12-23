# audio

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

Extract banks or music, edit the package, pack into a fresh directory and verify against the original. Keep archive and cue identities. For native JSON reports pass `--json` in `arguments` and `decode_json: true` alongside it.

## build

build the audio workspace and optionally run an audio operation.

Owner: `harness.commands.audio` entry `build_main` kind `label`.

Fields:
- `arguments` (list[str], default=[])

Request:

```json
[{"audio build":{}}]
```

## export-driver

build the standalone audio driver for development.

Owner: `harness.commands.audio` entry `driver_main` kind `label`.

Fields:

Request:

```json
[{"audio export-driver":{}}]
```

## package

run Rust audio package.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"audio package":{"arguments":["out/audio/bof3-audio-source.zip"]}}]
```

## doctor

run Rust audio doctor.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"audio doctor":{"arguments":["--json"],"decode_json":true}}]
```

## index

run Rust audio index.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"audio index":{"arguments":["--mode","music","--archive","out/extracted/BIN/BGM/BGM000.EMI","--json"],"decode_json":true}}]
```

## query

run Rust audio query.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"audio query":{"arguments":["--mode","music","--archive","out/extracted/BIN/BGM/BGM000.EMI","--cue","0","--json"],"decode_json":true}}]
```

## map

run Rust audio map.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"audio map":{"arguments":["--mode","music","--archive","out/extracted/BIN/BGM/BGM000.EMI","--json"],"decode_json":true}}]
```

## extract

run Rust audio extract.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"audio extract":{"arguments":["--mode","audio","--kind","bank","--archive","out/extracted/BIN/BGM/BGM000.EMI","--output","out/audio-banks","--json"],"decode_json":true}}]
```

## render

run Rust audio render.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"audio render":{"arguments":["--mode","music","--engine","psx","--archive","out/extracted/BIN/BGM/BGM000.EMI","--sequence","0","--duration","1","--tail","1","--output","out/music-render","--json"],"decode_json":true}}]
```

## pack

run Rust audio pack.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"audio pack":{"arguments":["--mode","audio","--input","out/audio-banks","--output","out/audio-packed","--json"],"decode_json":true}}]
```

## compile

run Rust audio compile.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"audio compile":{"arguments":["--mode","music","--archive","out/extracted/BIN/BGM/BGM000.EMI","--sequence","0","--executable","out/extracted/SLUS_004.22","--output","out/music-player","--json"],"decode_json":true}}]
```

## verify

run Rust audio verify.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"audio verify":{"arguments":["--mode","audio","--archive","out/extracted/BIN/BGM/BGM000.EMI","--json"],"decode_json":true}}]
```
