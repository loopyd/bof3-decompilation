# audio

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## build

Cargo build; optionally run a Rust audio operation.

Owner: `harness.commands.audio` entry `build_main` kind `label`.

Usage:
```text
usage: bin/harness audio build [-h] [--example] ...
```

Fields:
- `arguments` (positional required)

Request:

```json
{"argv":["audio","build"]}
```

## package

package Rust sources, local crates, lockfiles and licenses.

Owner: `harness.commands.audio` entry `package_main` kind `label`.

Usage:
```text
usage: bin/harness audio package [-h] [--example] [output]
```

Fields:
- `output` (positional optional)

Request:

```json
{"argv":["audio","package","out/bof3-audio-source.zip"]}
```

## index

run Rust audio index.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness audio [--example]
                         {index,query,map,extract,render,pack,compile,verify}
                         ...
```

Fields:
- `operation` (positional required choices=index,query,map,extract,render,pack,compile,verify)
- `arguments` (positional required)

Request:

```json
{"argv":["audio","index","--help"]}
```

## query

run Rust audio query.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness audio [--example]
                         {index,query,map,extract,render,pack,compile,verify}
                         ...
```

Fields:
- `operation` (positional required choices=index,query,map,extract,render,pack,compile,verify)
- `arguments` (positional required)

Request:

```json
{"argv":["audio","query","--help"]}
```

## map

run Rust audio map.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness audio [--example]
                         {index,query,map,extract,render,pack,compile,verify}
                         ...
```

Fields:
- `operation` (positional required choices=index,query,map,extract,render,pack,compile,verify)
- `arguments` (positional required)

Request:

```json
{"argv":["audio","map","--help"]}
```

## extract

run Rust audio extract.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness audio [--example]
                         {index,query,map,extract,render,pack,compile,verify}
                         ...
```

Fields:
- `operation` (positional required choices=index,query,map,extract,render,pack,compile,verify)
- `arguments` (positional required)

Request:

```json
{"argv":["audio","extract","--help"]}
```

## render

run Rust audio render.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness audio [--example]
                         {index,query,map,extract,render,pack,compile,verify}
                         ...
```

Fields:
- `operation` (positional required choices=index,query,map,extract,render,pack,compile,verify)
- `arguments` (positional required)

Request:

```json
{"argv":["audio","render","--help"]}
```

## pack

run Rust audio pack.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness audio [--example]
                         {index,query,map,extract,render,pack,compile,verify}
                         ...
```

Fields:
- `operation` (positional required choices=index,query,map,extract,render,pack,compile,verify)
- `arguments` (positional required)

Request:

```json
{"argv":["audio","pack","--help"]}
```

## compile

run Rust audio compile.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness audio [--example]
                         {index,query,map,extract,render,pack,compile,verify}
                         ...
```

Fields:
- `operation` (positional required choices=index,query,map,extract,render,pack,compile,verify)
- `arguments` (positional required)

Request:

```json
{"argv":["audio","compile","--help"]}
```

## verify

run Rust audio verify.

Owner: `harness.commands.audio` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness audio [--example]
                         {index,query,map,extract,render,pack,compile,verify}
                         ...
```

Fields:
- `operation` (positional required choices=index,query,map,extract,render,pack,compile,verify)
- `arguments` (positional required)

Request:

```json
{"argv":["audio","verify","--help"]}
```
