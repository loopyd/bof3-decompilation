"""Compiler configuration helpers for the BOF3 build system."""

from __future__ import annotations

from harness.common.paths import (
    COMPILER_FLAGS_RELATIVE,
    COMPILER_VARIANTS_RELATIVE,
    compiler_flags_path,
    SOURCE_ROOT,
    INCLUDE_ROOT,
)

import re
from harness.common.models import HarnessRecord, dataclass
from functools import lru_cache
from pathlib import Path

from harness.build.arguments import iter_arguments
from harness.common.files import read_file
from harness.common.lexicon import iter_c_lexemes
from harness.domain.functions import parse_function_records
from harness.toolchain.gcc import OLD_GCC_IDENTITY
from harness.common.io import repo_layout

COMPILER_INPUTS = (
    "bin/cc",
    "bin/as",
    "bin/python-env",
    "tools/python/harness/build/compiler.py",
    "tools/python/harness/build/arguments.py",
    "tools/python/harness/build/invocation.py",
    "tools/python/harness/build/programs.py",
    "tools/python/harness/build/runtime.py",
    "tools/python/harness/build/observations.py",
    "tools/python/harness/build/execution.py",
    "tools/python/harness/build/dependencies.py",
    "tools/python/harness/build/dispatch.py",
    "tools/python/harness/build/driver.py",
    "tools/python/harness/build/receipts.py",
    "tools/python/harness/build/inventory.py",
    "tools/python/harness/build/cli.py",
    "tools/python/harness/build/sections.py",
    "tools/python/harness/build/translation.py",
    "tools/python/harness/build/expansion.py",
    "tools/python/harness/common/digests.py",
    "tools/python/harness/common/files.py",
    "tools/python/harness/common/quarantine.py",
    "tools/python/harness/common/inputs.py",
    "tools/python/harness/common/lexicon.py",
    "tools/python/harness/common/observation.py",
    "tools/python/harness/common/lookups.py",
    "tools/python/harness/common/process.py",
    "tools/python/harness/common/children.py",
    "tools/python/harness/common/paths.py",
    "tools/python/harness/common/directory.py",
    "tools/python/harness/domain/cache.py",
    "tools/python/harness/domain/claims.py",
    "tools/python/harness/domain/functions.py",
    "tools/python/harness/domain/layout.py",
    "tools/python/harness/domain/manifests.py",
    "tools/python/harness/domain/ids.py",
    "tools/python/harness/domain/includes.py",
    "tools/python/harness/domain/psx.py",
    "tools/python/harness/domain/sources.py",
    "tools/python/harness/domain/symbols.py",
    "tools/python/harness/domain/tags.py",
    "tools/python/harness/common/io.py",
    "tools/python/harness/toolchain/gcc.py",
    "tools/python/harness/toolchain/gcc_variants.py",
    "tools/python/harness/build/compilation.py",
)

# ── shared source-key and object-parsing helpers ──────────────────────

OBJECT_FLAGS_RE = re.compile(r"^\s*set\(\s*BOF3_OBJFLAGS_(\S+)\s+(.*?)\)\s*$")
OBJCOMPILER_RE = re.compile(r"^\s*set\(\s*BOF3_OBJCOMPILER_(\S+)\s+(\S+)\s*\)\s*$")
COMPILER_TAG_RE = re.compile(r"@(compiler|gcc|cflags|flags)\b")
DEFAULT_COMPILER_ID = f"gcc-{OLD_GCC_IDENTITY}-psx"
CONFIGURATION_PATH = COMPILER_FLAGS_RELATIVE
_INVOCATION_FLAGS = {
    "--bof3-inspect",
    "-c",
    "-E",
    "-S",
    "-fsyntax-only",
    "-fhelp",
    "-specs",
    "--help",
    "--version",
    "--syntax-only",
    "-dumpspecs",
    "-dumpversion",
    "-dumpfullversion",
    "-dumpmachine",
}
_INVOCATION_PREFIXES = ("-o", "-M", "-print-", "-B", "-b", "-V", "-specs=")
_INVOCATION_ALIASES = (
    "--assemble",
    "--compile",
    "--dependencies",
    "--output",
    "--prefix",
    "--preprocess",
    "--print-search-dirs",
    "--print-file-name",
    "--print-libgcc-file-name",
    "--print-missing-file-dependencies",
    "--print-multi-lib",
    "--print-multi-directory",
    "--print-prog-name",
    "--specs",
    "--target",
    "--use-version",
    "--user-dependencies",
    "--version",
    "--write-dependencies",
    "--write-user-dependencies",
)
_FORWARDING_ALIASES = ("--for-assembler", "--for-linker", "--for-preprocessor")


def _is_invocation_flag(flag: str) -> bool:
    pending = [flag]
    while pending:
        current = pending.pop()
        option, separator, value = current.partition("=")
        if option in _INVOCATION_FLAGS or current.startswith(_INVOCATION_PREFIXES):
            return True
        if current.startswith("-x") and current not in {"-xc", "-xnone"}:
            return True
        if current.startswith("-d") and "M" in current[2:]:
            return True
        if current.startswith("--"):
            if "--language".startswith(option) and (
                not separator or value not in {"c", "none"}
            ):
                return True
            if current.startswith(("--output", "--print-")) or any(
                alias.startswith(option) for alias in _INVOCATION_ALIASES
            ):
                return True
            if separator and option in _FORWARDING_ALIASES:
                pending.extend(value.split(","))
        if current.startswith(("-Wa,", "-Wp,", "-Wl,")):
            pending.extend(current[4:].split(","))
    return False


def validate_compiler_flags(flags: tuple[str, ...] | None) -> None:
    """Keep translation-unit profiles separate from operation and output control."""
    if any(
        _is_invocation_flag(argument.tokens[0])
        for argument in iter_arguments(flags or (), partial=True)
    ):
        raise ValueError("compiler profile cannot change the build operation or output")


def _validate_object_configuration(text: str) -> None:
    normalized = text.replace("\r\n", "\n")
    if any(
        character not in "\t\n" and not " " <= character <= "~"
        for character in normalized
    ):
        raise ValueError("unsupported object compiler configuration characters")
    seen = set()
    for line in normalized.split("\n"):
        line = line.strip()
        if re.match(r"#\[=*\[", line):
            raise ValueError("unsupported object compiler bracket comment")
        if not line or line.startswith("#"):
            continue
        if "#" in line:
            raise ValueError("unsupported trailing object compiler comment")
        match = OBJECT_FLAGS_RE.fullmatch(line)
        kind = "flags"
        if match is None:
            match = OBJCOMPILER_RE.fullmatch(line)
            kind = "compiler"
        if match is None:
            raise ValueError("unsupported object compiler configuration statement")
        key, value = match.groups()
        identity = (kind, key)
        if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", key) or identity in seen:
            raise ValueError("ambiguous or duplicate object compiler key")
        seen.add(identity)
        if kind == "flags":
            if not value.split():
                raise ValueError("unsupported value-less object compiler assignment")
            if any(
                not re.fullmatch(r"-[A-Za-z0-9_=+.,:/-]+", flag)
                for flag in value.split()
            ):
                raise ValueError("unsupported object compiler flag syntax")


_CONFIG_CACHE_LIMIT = 4 * 1024 * 1024


def parse_compiler_configuration(
    text: str,
    *,
    max_bytes: int | None = _CONFIG_CACHE_LIMIT,
) -> tuple[dict[str, list[str]], dict[str, str]]:
    """Decode bounded literal settings without evaluating CMake statements."""
    if not isinstance(text, str):
        raise ValueError("object compiler configuration exceeds the text bound")
    size = len(text.encode("utf-8"))
    if max_bytes is not None and size > max_bytes:
        raise ValueError("object compiler configuration exceeds the text bound")
    parse = (
        _cached_configuration if size <= _CONFIG_CACHE_LIMIT else _parse_configuration
    )
    flags, compilers = parse(text)
    return {key: list(value) for key, value in flags}, dict(compilers)


def _parse_configuration(
    text: str,
) -> tuple[tuple[tuple[str, tuple[str, ...]], ...], tuple[tuple[str, str], ...]]:
    _validate_object_configuration(text)
    return (
        tuple((key, tuple(value)) for key, value in parse_object_flags(text).items()),
        tuple(parse_object_compilers(text).items()),
    )


_cached_configuration = lru_cache(maxsize=8)(_parse_configuration)


def load_compiler_configuration(
    root: Path,
) -> tuple[dict[str, list[str]], dict[str, str]]:
    """Read one bounded, literal configuration for settings-producing callers."""
    content = read_file(
        root, CONFIGURATION_PATH, missing_ok=True, max_bytes=4 * 1024 * 1024
    )
    return parse_compiler_configuration(
        content.decode("utf-8") if content is not None else ""
    )


@dataclass(frozen=True)
class CompilerSettings(HarnessRecord):
    """One effective compiler selection and ordered translation-unit override."""

    compiler_id: str | None
    flags: tuple[str, ...] | None


def has_compiler_annotations(text: str) -> bool:
    """Recognize comment annotations without treating strings as metadata."""
    return any(
        lexeme.group().startswith(("/*", "//"))
        and COMPILER_TAG_RE.search(lexeme.group())
        for lexeme in iter_c_lexemes(text)
    )


def _parse_compiler_annotations(text: str) -> dict:
    result = {}
    for line in text.removeprefix("/*").removesuffix("*/").splitlines():
        line = line.strip().removeprefix("*").removeprefix("//").strip()
        if not COMPILER_TAG_RE.search(line):
            continue
        match = re.fullmatch(r"@(compiler|gcc|cflags|flags)\s+(.+)", line)
        if match is None:
            raise ValueError("compiler annotations require one nonempty tag per line")
        tag, value = match.groups()
        key = "compiler_id" if tag in {"compiler", "gcc"} else "flags"
        if key in result:
            raise ValueError("duplicate compiler or flag annotation")
        if tag == "gcc":
            if not re.fullmatch(r"[0-9]+\.[0-9]+(?:\.[0-9]+)?", value):
                raise ValueError(
                    "@gcc requires a version with a matching PSX catalog ID"
                )
            value = f"gcc-{value}-psx"
        if key == "compiler_id":
            if not re.fullmatch(r"[A-Za-z0-9._-]+", value):
                raise ValueError("malformed compiler annotation ID")
            result[key] = None if value == DEFAULT_COMPILER_ID else value
        else:
            flags = tuple(value.split())
            if any(not re.fullmatch(r"-[A-Za-z0-9_=+.,:/-]+", flag) for flag in flags):
                raise ValueError("unsupported compiler annotation flag syntax")
            result[key] = flags
    return result


def resolve_compiler_settings(
    source: str,
    text: str,
    object_flags: dict[str, list[str]],
    object_compilers: dict[str, str],
) -> CompilerSettings:
    """Resolve attached metadata, then path overrides, then project defaults."""
    source_path = Path(source)
    try:
        source_relative = source_path.relative_to(SOURCE_ROOT).as_posix()
    except ValueError:
        # Generated bindings live under out/ (not src/); they carry no per-object
        # compiler overrides, so fall back to a key that matches no override and
        # let the project defaults apply.
        source_relative = source_path.as_posix()
    key = sanitize_identifier(source_relative)
    compiler_id = object_compilers.get(key)
    defaults = CompilerSettings(
        None if compiler_id == DEFAULT_COMPILER_ID else compiler_id,
        tuple(object_flags[key]) if key in object_flags else None,
    )
    if not has_compiler_annotations(text):
        validate_compiler_flags(defaults.flags)
        return defaults
    records = parse_function_records(text, validate_progress=False)
    if not records:
        raise ValueError("compiler annotations require attached function metadata")
    metadata_spans = {
        (record.metadata_start, record.metadata_end) for record in records
    }
    for lexeme in iter_c_lexemes(text):
        if lexeme.group().startswith(("/*", "//")) and COMPILER_TAG_RE.search(
            lexeme.group()
        ):
            if (lexeme.start(), lexeme.end()) not in metadata_spans:
                raise ValueError(
                    "compiler annotation is outside attached function metadata"
                )
    settings = []
    for record in records:
        annotations = _parse_compiler_annotations(record.metadata)
        settings.append(
            CompilerSettings(
                annotations.get("compiler_id", defaults.compiler_id),
                annotations.get("flags", defaults.flags),
            )
        )
    if any(setting != settings[0] for setting in settings[1:]):
        raise ValueError(
            "function compiler profiles are incompatible within one translation unit"
        )
    validate_compiler_flags(settings[0].flags)
    return settings[0]


def sanitize_identifier(relative: str) -> str:
    """Mirror CMake's string(MAKE_C_IDENTIFIER ...)."""
    return re.sub(r"[^A-Za-z0-9]", "_", relative)


def build_compiler_arguments(
    root: Path, override: tuple[str, ...] | list[str] | None = None
) -> list[str]:
    """Construct the configured driver arguments shared by tooling readers."""
    common = [
        str(root / "bin" / "cc"),
        "-DHARNESS_TARGET_PSX=1",
        f"-I{root / SOURCE_ROOT}",
        f"-I{root / INCLUDE_ROOT}",
        f"-I{repo_layout(root).psyq_root / 'include'}",
        "-O2",
        "-G0",
        "-funsigned-char",
        "-msoft-float",
        "-gcoff",
        "-Wa,--aspsx-version=2.56",
        "-Wa,-G0,-EL,-mips1",
    ]
    if override is None:
        return common
    base = [flag for flag in common if not flag.startswith(("-Wa", "-O"))]
    return [*base, *override, *(flag for flag in common if flag.startswith("-Wa"))]


def select_configured_compiler(root: Path, compiler_id: str | None) -> Path:
    """Resolve the native compiler selected by attached or object settings."""
    from harness.common.io import repo_layout
    from harness.toolchain.gcc_variants import (
        check_host_compatible,
        parse_variants,
        select_variant,
    )

    layout = repo_layout(root)
    if compiler_id is None:
        return layout.gcc272_psx_root / "gcc"
    catalog = read_file(root, COMPILER_VARIANTS_RELATIVE, max_bytes=16 * 1024 * 1024)
    variant = select_variant(parse_variants(catalog.decode("utf-8")), compiler_id)
    check_host_compatible(variant.host)
    return variant.install_path(layout) / variant.executable_relpath


def load_object_flags(root: Path) -> dict[str, list[str]]:
    """Parse config/compiler/object-flags.cmake -> {sanitized_key: flags}.

    Mirrors the include() in CMakeLists.txt so the compile database
    matches the actual per-object build flags.
    """
    path = compiler_flags_path(root)
    if not path.is_file():
        return {}
    return parse_object_flags(path.read_text(encoding="utf-8"))


def parse_object_flags(text: str) -> dict[str, list[str]]:
    """Parse ordered object flags from supplied text without reading a file."""
    overrides: dict[str, list[str]] = {}
    for line in text.splitlines():
        match = OBJECT_FLAGS_RE.match(line)
        if match is not None:
            overrides[match.group(1)] = match.group(2).split()
    return overrides


def load_object_compilers(root: Path) -> dict[str, str]:
    """Parse BOF3_OBJCOMPILER_<key> <catalog-id> entries.

    Returns {sanitized_key: catalog_id}. Validates that compiler IDs
    are non-empty and contain only safe characters.
    Raises ValueError on duplicate key or malformed ID.
    """
    path = compiler_flags_path(root)
    if not path.is_file():
        return {}
    return parse_object_compilers(path.read_text(encoding="utf-8"))


def parse_object_compilers(text: str) -> dict[str, str]:
    """Parse and validate object compiler IDs without reading configuration."""
    compilers: dict[str, str] = {}
    for line in text.splitlines():
        match = OBJCOMPILER_RE.match(line)
        if match is None:
            # Raise on any active BOF3_OBJCOMPILER_ assignment that is malformed,
            # so compile_commands.py parity with CMake is explicit.
            if (
                "BOF3_OBJCOMPILER_" in line
                and "#" not in line.split("BOF3_OBJCOMPILER_")[0]
            ):
                stripped = line.strip()
                if stripped.startswith("set(BOF3_OBJCOMPILER_"):
                    raise ValueError(
                        f"malformed BOF3_OBJCOMPILER_ assignment: {stripped!r}"
                    )
            continue
        key, compiler_id = match.group(1), match.group(2)
        if not re.match(r"^[A-Za-z0-9._-]+$", compiler_id):
            raise ValueError(f"malformed compiler ID {compiler_id!r} for key {key}")
        if key in compilers:
            raise ValueError(f"duplicate BOF3_OBJCOMPILER key: {key}")
        compilers[key] = compiler_id
    return compilers


def select_compiler(root: Path) -> Path:
    """Select the explicit or default native compiler for unannotated inputs."""
    import os
    from harness.common.io import repo_layout

    configured = os.environ.get("PSX_GCC")
    return Path(configured) if configured else repo_layout(root).gcc272_psx_root / "gcc"
