# textures

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## build

build the texture component.

Owner: `harness.commands.textures` entry `build_main` kind `label`.

Usage:
```text
usage: bin/harness textures [--example]
                            {categories,index,query,unpack,pack,frame,verify,coverage,ranges,package}
                            ...
```

Fields:
- `operation` (positional required choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (positional required)

Request:

```json
{"argv":["textures","build"]}
```

## categories

list graphics categories.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness textures [--example]
                            {categories,index,query,unpack,pack,frame,verify,coverage,ranges,package}
                            ...
```

Fields:
- `operation` (positional required choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (positional required)

Request:

```json
{"argv":["textures","categories","--json"]}
```

## ranges

report qualified physical graphics fields.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness textures [--example]
                            {categories,index,query,unpack,pack,frame,verify,coverage,ranges,package}
                            ...
```

Fields:
- `operation` (positional required choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (positional required)

Request:

```json
{"argv":["textures","ranges","out/extracted/SLUS_004.22","--json"]}
```

## index

index original US graphics.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness textures [--example]
                            {categories,index,query,unpack,pack,frame,verify,coverage,ranges,package}
                            ...
```

Fields:
- `operation` (positional required choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (positional required)

Request:

```json
{"argv":["textures","index","out/extracted","--output","out/textures/index.json"]}
```

## query

query a fresh graphics catalog.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness textures [--example]
                            {categories,index,query,unpack,pack,frame,verify,coverage,ranges,package}
                            ...
```

Fields:
- `operation` (positional required choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (positional required)

Request:

```json
{"argv":["textures","query","out/textures/index.json","--category","font","--json"]}
```

## unpack

export a self-contained editable asset package.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness textures [--example]
                            {categories,index,query,unpack,pack,frame,verify,coverage,ranges,package}
                            ...
```

Fields:
- `operation` (positional required choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (positional required)

Request:

```json
{"argv":["textures","unpack","out/extracted/BIN/ETC/FIRST.EMI","--output","out/textures/first"]}
```

## pack

reconstruct archives from an asset package.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness textures [--example]
                            {categories,index,query,unpack,pack,frame,verify,coverage,ranges,package}
                            ...
```

Fields:
- `operation` (positional required choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (positional required)

Request:

```json
{"argv":["textures","pack","out/textures/first","--output","out/textures/packed","--json"]}
```

## frame

publish a rectangle source-frame derivative.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness textures [--example]
                            {categories,index,query,unpack,pack,frame,verify,coverage,ranges,package}
                            ...
```

Fields:
- `operation` (positional required choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (positional required)

Request:

```json
{"argv":["textures","frame","EDIT_PACKAGE","--asset","RESOURCE_ID","--context","CONTEXT.json","--output","NEW_DIRECTORY"]}
```

## verify

report independent graphics verification properties.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness textures [--example]
                            {categories,index,query,unpack,pack,frame,verify,coverage,ranges,package}
                            ...
```

Fields:
- `operation` (positional required choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (positional required)

Request:

```json
{"argv":["textures","verify","out/extracted","--json"]}
```

## coverage

report complete-source and logical graphics coverage.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness textures [--example]
                            {categories,index,query,unpack,pack,frame,verify,coverage,ranges,package}
                            ...
```

Fields:
- `operation` (positional required choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (positional required)

Request:

```json
{"argv":["textures","coverage","out/extracted","--strict","--json"]}
```

## package

export Rust sources and build instructions.

Owner: `harness.commands.textures` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness textures [--example]
                            {categories,index,query,unpack,pack,frame,verify,coverage,ranges,package}
                            ...
```

Fields:
- `operation` (positional required choices=categories,index,query,unpack,pack,frame,verify,coverage,ranges,package)
- `arguments` (positional required)

Request:

```json
{"argv":["textures","package","out/textures/sources.zip"]}
```
