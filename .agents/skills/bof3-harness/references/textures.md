# textures

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## build

build the texture component.

Owner: `harness.commands.textures` entry `build_main` kind `label`.

Fields:
- `operation` (str, required, choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (str, required)

Request:

```json
[{"textures build":{"operation":"categories","arguments":"value"}}]
```

## categories

list graphics categories.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Fields:
- `operation` (str, required, choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (str, required)

Request:

```json
[{"textures categories":{"operation":"categories","arguments":"value"}}]
```

## ranges

report qualified physical graphics fields.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Fields:
- `operation` (str, required, choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (str, required)

Request:

```json
[{"textures ranges":{"operation":"categories","arguments":"value"}}]
```

## index

index original US graphics.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Fields:
- `operation` (str, required, choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (str, required)

Request:

```json
[{"textures index":{"operation":"categories","arguments":"value"}}]
```

## query

query a fresh graphics catalog.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Fields:
- `operation` (str, required, choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (str, required)

Request:

```json
[{"textures query":{"operation":"categories","arguments":"value"}}]
```

## unpack

export a self-contained editable asset package.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Fields:
- `operation` (str, required, choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (str, required)

Request:

```json
[{"textures unpack":{"operation":"categories","arguments":"value"}}]
```

## pack

reconstruct archives from an asset package.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Fields:
- `operation` (str, required, choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (str, required)

Request:

```json
[{"textures pack":{"operation":"categories","arguments":"value"}}]
```

## frame

publish a rectangle source-frame derivative.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Fields:
- `operation` (str, required, choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (str, required)

Request:

```json
[{"textures frame":{"operation":"categories","arguments":"value"}}]
```

## verify

report independent graphics verification properties.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Fields:
- `operation` (str, required, choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (str, required)

Request:

```json
[{"textures verify":{"operation":"categories","arguments":"value"}}]
```

## coverage

report complete-source and logical graphics coverage.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Fields:
- `operation` (str, required, choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (str, required)

Request:

```json
[{"textures coverage":{"operation":"categories","arguments":"value"}}]
```

## package

export Rust sources and build instructions.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Fields:
- `operation` (str, required, choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (str, required)

Request:

```json
[{"textures package":{"operation":"categories","arguments":"value"}}]
```
