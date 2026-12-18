# build

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

build all lifts, one TARGET, or one TARGET@0xADDRESS.

Owner: `harness.commands.build` entry `main` kind `passthrough`.

Fields:
- `selector` (str, default='all')

Request:

```json
[{"build":{"selector":"exe/logo@0xADDRESS"}}]
```

## payload

build a verified hybrid executable or resident EMI payload.

Owner: `harness.commands.build_payload` entry `main` kind `label`.

Fields:
- `target` (str, required)
- `output_dir` (Path, required)
- `json` (flag)

Request:

```json
[{"build payload":{"target":"exe/logo","output_dir":"out/example"}}]
```

## variants

resolve and stage per-object compiler variants.

Owner: `harness.commands.compiler_variants` entry `main` kind `label`.

Fields:
- `command` (str, required, choices=list,install,verify,path)
Subcommands:
- `list`:
  - `validate` (flag)
- `install`:
  - `id` (str, required)
  - `force` (flag)
- `verify`:
  - `id` (str, required)
- `path`:
  - `id` (str, required)

Request:

```json
[{"build variants":{"command":"list","validate":"true"}}]
```

## object

inspect or extract one ELF32 MIPS relocatable object.

Owner: `harness.commands.build_object` entry `main` kind `label`.

Fields:
- `object` (Path, required)
- `entry_symbol` (str, required)
- `mode` (str, choices=inspect,extract,sections,image, default='inspect')
- `limit` (int, default=67108864)
- `json` (flag)

Request:

```json
[{"build object":{"object":"value","entry_symbol":"value"}}]
```

## prelude

emit or stage the explicit C89 typedef prelude.

Owner: `harness.commands.build_prelude` entry `main` kind `label`.

Fields:
- `output` (Path)
- `json` (flag)

Request:

```json
[{"build prelude":{"output":"out/text-export"}}]
```
