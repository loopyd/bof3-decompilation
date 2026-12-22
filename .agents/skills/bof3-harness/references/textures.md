# textures

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## build

build the texture component.

Owner: `harness.commands.textures` entry `build_main` kind `label`.

Fields:

Request:

```json
[{"textures build":{}}]
```

## categories

list graphics categories.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"textures categories":{"arguments":["--json"]}}]
```

## ranges

report qualified physical graphics fields.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"textures ranges":{"arguments":["--identity","--json"]}}]
```

## index

index original US graphics.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"textures index":{"arguments":["out/extracted","--output","out/textures/index.json"]}}]
```

## query

query a fresh graphics catalog.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"textures query":{"arguments":["out/textures/index.json","--category","unclassified-graphics","--json"]}}]
```

## unpack

export a self-contained editable asset package.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"textures unpack":{"arguments":["out/extracted/BIN/BPLCHAR/BPLD012.EMI","--output","out/textures/sprite-bank"]}}]
```

## pack

reconstruct archives from an asset package.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"textures pack":{"arguments":["out/textures/sprite-bank","--output","out/textures/packed","--json"]}}]
```

## frame

publish a rectangle source-frame derivative.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"textures frame":{"arguments":["out/textures/sprite-bank","--asset","SLUS_004.22:BIN/BPLCHAR/BPLD012.EMI#entry-007","--context","out/textures/context.json","--output","out/textures/frame"]}}]
```

## verify

report independent graphics verification properties.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"textures verify":{"arguments":["out/extracted","--json"]}}]
```

## coverage

report complete-source and logical graphics coverage.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"textures coverage":{"arguments":["out/extracted","--strict","--json"]}}]
```

## package

export Rust sources and build instructions.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"textures package":{"arguments":["out/textures/bof3-textures-source.zip"]}}]
```
