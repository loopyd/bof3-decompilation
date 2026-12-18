# audio

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## build

Cargo build; optionally run a Rust audio operation.

Owner: `harness.commands.audio` entry `build_main` kind `label`.

Fields:
- `arguments` (str, required)

Request:

```json
[{"audio build":{"arguments":"value"}}]
```

## package

package Rust sources, local crates, lockfiles and licenses.

Owner: `harness.commands.audio` entry `package_main` kind `label`.

Fields:
- `output` (Path)

Request:

```json
[{"audio package":{"output":"out/text-export"}}]
```

## index

run Rust audio index.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `operation` (str, required, choices=index,query,map,extract,render,pack,compile,verify)
- `arguments` (str, required)

Request:

```json
[{"audio index":{"operation":"index","arguments":"value"}}]
```

## query

run Rust audio query.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `operation` (str, required, choices=index,query,map,extract,render,pack,compile,verify)
- `arguments` (str, required)

Request:

```json
[{"audio query":{"operation":"index","arguments":"value"}}]
```

## map

run Rust audio map.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `operation` (str, required, choices=index,query,map,extract,render,pack,compile,verify)
- `arguments` (str, required)

Request:

```json
[{"audio map":{"operation":"index","arguments":"value"}}]
```

## extract

run Rust audio extract.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `operation` (str, required, choices=index,query,map,extract,render,pack,compile,verify)
- `arguments` (str, required)

Request:

```json
[{"audio extract":{"operation":"index","arguments":"value"}}]
```

## render

run Rust audio render.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `operation` (str, required, choices=index,query,map,extract,render,pack,compile,verify)
- `arguments` (str, required)

Request:

```json
[{"audio render":{"operation":"index","arguments":"value"}}]
```

## pack

run Rust audio pack.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `operation` (str, required, choices=index,query,map,extract,render,pack,compile,verify)
- `arguments` (str, required)

Request:

```json
[{"audio pack":{"operation":"index","arguments":"value"}}]
```

## compile

run Rust audio compile.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `operation` (str, required, choices=index,query,map,extract,render,pack,compile,verify)
- `arguments` (str, required)

Request:

```json
[{"audio compile":{"operation":"index","arguments":"value"}}]
```

## verify

run Rust audio verify.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Fields:
- `operation` (str, required, choices=index,query,map,extract,render,pack,compile,verify)
- `arguments` (str, required)

Request:

```json
[{"audio verify":{"operation":"index","arguments":"value"}}]
```
