# build

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

build all lifts, one TARGET, or one TARGET@0xADDRESS.

Owner: `harness.commands.build` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness build [-h] [--example] [selector]
```
Fields:
- `selector` (positional optional default="all")

Request:

```json
{"argv":["build","exe/logo@0xADDRESS"]}
```

## payload

build a verified hybrid executable or resident EMI payload.

Owner: `harness.commands.build_payload` entry `main` kind `label`.

Usage:
```text
usage: bin/harness build payload [-h] --output-dir OUTPUT_DIR [--json]
                                 [--root ROOT] [--example]
                                 target
```
Fields:
- `target` (positional required)
- `--output-dir` -> `output_dir` (Path required)
- `--json` -> `json` (flag default=False) - emit the payload report as JSON

Request:

```json
{"argv":["build","payload","exe/logo","--output-dir","out/payloads/logo","--json"]}
```

## variants

resolve and stage per-object compiler variants.

Owner: `harness.commands.compiler_variants` entry `main` kind `label`.

Usage:
```text
usage: bin/harness build variants [-h] {list,install,verify,path} ...
```
Fields:
Subcommands:
- `list`: `-h/--help` -> `help` (flag); `--no-validate` -> `validate` (flag default=True)
- `install`: `-h/--help` -> `help` (flag); `id` (positional required); `--force` -> `force` (flag default=False)
- `verify`: `-h/--help` -> `help` (flag); `id` (positional required)
- `path`: `-h/--help` -> `help` (flag); `id` (positional required)

Request:

```json
{"argv":["build","variants","path","gcc-2.7.2-psx"]}
```

## object

inspect or extract one ELF32 MIPS relocatable object.

Owner: `harness.commands.build_object` entry `main` kind `label`.

Usage:
```text
usage: bin/harness build object [-h] [--mode {inspect,extract,sections,image}]
                                [--limit LIMIT] [--json] [--example]
                                object entry_symbol
```
Fields:
- `object` (positional required)
- `entry_symbol` (positional required)
- `--mode` -> `mode` (str choices=inspect,extract,sections,image default="inspect")
- `--limit` -> `limit` (int default=67108864)
- `--json` -> `json` (flag default=False)

Request:

```json
{"argv":["build","object","build/out/unit.o","main","--mode","extract","--json"]}
```

## prelude

emit or stage the explicit C89 typedef prelude.

Owner: `harness.commands.build_prelude` entry `main` kind `label`.

Usage:
```text
usage: bin/harness build prelude [-h] [--output OUTPUT] [--json] [--example]
```
Fields:
- `--output` -> `output` (Path)
- `--json` -> `json` (flag default=False)

Request:

```json
{"argv":["build","prelude","--output","out/include/stdint.h"]}
```
