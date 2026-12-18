# build

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

build all lifts, one TARGET, or one TARGET@0xADDRESS.

Owner: `harness.commands.build` entry `main` kind `passthrough`.

Fields:
- `selector`

Request:

```json
[{"build":{"selector":"exe/logo@0xADDRESS"}}]
```

## payload

build a verified hybrid executable or resident EMI payload.

Owner: `harness.commands.build_payload` entry `main` kind `label`.

Fields:
- `target`
- `output_dir`
- `json`

Request:

```json
[{"build payload":{"target":"exe/logo","output_dir":"out/example"}}]
```

## variants

resolve and stage per-object compiler variants.

Owner: `harness.commands.compiler_variants` entry `main` kind `label`.

Fields:
- `validate`
- `id`
- `force`

Request:

```json
[{"build variants":{}}]
```

## object

inspect or extract one ELF32 MIPS relocatable object.

Owner: `harness.commands.build_object` entry `main` kind `label`.

Fields:
- `object`
- `entry_symbol`
- `mode`
- `limit`
- `json`

Request:

```json
[{"build object":{"object":"value","entry_symbol":"value"}}]
```

## prelude

emit or stage the explicit C89 typedef prelude.

Owner: `harness.commands.build_prelude` entry `main` kind `label`.

Fields:
- `output`
- `json`

Request:

```json
[{"build prelude":{"output":"out/example"}}]
```
