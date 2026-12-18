"""Link selected function objects and compare complete symbol-qualified bytes."""

from __future__ import annotations


import struct
import subprocess
from collections.abc import Callable, Mapping, Sequence
from pathlib import Path

from ..domain.manifests import TargetManifest
from ..domain.symbols import (
    load_target_bindings,
    load_weak_symbol_bindings,
    resolve_address_symbol,
)
from ..common.io import RepoLayout, repo_layout
from .extraction import _HEADER, _SECTION, Section, read_function_image


def _target_bindings(repo: RepoLayout, manifest: TargetManifest) -> dict[str, int]:
    """Load effective bindings for the explicitly resolved target."""
    return load_target_bindings(repo.root, manifest)


def resolve_symbol_address(
    name: str,
    *,
    symbols_c_path: Path | None,
    canonical_bindings: Mapping[str, int] | None = None,
) -> int | None:
    address = resolve_address_symbol(name)
    if address is not None:
        return address
    if canonical_bindings is not None:
        return canonical_bindings.get(name)
    if symbols_c_path is None:
        return None
    return load_weak_symbol_bindings(symbols_c_path).get(name)


def _object_section_alignments(content: bytes) -> dict[str, tuple[int, int]]:
    """Read a relocatable object's per-section required alignments."""
    header = _HEADER.unpack_from(content)
    section_offset, entry_size, count, names_index = (
        header[6],
        header[11],
        header[12],
        header[13],
    )
    if (
        entry_size != _SECTION.size
        or not 0 < count < 0xFF00
        or not 0 < names_index < count
        or section_offset + count * entry_size > len(content)
    ):
        raise ValueError("unsupported object section table layout")
    table = content[section_offset : section_offset + count * entry_size]
    sections = [Section(*values) for values in _SECTION.iter_unpack(table)]
    names = sections[names_index]
    strings = content[names.offset : names.offset + names.size]
    alignments = {}
    for index, section in enumerate(sections):
        end = strings.find(b"\0", section.name_offset)
        if end < 0:
            continue
        name = strings[section.name_offset : end].decode("ascii", "replace")
        alignments[name] = (section.alignment, section_offset + index * entry_size)
    return alignments


def _placement_adjustments(content: bytes, addresses: Mapping[str, int]):
    current = _object_section_alignments(content)
    adjustments = {}
    for name, address in addresses.items():
        alignment, offset = current.get(name, (0, 0))
        if alignment and address % alignment:
            adjustments[name] = (address & -address, offset)
    return adjustments


def verified_link_input(object_path: Path, addresses: Mapping[str, int], read) -> Path:
    """Verify that the linker input differs only in reviewed section alignments."""
    if not addresses:
        return object_path
    original = read(object_path)
    adjustments = _placement_adjustments(original, addresses)
    if not adjustments:
        return object_path
    expected = bytearray(original)
    for alignment, offset in adjustments.values():
        # ELF32 sh_addralign is the penultimate word in the section header.
        struct.pack_into("<I", expected, offset + _SECTION.size - 8, alignment)
    adjusted = object_path.with_suffix(".placed.o")
    if read(adjusted) != expected:
        raise ValueError("placed object differs beyond reviewed alignment changes")
    return adjusted


def _exactly_placeable_object(
    object_path: Path,
    section_addresses: Mapping[str, int] | None,
    *,
    layout: RepoLayout,
) -> Path:
    """Return an object whose placed sections can honor the reviewed addresses.

    A compiler-emitted table can require 8-byte alignment while its original
    position is only 4-byte aligned (a 4-mod-8 jump table).  ``--section-start``
    cannot honor such an address: the linker front-pads the section and the
    table lands four bytes late, so the emitted ``lui``/``lw`` relocation no
    longer matches the original.  For each requested section whose address the
    object's current alignment cannot satisfy, lower that section's required
    alignment to the largest power of two dividing the reviewed address - the
    alignment the original object must have had - and link the adjusted copy.
    No adjustment is made when every address already satisfies its alignment.
    """
    if not section_addresses:
        return object_path
    adjustments = _placement_adjustments(object_path.read_bytes(), section_addresses)
    if not adjustments:
        return object_path
    objcopy = layout.psyqo_toolchain_root / "bin" / "mipsel-none-elf-objcopy"
    adjusted = object_path.with_suffix(".placed.o")
    command = [str(objcopy)]
    for section, (alignment, _) in sorted(adjustments.items()):
        command.append(f"--set-section-alignment={section}={alignment}")
    command.extend([str(object_path), str(adjusted)])
    result = subprocess.run(command, capture_output=True, text=True)
    if result.returncode != 0:
        raise RuntimeError(f"objcopy failed: {result.stderr}")
    return adjusted


def object_link_command(
    *,
    linker: Path,
    object_path: Path,
    output_path: Path,
    text_address: int,
    bindings: Sequence[tuple[str, int]],
    section_addresses: Mapping[str, int],
    entry_symbol: str | None = None,
) -> list[str]:
    return [
        str(linker),
        "-EL",
        f"-Ttext={text_address:#x}",
        *[
            f"--section-start={section}={address:#x}"
            for section, address in sorted(section_addresses.items())
        ],
        *[f"--defsym={symbol}={address}" for symbol, address in bindings],
        *([] if entry_symbol is None else ["-e", entry_symbol]),
        str(object_path),
        "-o",
        str(output_path),
    ]


def link_object_at_address(
    *,
    object_path: Path,
    address: int,
    undefined_symbols: list[str],
    symbols_c_path: Path | None = None,
    canonical_bindings: Mapping[str, int] | None = None,
    layout: RepoLayout | None = None,
    output_path: Path | None = None,
    section_addresses: dict[str, int] | None = None,
) -> Path:
    repo = layout or repo_layout()
    ld = repo.psyqo_toolchain_root / "bin" / "mipsel-none-elf-ld"
    symbols_c = symbols_c_path
    bindings = None if canonical_bindings is None else dict(canonical_bindings)
    resolved_bindings: list[tuple[str, int]] = []
    for sym in undefined_symbols:
        addr = resolve_symbol_address(
            sym, symbols_c_path=symbols_c, canonical_bindings=bindings
        )
        if addr is not None:
            resolved_bindings.append((sym, addr))
    out = output_path or object_path.with_suffix(".linked.o")
    linked_input = _exactly_placeable_object(
        object_path, section_addresses, layout=repo
    )
    result = subprocess.run(
        object_link_command(
            linker=ld,
            object_path=linked_input,
            output_path=out,
            text_address=address,
            bindings=resolved_bindings,
            section_addresses=section_addresses or {},
        ),
        capture_output=True,
        text=True,
    )
    if result.returncode != 0:
        raise RuntimeError(f"link failed: {result.stderr}")
    return out


def extract_section_bytes(
    linked_path: Path,
    *,
    section: str,
    layout: RepoLayout | None = None,
) -> bytes:
    repo = layout or repo_layout()
    objcopy = repo.psyqo_toolchain_root / "bin" / "mipsel-none-elf-objcopy"
    flat = subprocess.run(
        [str(objcopy), "-O", "binary", "-j", section, str(linked_path), "/dev/stdout"],
        capture_output=True,
    )
    if flat.returncode != 0:
        raise RuntimeError(f"objcopy failed: {flat.stderr.decode()}")
    return flat.stdout


def function_bytes_match(
    object_path: Path,
    *,
    function_name: str,
    address: int,
    size: int,
    original_bytes: bytes,
    symbols_c_path: Path | None = None,
    canonical_bindings: Mapping[str, int] | None = None,
    layout: RepoLayout | None = None,
    section_addresses: dict[str, int] | None = None,
    on_linked: Callable[[Path], None] | None = None,
) -> tuple[bool, bytes]:
    if type(size) is not int or size <= 0 or size % 4 or len(original_bytes) != size:
        raise ValueError(
            "byte comparison requires the complete aligned original extent"
        )
    repo = layout or repo_layout()
    nm = repo.psyqo_toolchain_root / "bin" / "mipsel-none-elf-nm"
    nm_result = subprocess.run(
        [str(nm), "-u", str(object_path)], capture_output=True, text=True
    )
    if nm_result.returncode != 0:
        raise RuntimeError(f"nm failed: {nm_result.stderr}")
    undefined: list[str] = []
    for line in nm_result.stdout.splitlines():
        stripped = line.strip()
        if stripped.startswith("U "):
            undefined.append(stripped[2:].strip())
    linked = link_object_at_address(
        object_path=object_path,
        address=address,
        undefined_symbols=undefined,
        symbols_c_path=symbols_c_path,
        canonical_bindings=canonical_bindings,
        layout=repo,
        section_addresses=section_addresses,
    )
    if on_linked is not None:
        on_linked(linked)
    compiled = read_function_image(
        linked, function_name=function_name, address=address
    ).content
    return compiled == original_bytes, compiled
